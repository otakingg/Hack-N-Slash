#include "PlayerDodgeComponent.h"
#include "GameFramework/Character.h"

#include "../../Interfaces/Combatant.h"
#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../../Characters/Player/PlayerInputComponent.h"
#include "../../Characters/Shared/LocomotionComponent.h"
#include "../../Characters/Shared/StateMachineComponent.h"

UPlayerDodgeComponent::UPlayerDodgeComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UPlayerDodgeComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureReferences();

	if (ownerChar) ownerChar->LandedDelegate.AddDynamic(this, &UPlayerDodgeComponent::HandleLanded);
}

bool UPlayerDodgeComponent::EnsureReferences()
{
    if (!ownerChar) ownerChar = Cast<ACharacter>(GetOwner());
    if (!ownerChar)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerDodgeComponent] Owner is not an ACharacter: %s"), *GetNameSafe(GetOwner()));
        return false;
    }

	if (!animInst)
	{
		if (USkeletalMeshComponent* skeletalMeshComp = ownerChar->GetMesh()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());
	}
	if (!animInst)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerDodgeComponent] Owner's skeletal mesh does not have a valid base char animation instance: %s"), *GetNameSafe(ownerChar));
		return false;
	}

	if (!iCombatant) iCombatant = Cast<ICombatant>(ownerChar);
	if (!iCombatant)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerDodgeComponent] Owner does not implement ICombatant: %s"), *GetNameSafe(ownerChar));
		return false;
	}

	if (!inputComp) inputComp = ownerChar->FindComponentByClass<UPlayerInputComponent>();
	if (!inputComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerDodgeComponent] No PlayerInputComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!locoComp) locoComp = ownerChar->FindComponentByClass<ULocomotionComponent>();
	if (!locoComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerDodgeComponent] No LocomotionComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!stateMachineComp) stateMachineComp = ownerChar ? ownerChar->FindComponentByClass<UStateMachineComponent>() : nullptr;
	if (!stateMachineComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerDodgeComponent] No StateMachineComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }
    return true;
}

bool UPlayerDodgeComponent::Dodge(const FVector2D& Move)
{
	if (!EnsureReferences()) return false;

	UWorld* world = GetWorld();
	if (!world) return false;

	// 1) Get the appropriate dodge montage
	currentDodgeMont = nullptr;
	UAnimMontage* dodgeMont = nullptr;

	if (iCombatant->HasTag(Tags::StateMachine::Movement::Airborne))
	{
		++airDodgeCount; // Increase air dodge count
		airDodgeCount = FMath::Clamp(airDodgeCount, 0, maxAirDodges);
		dodgeMont = airDodgeMont; // Use the air dodge montage
	}
	else dodgeMont = groundDodgeMont; // Use the gorund dodge montage

	// 2) Calc dodge velocity, then rotate in that direction if necessary
	if (!Move.IsNearlyZero()) // If move input isn't 0 we need to rotate in that direction
	{
		AActor* target = iCombatant->GetCurrentTarget();
		FVector localForward, localRight;
		const FVector dodgeWorldDir = inputComp->GetInputWorldDirRelativeToCamOrTarget(Move, localForward, localRight, target);

		ownerChar->SetActorRotation(dodgeWorldDir.Rotation()); // Rotate in the direction of the dodge
	}
	FVector dodgeVelocity = ownerChar->GetActorForwardVector() * (distance / duration); // Calculate the necessary velocity to cover the dodge distance in the desired duration

	// 3) Play the dodge montage
	if (!animInst->PlayMontage(dodgeMont)) return false;
	currentDodgeMont = dodgeMont; // Set the current dodge montage to the calculated one

	// 4) Apply dodge movement using a ROOT MOTION CONSTANT FORCE
	UAsyncRootMovement* dodgeRootMovement = locoComp->ApplyRootMotionSourceConstant(duration, dodgeVelocity, velocityOnFinishMode, setVelocityOnFinish, clampVelocityOnFinish, strengthOverTime, bIsAdditive);
    if (IsValid(dodgeRootMovement))
    {
        dodgeRootMovement->OnComplete.AddDynamic(this, &UPlayerDodgeComponent::DodgeEnd);
        return true;
    }
    else
    {
		animInst->Montage_Stop(0.25f, currentDodgeMont);
		currentDodgeMont = nullptr;
		return false;
    }
}

void UPlayerDodgeComponent::DodgeEnd(UAsyncRootMovement *RootMotion)
{
	if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Blue, FString::Printf(TEXT("[PlayerDodgeComponent] Dodge End")));

    if (animInst)
    {
        animInst->Montage_JumpToSection("End", currentDodgeMont); // Jump to "End" section of dodge montage
        animInst->Montage_Resume(currentDodgeMont);               // Resume it in case it needs to be resumed
    }
	currentDodgeMont = nullptr;                                   // Over so null out the current dodge montage
    if (stateMachineComp) stateMachineComp->ClearActionState();   // Dodge is over, so clear action state
	SprintStart();   
}

void UPlayerDodgeComponent::SprintStart() { if (locoComp && inputComp && !inputComp->GetMoveInput().IsNearlyZero()) locoComp->AddModifierFallWalkSpeedMax(sprintFallWalkSpeedModifier); }
void UPlayerDodgeComponent::SprintStop() { if (locoComp) locoComp->RemoveModifierFallWalkSpeedMax(sprintFallWalkSpeedModifier); }