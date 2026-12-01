#include "LocomotionComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "MotionWarpingComponent.h"

#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../../Interfaces/Combatant.h"
#include "../../Controllers/EnemyController.h"
#include "../Player/PlayerInputComponent.h"
#include "../Shared/StateMachineComponent.h"

ULocomotionComponent::ULocomotionComponent() { PrimaryComponentTick.bCanEverTick = false; }

void ULocomotionComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!EnsureReferences()) return;

    warpLocation = ownerChar ? ownerChar->GetActorLocation() : FVector::ZeroVector;
    warpRotation = ownerChar ? ownerChar->GetActorRotation() : FRotator::ZeroRotator;
    RefreshMovementStats();
}

bool ULocomotionComponent::EnsureReferences()
{
    if (!ownerChar) ownerChar = Cast<ACharacter>(GetOwner());
    if (!ownerChar)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ULocomotionComponent] Owner is not an ACharacter: %s"), *GetNameSafe(GetOwner()));
        return false;
    }

    if (!moveComp) moveComp = ownerChar->GetCharacterMovement();
    if (!moveComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ULocomotionComponent] No CharacterMovementComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!iCombatant) iCombatant = Cast<ICombatant>(ownerChar);
	if (!iCombatant)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ULocomotionComponent] Owner does not implement ICombatant: %s"), *GetNameSafe(ownerChar));
		return false;
	}

    if (!stateMachineComp) stateMachineComp = ownerChar->FindComponentByClass<UStateMachineComponent>();
	if (!stateMachineComp)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ULocomotionComponent] No StateMachineComponent on: %s"), *GetNameSafe(ownerChar));
		return false;
	}

	if (!enemyController) enemyController = ownerChar->GetController<AEnemyController>();
    if (!motionWarpComp) motionWarpComp = ownerChar->FindComponentByClass<UMotionWarpingComponent>();
    if (!inputComp) inputComp = ownerChar->FindComponentByClass<UPlayerInputComponent>();
    if (!animInst) if (USkeletalMeshComponent* skeletalMeshComp = ownerChar->GetMesh()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());

    return true;
}

/* ---------------- Movement Tuning ---------------- */
void ULocomotionComponent::RefreshMovementStats()
{
    if (!EnsureReferences() || iCombatant->HasTag(Tags::Status::MoveStatsOverride, true)) return;

    moveComp->GravityScale = gravity;
    moveComp->MaxAcceleration = maxAcceleration;
    moveComp->BrakingFrictionFactor = brakingFrictionFactor;
    moveComp->BrakingFriction = brakingFriction;
    moveComp->bUseSeparateBrakingFriction = bUseSeparateBrakingFriction;
    moveComp->JumpZVelocity = jumpZVelocity;

    if (iCombatant->HasTag(Tags::StateMachine::Movement::Climb, true))
    {
        /* code */
    }
    else if (iCombatant->HasTag(Tags::StateMachine::Movement::Fall, true))
    {
        // Air control
        moveComp->AirControl = fallingAirControl;
        moveComp->AirControlBoostMultiplier = fallingAirControlBoostMult;
        moveComp->AirControlBoostVelocityThreshold = fallingAirControlBoostVeloctiyThreshold;

        // Braking behavior
        moveComp->BrakingDecelerationFalling = fallingBrakingDecelleration;

        // Friction
        moveComp->FallingLateralFriction = fallingLateralFriction;

        // Rotation
        moveComp->RotationRate = fallingRotationRate;
    }
    else if (iCombatant->HasTag(Tags::StateMachine::Movement::Fly, true))
    {
        moveComp->BrakingDecelerationFlying = flyingBrakingDecelleration;
        moveComp->RotationRate = flyingRotationRate;
    }
    else if (iCombatant->HasTag(Tags::StateMachine::Movement::Grind, true))
    {
        /* code */
    }
    else if (iCombatant->HasTag(Tags::StateMachine::Movement::Walk, true))
    {
        moveComp->MaxWalkSpeed = groundMaxSpeed;
        moveComp->BrakingDecelerationWalking = groundBrakingDecelleration;
        moveComp->GroundFriction = groundFriction;
        moveComp->RotationRate = groundRotationRate;
    }
    else if (iCombatant->HasTag(Tags::StateMachine::Movement::WallRun, true))
    {
        /* code */
    }
}

