#include "PlayerCombatComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

#include "../../Interfaces/Combatant.h"
#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../Shared/CombatResolutionComponent.h"
//#include "../../Interfaces/Damageable.h"
#include "../../Structs/FAtkHitData.h"
#include "../../Characters/Player/PlayerInputComponent.h"
#include "../../Characters/Shared/LocomotionComponent.h"
#include "../../Combat/Player/PlayerTargettingComponent.h"
#include "../../Characters/Shared/StateMachineComponent.h"

UPlayerCombatComponent::UPlayerCombatComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UPlayerCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	EnsureReferences();

	if (ownerChar) ownerChar->LandedDelegate.AddDynamic(this, &UPlayerCombatComponent::HandleLanded);
	
	chakraNatureActive = EChakraNature::None;
	chakraNaturePrevious = chakraNatureActive;
	OnChakraNatureChange.Broadcast(chakraNatureActive);
}

void UPlayerCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* world = GetWorld()) world->GetTimerManager().ClearAllTimersForObject(this);
	if (ownerChar) ownerChar->LandedDelegate.RemoveDynamic(this, &UPlayerCombatComponent::HandleLanded);
	Super::EndPlay(EndPlayReason);
}

bool UPlayerCombatComponent::EnsureReferences()
{
    if (!ownerChar) ownerChar = Cast<ACharacter>(GetOwner());
    if (!ownerChar)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerCombatComponent] Owner is not an ACharacter: %s"), *GetNameSafe(GetOwner()));
        return false;
    }

	if (!animInst)
	{
		if (USkeletalMeshComponent* skeletalMeshComp = ownerChar->GetMesh()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());
	}
	if (!animInst)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerCombatComponent] Owner's skeletal mesh does not have a valid base char animation instance: %s"), *GetNameSafe(ownerChar));
		return false;
	}

    if (!moveComp) moveComp = ownerChar->GetCharacterMovement();
    if (!moveComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerCombatComponent] No CharacterMovementComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!inputComp) inputComp = ownerChar->FindComponentByClass<UPlayerInputComponent>();
	if (!inputComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerCombatComponent] No PlayerInputComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!stateMachineComp) stateMachineComp = ownerChar ? ownerChar->FindComponentByClass<UStateMachineComponent>() : nullptr;
	if (!stateMachineComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerCombatComponent] No StateMachineComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!iCombatant) iCombatant = Cast<ICombatant>(ownerChar);
	if (!iCombatant)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerCombatComponent] Owner does not implement ICombatant: %s"), *GetNameSafe(ownerChar));
		return false;
	}

	if (!locoComp) locoComp = ownerChar->FindComponentByClass<ULocomotionComponent>();
	if (!combatResComp) combatResComp = ownerChar->FindComponentByClass<UCombatResolutionComponent>();
	if (!playerTargettingComp) playerTargettingComp = ownerChar->FindComponentByClass<UPlayerTargettingComponent>();

    return true;
}

/* -------------------------- Chakra ----------------------------------------*/
void UPlayerCombatComponent::ChangeChakraNature(EChakraNature Nature)
{
	if (Nature == chakraNatureActive) ToggleChakraMode(); // If already using the nature, enter its chakra mode
	else // Else change the player's chakra nature
	{
		chakraNaturePrevious = chakraNatureActive;
		chakraNatureActive = Nature;
		OnChakraNatureChange.Broadcast(chakraNatureActive);
	}
}

void UPlayerCombatComponent::RegenChakraHold()
{
	UWorld* world = GetWorld();
	if (!world || !EnsureReferences()) return;
	else if (iCombatant->HasTag(Tags::StateMachine::Action::Combat::RegenChakra) && chakraRegenTimeStamp > 0 && world->GetTimeSeconds() - chakraRegenTimeStamp >= chakraRegenRate)
	{
		UpdateChakraMeterPercent(chakraRegenPercent);
		chakraRegenTimeStamp = world->GetTimeSeconds();

		if (chakraMeter >= chakraMax)
		{
			if (regenChakraMont) animInst->Montage_JumpToSection("End", regenChakraMont);
			else animInst->Montage_Stop(0.25f);

			stateMachineComp->ClearActionState();
		}
	}
	else if (regenChakraMont)
	{
		UActionState* regenChakraState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::RegenChakra);
		if (!stateMachineComp->ChangeActionState(regenChakraState, false)) return;

		inputComp->ClearActionBuffer();

		if (animInst->PlayMontage(regenChakraMont)) chakraRegenTimeStamp = world->GetTimeSeconds();
		else stateMachineComp->ClearActionState();
	}
}