/* ---------------- Coyote Time ----------------*/
void ULocomotionComponent::UpdateLastGroundedTime()
{
    UWorld* world = GetWorld();
    if (!world || !EnsureReferences()) return;

    lastGroundedTime = world->GetTimeSeconds();

    if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Blue, FString::Printf(TEXT("%s: MarkGroundedNow"), *GetNameSafe(this)));
}

bool ULocomotionComponent::IsCoyoteJump()
{
    UWorld* world = GetWorld();
    if (!world || !EnsureReferences()) return false;

    const float now = world->GetTimeSeconds();

    // By definition, coyote jump happens when airborne
    bool bAirborne = false;
    if (stateMachineComp) bAirborne = stateMachineComp->IsAirborne();
    else bAirborne = moveComp->IsFalling();

    // "Coyote" window: how recently we were grounded
    const bool bCoyote = (now - lastGroundedTime) <= coyoteSeconds;
    if (!bCoyote && bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Coyote time expired"));

    return bCoyote && bAirborne;
}

/* ---------------- Movement Actions ------------------------------*/
void ULocomotionComponent::Move(const FVector2D& Move)
{
    if (!EnsureReferences()) return;

    TArray<FGameplayTag> invalidTags = {Tags::Status::ActionBlocked::Move, Tags::Status::MovementLocked};
    if (iCombatant->HasAnyTags(invalidTags)) return;

    // Unlike jump, moving may not cancel the current action. EX: Can maybe move while shooting a gun (Moving doesn't make the character stop shooting)
    // This tag allows move canceling the current action
    if (iCombatant->HasTag(Tags::Status::ActionCancelableBy::Move))
    {
        if (!iCombatant->HasTag(Tags::StateMachine::Action::None) && stateMachineComp) stateMachineComp->ClearActionState();

        // Stop any animations that may be playing
        // EX: Attack --> This tag gets added moving is allowed (like during recovery frames) --> Moving blends out of recovery frames into moving animation
        // Without this the character would still be in the recovery portion of the animation while moving 
        if (animInst) animInst->Montage_Stop(0.25f);
        else ownerChar->StopAnimMontage();
    }

    // Get the direction the player is currently looking/aiming
    // Ignore looking up/down and any tilting. We only care about the direction on the ground
    FRotator controlRot = ownerChar->GetControlRotation();
    controlRot.Pitch = 0.f;
    controlRot.Roll  = 0.f;

    // Because Right and Forward come from ControlRot, they're both camera-relative, not necessarily the character's current facing direction
    const FVector right   = UKismetMathLibrary::GetRightVector(controlRot); // Which way is right?
    const FVector forward = UKismetMathLibrary::GetForwardVector(controlRot); // Which way is forward?

    ownerChar->AddMovementInput(right,   Move.X); // Move in the direction that's currently to the character's right, with strength "Move.X"
    ownerChar->AddMovementInput(forward, Move.Y); // Move in the direction that's currently to the character's forward, with strength "Move.Y"
}

void ULocomotionComponent::MoveToActorAI(AActor* Actor, const float AcceptanceRadius, const bool bStopOnOverlap, const bool bUsePathfinding, const bool bCanStrafe, const bool bAllowPartialPath)
{   
    if (!EnsureReferences() || !enemyController || !Actor) return;

    TArray<FGameplayTag> invalidTags = {Tags::Status::ActionBlocked::Move, Tags::Status::MovementLocked};
    if (iCombatant->HasAnyTags(invalidTags)) return;

    if (iCombatant->HasTag(Tags::Status::ActionCancelableBy::Move))
    {
        if (!iCombatant->HasTag(Tags::StateMachine::Action::None) && stateMachineComp) stateMachineComp->ClearActionState();

        if (animInst) animInst->Montage_Stop(0.25f);
        else ownerChar->StopAnimMontage();
    }

	enemyController->MoveToActor(Actor, AcceptanceRadius, bStopOnOverlap, bUsePathfinding, bCanStrafe, nullptr, bAllowPartialPath);
}

void ULocomotionComponent::MoveToLocationAI(const FVector Loc, const float AcceptanceRadius, const bool bStopOnOverlap, const bool bUsePathfinding, const bool bProjectDestinationToNavigation, const bool bCanStrafe, const bool bAllowPartialPath)
{   
    if (!EnsureReferences() || !enemyController) return;

    TArray<FGameplayTag> invalidTags = {Tags::Status::ActionBlocked::Move, Tags::Status::MovementLocked};
    if (iCombatant->HasAnyTags(invalidTags)) return;

    if (iCombatant->HasTag(Tags::Status::ActionCancelableBy::Move))
    {
        if (!iCombatant->HasTag(Tags::StateMachine::Action::None) && stateMachineComp) stateMachineComp->ClearActionState();

        if (animInst) animInst->Montage_Stop(0.25f);
        else ownerChar->StopAnimMontage();
    }

	enemyController->MoveToLocation(Loc, AcceptanceRadius, bStopOnOverlap, bUsePathfinding, bProjectDestinationToNavigation, bCanStrafe, nullptr, bAllowPartialPath);
}

void ULocomotionComponent::JumpStart(bool bBuffer)
{
    if (!EnsureReferences() || (ownerChar->JumpCurrentCount >= ownerChar->JumpMaxCount)) return;

    if (!stateMachineComp->ChangeActionState(stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Jump), false))
    {
        if (inputComp && !bBuffer) inputComp->SetActionBuffer(Tags::PlayerAction::JumpStart); // Only set a new buffer if this function isn't being called by a buffer
        return;
    }
    else if (inputComp) inputComp->ClearActionBuffer();
    
    // Jumping always stop any montages being played
    if (animInst) animInst->Montage_Stop(0.25f);
    else ownerChar->StopAnimMontage();

    moveComp->bNotifyApex = true; // So other systems can respond to apex reached. EX: Jump state clears itself when apex is reached
    ownerChar->Jump(); // Perform the jump

    // Unreal adds 2 to the jump count when jumping for the 1st time while airborne
    // Because of this, we need to decrease the jump count so a coyote jump actually counts as the 1st jump
    if (IsCoyoteJump())
    {
        if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Coyote Jumping"));
        --ownerChar->JumpCurrentCount;
    }
}

void ULocomotionComponent::JumpStop() { if (EnsureReferences()) ownerChar->StopJumping(); }

void ULocomotionComponent::LaunchCharacterHNS(FVector Velocity, bool OverrideXY, bool OverrideZ, AActor* Actor)
{
    if (Velocity == FVector::ZeroVector || !EnsureReferences() || iCombatant->HasTag(Tags::Status::MovementLocked)) return;

	if (IsValid(Actor)) //If actor is valid, get buffered with respect to them
	{
		/*If the victim is above you, the “away” vector tilts upward
		{800, 0, 0} may give them upward knockback if they’re floating higher than the attacker
		This makes knockbacks feel more “physical” (closer to Smash Bros style), but can mess with combo control — sometimes enemies fly up or down in ways you didn’t intend.*/
		/*FVector dir = (GetActorLocation() - opponent->GetActorLocation()).GetSafeNormal();
		FRotator launchRot = dir.Rotation();
		FVector finalLaunch = launchRot.RotateVector(buffer);*/
		
		/*Calculating the direction like this means vertical movement only comes from velocity.Z
		Great for consistent hit-stun and aerial juggling — you control exactly how much “lift” happens
		This is how DMC5 and similar stylish games keep aerial combos predictable*/
        FVector dir = (ownerChar->GetActorLocation() - Actor->GetActorLocation()); //Get direction from actor to self
        dir.Z = 0.0f; //Flatten to XY
        dir = dir.GetSafeNormal(); //Use "GetSafeNormal" because if characters overlap perfectly, Normalize() can produce NaNs, which can corrupt velocity

        //Rotating the velocity is good design because it means designers can design knockback in local space. It'll be automatically transformed to world-space
		FRotator launchRot = dir.Rotation(); //Build a rotation where X points along that direction
		Velocity = launchRot.RotateVector(Velocity); //Transform the velocity from local-space into world-space
	}
	else //Else buffer with respect to self
	{
		FVector fwdVel = ownerChar->GetActorForwardVector() * Velocity.X;
		FVector sideVel = ownerChar->GetActorRightVector() * Velocity.Y;
		FVector vertVel = ownerChar->GetActorUpVector() * Velocity.Z;
		Velocity = fwdVel + sideVel + vertVel;
	}

    if (Velocity.Z > 5.0f) moveComp->bNotifyApex = true;
	ownerChar->LaunchCharacter(Velocity, OverrideXY, OverrideZ);
}