void UPlayerCombatComponent::RegenChakraStop()
{
	if (!EnsureReferences() || chakraMeter >= chakraMax) return;
	
	animInst->Montage_Stop(0.25f);
	stateMachineComp->ClearActionState();
}

float UPlayerCombatComponent::GetChakraPercentage() const
{
	if (chakraMeter <= 0 || chakraMax <= 0) return 0.0f;
	else return static_cast<float>(chakraMeter) / chakraMax;
}

void UPlayerCombatComponent::SetMaxChakra(int32 Num)
{
	float prevChakPerc = GetChakraPercentage();
	chakraMax = Num < 0 ? 0 : Num;
	float newChakPrec = GetChakraPercentage();
	OnChakraUpdate.Broadcast(newChakPrec, prevChakPerc);
}

void UPlayerCombatComponent::ToggleChakraMode()
{
	bChakraMode = !bChakraMode;
	OnChakraModeUpdate.Broadcast();
}

void UPlayerCombatComponent::UpdateChakraMeterPercent(float Percent)
{
	Percent = FMath::Clamp(Percent, 0, 1);
	if (Percent == 0.0f) return;
	
	float prevChakPerc = GetChakraPercentage(); // Calc previous chakra percentage

	chakraMeter += (chakraMax * Percent);
	chakraMeter = FMath::Clamp(chakraMeter, 0, chakraMax);

	float newChakPrec = GetChakraPercentage(); // Calc new chakra percentage

	OnChakraUpdate.Broadcast(newChakPrec, prevChakPerc); // Broadcast that the chakra has changed
}

void UPlayerCombatComponent::UpdateChakraMeterWhole(int32 Num)
{
	if (Num == 0) return;

	float prevChakPerc = GetChakraPercentage(); // Calc previous chakra percentage

	chakraMeter += Num;
	chakraMeter = FMath::Clamp(chakraMeter, 0, chakraMax);

	float newChakPrec = GetChakraPercentage(); // Calc new chakra percentage

	OnChakraUpdate.Broadcast(newChakPrec, prevChakPerc); // Broadcast that the chakra has changed
}

/* -------------------------- Attack ----------------------------------------*/
bool UPlayerCombatComponent::IsAtkContextValid(const FPlayerAtkData& AtkData, const FGameplayTag& PlayerAction, const FVector2D& Move) const
{	
	const bool bActionMatch = AtkData.actionTag == PlayerAction; // Does the player action match this attack's required action? EX: Attack.Heavy.Hold

	const bool bChakraCostMatch = chakraMeter >= AtkData.chakraCost; // Does the player have enough chakra?

	const bool bChakraModeMatch = AtkData.bChakraMode == bChakraMode; // Do the chakra modes match?

	const bool bInputDelayMatch = !AtkData.bInputDelay || bAtkDelayWindow; // Attacks requiring the input-delay window are only valid while the window is active

	bool bInputHoldTimeMatch = false; // Was the input held long enough if it requires a hold?
	if (AtkData.actionTag.MatchesTag(Tags::PlayerAction::AttackHeavy))         bInputHoldTimeMatch = inputComp->GetHeldTimeAtkHeavy() >= AtkData.holdTime;
	else if (AtkData.actionTag.MatchesTag(Tags::PlayerAction::AttackLight))    bInputHoldTimeMatch = inputComp->GetHeldTimeAtkLight() >= AtkData.holdTime;
	else if (AtkData.actionTag.MatchesTag(Tags::PlayerAction::AttackNinjutsu)) bInputHoldTimeMatch = inputComp->GetHeldTimeAtkNinjutsu() >= AtkData.holdTime;
	else                                                                       bInputHoldTimeMatch = true; // Currently no other inputs require this

	bool bLockRequirementMatch = false; // Does this attack require the player to be locked on/off?
	switch (AtkData.lockRequirement)
	{
	case ELockRequirement::Either:
		bLockRequirementMatch = true;
		break;

	case ELockRequirement::Off:
		bLockRequirementMatch = playerTargettingComp && !playerTargettingComp->GetLockedOn();
		break;
	
	case ELockRequirement::On:
		bLockRequirementMatch = playerTargettingComp && playerTargettingComp->GetLockedOn();
		break;
	
	default:
		break;
	}

	// Does the player's movement motion match this attacks's required movement motion?
	const bool bMoveInputMatch = inputComp->PerformedMotion(AtkData.moveInputMotion, Move);

	const bool bMovementStatePlayerMatch = !AtkData.movementStatePlayer.IsValid() || iCombatant->HasTag(AtkData.movementStatePlayer); // Is the player in the required movement state for this attacks? EX: Airborne
	
	bool bMovementStateTargetMatch = false; // Is the target in the required movement state to perform this attack?
	if (!AtkData.movementStateTarget.IsValid()) bMovementStateTargetMatch = true;
	else
	{
		AActor* target = playerTargettingComp ? playerTargettingComp->GetCurrentTarget() : nullptr;
		ICombatant* iCombatantTarget = Cast<ICombatant>(target);
		bMovementStateTargetMatch = iCombatantTarget ? iCombatantTarget->HasTag(AtkData.movementStateTarget) : false;
	}
	
    return bActionMatch && bChakraCostMatch && bChakraModeMatch && bInputDelayMatch && bInputHoldTimeMatch && bLockRequirementMatch && bMoveInputMatch && bMovementStatePlayerMatch && bMovementStateTargetMatch;
}