void ULocomotionComponent::CalcWarpLocRot(FVector TargetLoc, FVector& WarpLoc, FRotator& WarpRot, float DistanceOffset, float VerticalOffset, bool bIgnorePitch, bool bIgnoreRoll, bool bIgnoreYaw, bool bIgnoreTranslation) const
{
	if (!ownerChar) return;

	FVector ownerLoc = ownerChar->GetActorLocation();
	double distance = FVector::Dist(ownerLoc, TargetLoc);
    //if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("CalclWarpLocRot Distance: %f"), distance));

    // Decides whether to warp translation
    DistanceOffset = FMath::Clamp(DistanceOffset, 0, FLT_MAX);
    bool bWarpTranslation = !bIgnoreTranslation && (distance > DistanceOffset);

    // Calculates potential warp location
    FVector dirVec = ownerLoc - TargetLoc;
    FVector dirVecNorm = UKismetMathLibrary::Normal(dirVec);
    WarpLoc = bWarpTranslation ? (dirVecNorm * DistanceOffset) + TargetLoc : ownerLoc;
    WarpLoc.Z += VerticalOffset;

    // Calculates potential warp rotation and decides which parts of it to warp
    if (bIgnorePitch && bIgnoreRoll && bIgnoreYaw) WarpRot = ownerChar->GetActorRotation();
    else
    {
        WarpRot = UKismetMathLibrary::FindLookAtRotation(ownerLoc, TargetLoc);
        if (bIgnorePitch) WarpRot.Pitch = 0.0f;
        if (bIgnoreRoll) WarpRot.Roll = 0.0f;
        if (bIgnoreYaw) WarpRot.Yaw = 0.0f;
    }
}

void ULocomotionComponent::UpdateWarpData(const FVector& DesiredLoc, const FRotator& DesiredRot)
{
    if (!EnsureReferences()) return;

    warpLocation = DesiredLoc; // Set desired warp location
    warpRotation = DesiredRot; // Set desired warp rotation

    if (!motionWarpComp) return;

    if (DesiredRot.Equals(ownerChar->GetActorRotation(), 10.0f)) // If close enough to desired warp rot, disable motion warp target
    {
        if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Removing Rotation Warp Target"));
        motionWarpComp->RemoveWarpTarget(TEXT("Target_Rot"));
    }
    else motionWarpComp->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Target_Rot"), DesiredLoc, DesiredRot);

    if (DesiredLoc.Equals(ownerChar->GetActorLocation(), 10.0f)) // If close enough to desired warp loc, disable motion warp target
    {
        if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Removing Translation Warp Target"));
        motionWarpComp->RemoveWarpTarget(TEXT("Target_Transl"));
    }
    else motionWarpComp->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Target_Transl"), DesiredLoc, DesiredRot);
}

void ULocomotionComponent::ClearWarpData()
{
    if (motionWarpComp) motionWarpComp->RemoveAllWarpTargets();
    warpLocation = ownerChar ? ownerChar->GetActorLocation() : FVector::ZeroVector;
    warpRotation = ownerChar ? ownerChar->GetActorRotation() : FRotator::ZeroRotator;
}

void ULocomotionComponent::AddRootMotionSource_BP(UAsyncRootMovement* RootMotion, bool bAdditive)
{
    if (!RootMotion) return;
    else if (bAdditive) asyncRootMotionsAdditive.Add(RootMotion);
    else
    {
        ClearRootMotionSource(asyncRootMotionOverride);
        asyncRootMotionOverride = RootMotion;
    }
}

UAsyncRootMovement* ULocomotionComponent::ApplyRootMotionSourceConstant(float Duration, FVector Force, ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector VelocityOnFinish, float ClampVelocityOnFinish, UCurveFloat* StrengthOverTime, bool bAdditive)
{
    if (!ownerChar || Force.IsNearlyZero() || Duration <= 0.0f || (iCombatant && iCombatant->HasTag(Tags::Status::MovementLocked))) return nullptr;
    
    UAsyncRootMovement* tempRootMovement = UAsyncRootMovement::AsyncRootMovement_ConstantForce(
        ownerChar,
        moveComp,
        Force,
        Duration,
        bAdditive,
        StrengthOverTime,
        VelocityOnFinishMode,
        VelocityOnFinish,
        ClampVelocityOnFinish
    );

    if (IsValid(tempRootMovement))
    {
        if (bAdditive) // If additive, add the root movement to the list of additive root motion sources
        {
            if (Force.Z > 0.5f && moveComp) moveComp->bNotifyApex = true; // If moving up, let the system react to apex reached
            asyncRootMotionsAdditive.Add(tempRootMovement);
            tempRootMovement->OnComplete.AddDynamic(this, &ULocomotionComponent::OnRootMotionComplete);
            tempRootMovement->Activate();
            return tempRootMovement;
        }
        else // Else clear the current root motion overide source if it exists and use this one
        {
            ClearRootMotionSource(asyncRootMotionOverride);
            if (Force.Z > 0.5f && moveComp) moveComp->bNotifyApex = true;
            asyncRootMotionOverride = tempRootMovement;
            asyncRootMotionOverride->OnComplete.AddDynamic(this, &ULocomotionComponent::OnRootMotionComplete);
            asyncRootMotionOverride->Activate();
            return asyncRootMotionOverride;
        }
    }
    else return nullptr;
}

UAsyncRootMovement* ULocomotionComponent::ApplyRootMotionSourceJump(FVector Direction, float Distance, float Height, float Duration, ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector VelocityOnFinish, float ClampVelocityOnFinish)
{
    if (!ownerChar || Distance <= 0.0f || Duration <= 0.0f || Height <= 0.0f || (iCombatant && iCombatant->HasTag(Tags::Status::MovementLocked))) return nullptr;

    UAsyncRootMovement* tempRootMovement = UAsyncRootMovement::AsyncRootMovement_JumpForce(
        ownerChar,
        moveComp,
        Direction,
        Distance,
        Height,
        Duration,
        VelocityOnFinishMode,
        VelocityOnFinish,
        ClampVelocityOnFinish
    );

    if (IsValid(tempRootMovement))
    {
        ClearRootMotionSource(asyncRootMotionOverride);
        if (moveComp) moveComp->bNotifyApex = true;
        asyncRootMotionOverride = tempRootMovement;
        asyncRootMotionOverride->OnComplete.AddDynamic(this, &ULocomotionComponent::OnRootMotionComplete);
        asyncRootMotionOverride->Activate();
        return asyncRootMotionOverride;
    }
    else return nullptr;
}

UAsyncRootMovement* ULocomotionComponent::ApplyRootMotionSourceMoveTo(FVector TargetLoc, float Duration, bool bRestrictSpeedToExpected, ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector VelocityOnFinish, float ClampVelocityOnFinish)
{
    if (!ownerChar) return nullptr;
    const FVector startLoc = ownerChar->GetActorLocation();
    
    if (bDebug && GEngine)
    {
        if (startLoc.Equals(TargetLoc, 10.0f)) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("RMS_MoveTo: Start Loc = Target Loc"));
        else GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("RMS_MoveTo: Start Loc != Target Loc"));
    }

    if (Duration <= 0.0f || startLoc.Equals(TargetLoc, 10.0f) || (iCombatant && iCombatant->HasTag(Tags::Status::MovementLocked))) return nullptr;

    UAsyncRootMovement* tempRootMovement = UAsyncRootMovement::AsyncRootMovement_MoveTo(
        ownerChar,
        moveComp,
        startLoc,
        TargetLoc,
        Duration,
        bRestrictSpeedToExpected,
        VelocityOnFinishMode,
        VelocityOnFinish,
        ClampVelocityOnFinish
    );

    if (IsValid(tempRootMovement))
    {
        ClearRootMotionSource(asyncRootMotionOverride);
        if (TargetLoc.Z - startLoc.Z >= 100.0f && moveComp) moveComp->bNotifyApex = true;
        asyncRootMotionOverride = tempRootMovement;
        asyncRootMotionOverride->OnComplete.AddDynamic(this, &ULocomotionComponent::OnRootMotionComplete);
        asyncRootMotionOverride->Activate();
        return asyncRootMotionOverride;
    }
    return nullptr;
}