bool UPlayerCombatComponent::HasHigherAtkPriority(FPlayerAtkData* CurrentChoice, FPlayerAtkData* EvaluatingChoice) const
{
	if (!EvaluatingChoice) return false; // Null so obviously we can't choose it

	if (!CurrentChoice) return true; // Current choice is null, so obviously choose the new one

	if (EvaluatingChoice->moveInputPriority > CurrentChoice->moveInputPriority) return true; // Move prioirty is the most important

	return EvaluatingChoice->bInputDelay && !CurrentChoice->bInputDelay; // Input Delay has next prioirty
}

void UPlayerCombatComponent::Attack(const FGameplayTag& ActionTag, const FVector2D& Move, bool bBuffer)
{
	if (!EnsureReferences()) return;

	// 1: Get Potential atk Data
	FPlayerAtkData* potentialAtkData = GetPotentialAtkData(ActionTag, Move);
	if (!potentialAtkData || !potentialAtkData->montage) return;


	// 2: Try to enter attack state
	UActionState* attackState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Attack);
	if (!stateMachineComp->ChangeActionState(attackState, false))
	{
		// Buffered actions can't set a new buffered action. Also, don't buffer hold attacks
		if (!bBuffer && ActionTag != Tags::PlayerAction::AttackHeavyHold && ActionTag != Tags::PlayerAction::AttackLightHold) inputComp->SetActionBuffer(potentialAtkData->actionTag, Move);
		return;
	}
	else inputComp->ClearActionBuffer();


	// 3: Perform the attack
	PerformAttack(potentialAtkData, Move);

	return;
}

FPlayerAtkData* UPlayerCombatComponent::GetPotentialAtkData(const FGameplayTag& ActionTag, const FVector2D& Move)
{
	UDataTable* activeAtkDT = atkDataTBs[chakraNatureActive];
	if (!activeAtkDT) return nullptr;

	FPlayerAtkData* nextAtkData = nullptr; // Respresents the attack we'll be selecting

	if (!currentAtkData || bResetCombo) // Search every row in the active data table if the system doesn't have a current attack already OR the system wants to start from scratch
	{
		static const FString contextStr(TEXT("[PlayerCombatComp] Getting Initial Attack"));

		TArray<FName> attackNames = activeAtkDT->GetRowNames(); // Get all the attack names in the active data table
		for (FName attackName : attackNames) // Loop through each attack name
		{
			FPlayerAtkData* atkData = activeAtkDT->FindRow<FPlayerAtkData>(attackName, contextStr); // Try and find the corresponding FPlayerAtkData in the data table
			if (!atkData) continue;

			if (IsAtkContextValid(*atkData, ActionTag, Move) && HasHigherAtkPriority(nextAtkData, atkData)) nextAtkData = atkData;
		}
	}
	else // Else search through all the attacks that the current attack says you can
	{
		static const FString contextStr(TEXT("[PlayerCombatComp] Getting Next Attack"));

		TArray<FName> nextAtkIDs;
		if (chakraNatureActive == EChakraNature::None)           nextAtkIDs = currentAtkData->nextAtkIDsBase;
		else if (chakraNatureActive == EChakraNature::Lightning) nextAtkIDs = currentAtkData->nextAtkIDsLightning;
		else if (chakraNatureActive == EChakraNature::Fire)      nextAtkIDs = currentAtkData->nextAtkIDsFire;
		else if (chakraNatureActive == EChakraNature::Wind)      nextAtkIDs = currentAtkData->nextAtkIDsWind;
		else return nullptr;

		for (FName atkName : nextAtkIDs) // Get all the attack names that can branch from the current attack
		{
			FPlayerAtkData* atkData = activeAtkDT->FindRow<FPlayerAtkData>(atkName, contextStr);
			if (!atkData) continue;

			if (IsAtkContextValid(*atkData, ActionTag, Move) && HasHigherAtkPriority(nextAtkData, atkData)) nextAtkData = atkData;
		}
	}

	return nextAtkData;
}