UAsyncRootMovement* ULocomotionComponent::ApplyRootMotionSourceMoveToDynamic(FVector InitTargetLoc, float Duration, bool bRestrictSpeedToExpected, ERootMotionFinishVelocityMode VelocityOnFinishMode, FVector VelocityOnFinish, float ClampVelocityOnFinish)
{
    if (!ownerChar) return nullptr;
    const FVector startLoc = ownerChar->GetActorLocation();

    if (bDebug && GEngine)
    {
        if (startLoc.Equals(InitTargetLoc, 10.0f)) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("RMS_MoveToDyn: Start Loc = Target Loc"));
        else GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("RMS_MoveToDyn: Start Loc != Target Loc"));
    }

    if (Duration <= 0.0f || startLoc.Equals(InitTargetLoc, 10.0f) || (iCombatant && iCombatant->HasTag(Tags::Status::MovementLocked))) return nullptr;

    UAsyncRootMovement* tempRootMovement = UAsyncRootMovement::AsyncRootMovement_MoveToDynamic(
        ownerChar,
        moveComp,
        startLoc,
        InitTargetLoc,
        Duration,
        bRestrictSpeedToExpected,
        VelocityOnFinishMode,
        VelocityOnFinish,
        ClampVelocityOnFinish
    );

    if (IsValid(tempRootMovement))
    {
        ClearRootMotionSource(asyncRootMotionOverride);
        if (InitTargetLoc.Z - startLoc.Z >= 100.0f && moveComp) moveComp->bNotifyApex = true;
        asyncRootMotionOverride = tempRootMovement;
        asyncRootMotionOverride->OnComplete.AddDynamic(this, &ULocomotionComponent::OnRootMotionComplete);
        asyncRootMotionOverride->Activate();
        return asyncRootMotionOverride;
    }
    return nullptr;
}

UAsyncRootMovement* ULocomotionComponent::ApplyRootMotionSourceRadial(FVector Origin, float Radius, float Strength, float Duration, bool bIsPush, UCurveFloat* StrengthOverTime)
{
    if (Radius <= 0.0f || Strength <= 0.0f || Duration <= 0.0f || (iCombatant && iCombatant->HasTag(Tags::Status::MovementLocked))) return nullptr;

    UAsyncRootMovement* tempRootMovement = UAsyncRootMovement::AsyncRootMovement_RadialForce(
        ownerChar,
        moveComp,
        Origin,
        Radius,
        Strength,
        Duration,
        bIsPush,
        StrengthOverTime
    );
    
    if (IsValid(tempRootMovement))
    {
        asyncRootMotionsAdditive.Add(tempRootMovement);
        tempRootMovement->OnComplete.AddDynamic(this, &ULocomotionComponent::OnRootMotionComplete);
        tempRootMovement->Activate();
        return tempRootMovement;
    }
    else return nullptr;
}

void ULocomotionComponent::OnRootMotionComplete(UAsyncRootMovement* RootMotion)
{
    if (RootMotion == asyncRootMotionOverride) asyncRootMotionOverride = nullptr;
    else
    {
        const int32 index = asyncRootMotionsAdditive.Find(RootMotion);
        if (index != INDEX_NONE) asyncRootMotionsAdditive.RemoveAt(index);
    }
}

void ULocomotionComponent::ClearRootMotionSource(UAsyncRootMovement* RootMotion)
{
    if (!IsValid(RootMotion)) return;
    else if (RootMotion == asyncRootMotionOverride)
    {
        asyncRootMotionOverride = nullptr;
        RootMotion->Cancel();
    }
    else
    {
        const int32 index = asyncRootMotionsAdditive.Find(RootMotion);
        if (index != INDEX_NONE)
        {
            asyncRootMotionsAdditive.RemoveAt(index);
            RootMotion->Cancel();
        }
    }
}

void ULocomotionComponent::ClearRootMotionSourceOverride()
{
    UAsyncRootMovement* overrideRootMotion = asyncRootMotionOverride;
    asyncRootMotionOverride = nullptr;
    if (IsValid(overrideRootMotion)) overrideRootMotion->Cancel();
}

void ULocomotionComponent::ClearAllRootMotionSources()
{
    // Clear the override source
    UAsyncRootMovement* overrideRootMotion = asyncRootMotionOverride;
    asyncRootMotionOverride = nullptr;
    if (IsValid(overrideRootMotion)) overrideRootMotion->Cancel();

    // Clear the additive sources
    TArray<UAsyncRootMovement*> additiveRootMotions = MoveTemp(asyncRootMotionsAdditive);
    asyncRootMotionsAdditive.Empty();
    for (UAsyncRootMovement* rootMove : additiveRootMotions)
    {
        if (IsValid(rootMove)) rootMove->Cancel();
    }
}