void UPlayerCombatComponent::PerformAttack(FPlayerAtkData* AtkData, const FVector2D& Move)
{
	currentAtkData = AtkData; // Set current attack data to new attack data
	move = Move; // Set current move stick value to new move stick value
	bResetCombo = false; // Every attack sets this to false. Use animation notifies to set it to true
	inputComp->ResetInputTimings(); // Performing the chosen attack, so reset input timings as they affect attack decision making

	if (animInst->PlayMontage(currentAtkData->montage, currentAtkData->montageSection))
	{
		UpdateChakraMeterWhole(-AtkData->chakraCost); // Reduce chakra by the attack's cost
		if (UWorld* world = GetWorld())
		{
			iCombatant->AddTags(actionBlockedTagsAtk);
			world->GetTimerManager().SetTimer(TH_ActionsBlockedAtk, [this] () { iCombatant->RemoveTags(actionBlockedTagsAtk); }, 0.1f, false);
		}
	}
	else stateMachineComp->ClearActionState();
}

void UPlayerCombatComponent::ClearAtkData()
{
	currentAtkData = nullptr;
	move = FVector2D::ZeroVector;
}

void UPlayerCombatComponent::ClearTargetingData()
{
	if (locoComp) locoComp->ClearWarpData();
	if (playerTargettingComp) playerTargettingComp->ClearCurrentTarget(); // Clear Soft Target. Won't do anything if locked on
}

FPlayerAtkData* UPlayerCombatComponent::GetAtkData(const FName& ID, const FString& Reason, UDataTable* DataTable) const
{
	UDataTable* atkDataTable = DataTable ? DataTable : atkDataTBs[chakraNatureActive];
	return atkDataTable ? atkDataTable->FindRow<FPlayerAtkData>(ID, Reason) : nullptr;
}

FPlayerAtkData UPlayerCombatComponent::GetAtkData_BP(const FName& ID, const FString& Reason, UDataTable* DataTable) const
{
	FPlayerAtkData* atkData = GetAtkData(ID, Reason, DataTable);
	return atkData ? *atkData : FPlayerAtkData();
}

/* -------------------------- Block ----------------------------------------*/
void UPlayerCombatComponent::BlockStart()
{
	UWorld* world = GetWorld();
	if (!world || !EnsureReferences() || !blockMontage) return;

	if (!stateMachineComp->ChangeActionState(stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Block), false)) return;

	inputComp->ClearActionBuffer();

	if (animInst->PlayMontage(blockMontage))
	{
		bPerfectBlockWindow = true;
		world->GetTimerManager().SetTimer(TH_BlockPerfect, this, &UPlayerCombatComponent::ClosePerfectBlockWindow, perfectBlockWindow, false);
	}
	else stateMachineComp->ClearActionState();
}

void UPlayerCombatComponent::BlockHold()
{
	if (!EnsureReferences() || !blockMontage) return;

	if (!stateMachineComp->ChangeActionState(stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Block), false)) return; // Try entering block state

	inputComp->ClearActionBuffer();

	if (!animInst->PlayMontage(blockMontage)) stateMachineComp->ClearActionState();
}

void UPlayerCombatComponent::BlockStop()
{
	if (!EnsureReferences()) return;

	if (blockMontage) animInst->Montage_JumpToSection("End", blockMontage);
	stateMachineComp->ClearActionState();
}

void UPlayerCombatComponent::ClosePerfectBlockWindow()
{
	if (UWorld* world = GetWorld())
	{
		FTimerManager& timerManager = world->GetTimerManager();
		if (timerManager.IsTimerActive(TH_BlockPerfect)) timerManager.ClearTimer(TH_BlockPerfect);
	}
	bPerfectBlockWindow = false;
}

void UPlayerCombatComponent::StartRegenBlockCount()
{
	UWorld* world = GetWorld();
	if (!world) return;

	bBlockBroken = false;
	world->GetTimerManager().SetTimer(TH_BlockRegen, this, &UPlayerCombatComponent::RegenBlockCount, blockRegenRate, true);
}

void UPlayerCombatComponent::RegenBlockCount()
{
	if (iCombatant && iCombatant->HasTag(Tags::StateMachine::Action::Combat::Block)) return; // Don't regen block count while blocking as a design decision
	
	--blockCount;
	blockCount = FMath::Clamp(blockCount, 0, maxBlockHits);

	if (blockCount <= 0) if (UWorld* world = GetWorld()) world->GetTimerManager().ClearTimer(TH_BlockRegen);
}

/* -------------------------- Dodge ----------------------------------------*/
void UPlayerCombatComponent::Dodge(const FVector2D& Move, bool bBuffer)
{
	if (!EnsureReferences() || !locoComp) return;

	UWorld* world = GetWorld();
	if (!world) return;

	// 1) Try to enter the dodge state
	UActionState* dodgeState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Dodge);
	if (!stateMachineComp->ChangeActionState(dodgeState, false))
	{
		if (!bBuffer) inputComp->SetActionBuffer(Tags::PlayerAction::Dodge, Move); // Only set a new buffer if this function isn't being called by a buffer
		return;
	}
	else inputComp->ClearActionBuffer();

	// 2) Get the appropriate dodge montage
	currentDodgeMont = nullptr;
	UAnimMontage* dodgeMont = nullptr;

	if (stateMachineComp->IsAirborne())
	{
		++airDodgeCount; // Increase air dodge count
		airDodgeCount = FMath::Clamp(airDodgeCount, 0, maxAirDodges);
		dodgeMont = airDodgeMont; // Use the air dodge montage
	}
	else dodgeMont = groundDodgeMont; // Use the gorund dodge montage

	// 3) Calc dodge velocity, then rotate in that direction if necessary
	if (!Move.IsNearlyZero()) // If move input isn't 0 we need to rotate in that direction
	{
		AActor* target = playerTargettingComp ? playerTargettingComp->GetCurrentTarget() : nullptr;
		FVector localForward, localRight;
		const FVector dodgeWorldDir = inputComp->GetInputWorldDirRelativeToCamOrTarget(Move, localForward, localRight, target);

		ownerChar->SetActorRotation(dodgeWorldDir.Rotation()); // Rotate in the direction of the dodge
	}
	FVector dodgeVelocity = ownerChar->GetActorForwardVector() * (distance / duration); // Calculate the necessary velocity to cover the dodge distance in the desired duration

	// 4) Play the dodge montage
	if (!animInst->PlayMontage(dodgeMont))
	{
		stateMachineComp->ClearActionState();
		return;
	}
	currentDodgeMont = dodgeMont; // Set the current dodge montage to the calculated one

	// 5) Apply dodge movement using a ROOT MOTION CONSTANT FORCE
	UAsyncRootMovement* dodgeRootMovement = locoComp->ApplyRootMotionSourceConstant(duration, dodgeVelocity, velocityOnFinishMode, setVelocityOnFinish, clampVelocityOnFinish, strengthOverTime, bIsAdditive);
	if (!dodgeRootMovement) // Fail-safe if the root movement failed
	{
		stateMachineComp->ClearActionState();
		animInst->Montage_Stop(0.25f, currentDodgeMont);
		currentDodgeMont = nullptr;
		return;
	}
	dodgeRootMovement->OnComplete.AddDynamic(this, &UPlayerCombatComponent::EndDodge);
}

void UPlayerCombatComponent::EndDodge(UAsyncRootMovement* RootMovement)
{
	if (!currentDodgeMont || !animInst) return;

	if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Blue, FString::Printf(TEXT("[PlayerCombat] End Dodge")));

	animInst->Montage_JumpToSection("End", currentDodgeMont);
	animInst->Montage_Resume(currentDodgeMont);
	currentDodgeMont = nullptr;
	stateMachineComp->ClearActionState();
	//if (iCmbtInst && iCmbtInst->HasTag(Tags::StateMachine::Action::Combat::Dodge)) stateMachineComp->ClearActionState();
}

/* -------------------------- Event Handling ----------------------------------------*/
void UPlayerCombatComponent::NotifyHitResult(const FAtkHitData& HitData)
{
	if (!currentAtkData || currentAtkData->chakraCost > 0 || HitData.resolvedReaction == EHitReaction::None || HitData.resolvedReaction == EHitReaction::Nullify || HitData.resolvedReaction == EHitReaction::BlockHit || HitData.resolvedReaction == EHitReaction::Counter) return;
	UpdateChakraMeterPercent(chakraRefundAtk);
}

void UPlayerCombatComponent::ReceieveHit(FAtkHitData& HitData)
{
	if (!EnsureReferences() || !combatResComp) return;

	UWorld* world = GetWorld();
	if (!world) return;

	bool bBlocking = iCombatant->HasTag(Tags::StateMachine::Action::Combat::Block, true);
	if (!bBlocking) return;

	if (HitData.bBlockBreaker) // If the incoming hit can break blocks
	{
		if (bCanBlockBlockBreaker) // If the player can block "block breakers", try it
		{
			if (bPerfectBlockWindow) TryPerfectBlock(HitData); // If the perfect block window is open, try it
			else TryBlock(HitData); // else try a regular block
		}
		else HitData.resolvedReaction = EHitReaction::BlockBreak; // Else the player's block will break
	}
	else if (bPerfectBlockWindow) TryPerfectBlock(HitData); // Else if the perfect block window is open try it
	else TryBlock(HitData); // else try a regular block

	if (HitData.resolvedReaction == EHitReaction::BlockBreak)
	{
		HitData.dmg = 0.0f;
		bBlockBroken = true;
		blockCount = maxBlockHits;
	}
	else if (HitData.resolvedReaction == EHitReaction::BlockHit) HitData.dmg = 0.0f;
	else if (HitData.resolvedReaction == EHitReaction::Nullify) HitData.dmg = 0.0f;

	// Reset block timers
	FTimerManager& timerManager = world->GetTimerManager();
	timerManager.ClearTimer(TH_BlockRegen);
	timerManager.SetTimer(TH_BlockRegenDelay, this, &UPlayerCombatComponent::StartRegenBlockCount, blockRegenDelay, false);
}

void UPlayerCombatComponent::TryBlock(FAtkHitData& HitData)
{
	++blockCount;
	if (blockCount > maxBlockHits) HitData.resolvedReaction = EHitReaction::BlockBreak;
	else                           HitData.resolvedReaction = EHitReaction::BlockHit;
}

void UPlayerCombatComponent::TryPerfectBlock(FAtkHitData& HitData)
{
	FPlayerAtkData* perfectBlockData = GetAtkData(perfectBlockAtkDataID, "Perfect Block");
	if (!perfectBlockData || !perfectBlockData->montage) TryBlock(HitData); // If no perfect block montage, treat it as a regular block
	else
	{
		HitData.resolvedReaction = EHitReaction::Nullify; // Perfect block nullifies the incoming hit

		blockCount = 0; // Perfect blocks reset the block count
		UpdateChakraMeterPercent(chakraRefundPerfectBlock); // Refund chakra to the player

		// Face the damage source
		if (HitData.damager)
		{
			FRotator desiredRot = UKismetMathLibrary::FindLookAtRotation(ownerChar->GetActorLocation(), HitData.damager->GetActorLocation());
			desiredRot.Pitch = 0.0f;
			desiredRot.Roll = 0.0f;
			ownerChar->SetActorRotation(desiredRot);
		}
		else
		{
			FRotator desiredRot = UKismetMathLibrary::FindLookAtRotation(ownerChar->GetActorLocation(), HitData.hitLoc);
			desiredRot.Pitch = 0.0f;
			desiredRot.Roll = 0.0f;
			ownerChar->SetActorRotation(desiredRot);
		}

		// Treat perfect block as entering the attack state since we want the attack state's "Exit State" functionality
		UActionState* attackState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Attack);
		if (!stateMachineComp->ChangeActionState(attackState, true)) stateMachineComp->ClearActionState();

		PerformAttack(perfectBlockData, {0, 0}); // Perform the perfect block montage. The move input is irrelevant
		//if (IDamageable* iDmgblAtkr = Cast<IDamageable>(HitData.damager)) iDmgblAtkr->Countered(ownerChar, "Perfect Block"); // Tell the damager they were perfect blocked
	}
}

void UPlayerCombatComponent::HandleLanded(const FHitResult& Hit) { airDodgeCount = 0; }