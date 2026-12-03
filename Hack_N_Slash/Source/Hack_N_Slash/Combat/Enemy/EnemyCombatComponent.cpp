#include "EnemyCombatComponent.h"
#include "GameFramework/Character.h"

#include "../../Interfaces/Combatant.h"
#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../Shared/CombatResolutionComponent.h"
#include "../../Combat/Shared/CombatTraceComponent.h"
#include "../../Structs/FAtkHitData.h"
#include "../../Structs/FEnemyAtkData.h"
#include "../../Characters/Shared/LocomotionComponent.h"
#include "../../Characters/Shared/StateMachineComponent.h"

UEnemyCombatComponent::UEnemyCombatComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UEnemyCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureReferences();
}

bool UEnemyCombatComponent::EnsureReferences()
{
    if (!ownerChar) ownerChar = Cast<ACharacter>(GetOwner());
    if (!ownerChar)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UEnemyCombatComponent] Owner is not an ACharacter: %s"), *GetNameSafe(GetOwner()));
        return false;
    }

	if (!animInst)
	{
		if (USkeletalMeshComponent* skeletalMeshComp = ownerChar->GetMesh()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());
	}
	if (!animInst)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UEnemyCombatComponent] Owner's skeletal mesh does not have a valid combatant animation instance: %s"), *GetNameSafe(ownerChar));
		return false;
	}

	if (!stateMachineComp) stateMachineComp = ownerChar ? ownerChar->FindComponentByClass<UStateMachineComponent>() : nullptr;
	if (!stateMachineComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UEnemyCombatComponent] No StateMachineComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!iCombatant) iCombatant = Cast<ICombatant>(ownerChar);
	if (!iCombatant)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UEnemyCombatComponent] Owner does not implement ICombatant: %s"), *GetNameSafe(ownerChar));
		return false;
	}

	if (!combatResComp) combatResComp = ownerChar ? ownerChar->FindComponentByClass<UCombatResolutionComponent>() : nullptr;
	if (!locoComp) locoComp = ownerChar ? ownerChar->FindComponentByClass<ULocomotionComponent>() : nullptr;
	if (!traceComp) traceComp = ownerChar ? ownerChar->FindComponentByClass<UCombatTraceComponent>() : nullptr;

    return true;
}

bool UEnemyCombatComponent::Attack(const FEnemyAtkData& AtkData)
{
	if (!EnsureReferences() || !AtkData.montage) return false;

	// Try to change to attack state
	if (!stateMachineComp->ChangeActionState(stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Attack), false)) return false;

	if (animInst->PlayMontage(AtkData.montage, AtkData.montageSection)) return true;
	else return false;
}

void UEnemyCombatComponent::ClearTargetingData()
{
	if (traceComp) traceComp->ClearHitActors();
	if (locoComp) locoComp->ClearWarpData();
}

bool UEnemyCombatComponent::Block()
{
	if (!EnsureReferences()) return false;

	// Try to change to block state
	if (stateMachineComp->ChangeActionState(stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Block), false))
	{
		animInst->StopAllMontages(0.25f);
		return true;
	}
	else return false;
}

void UEnemyCombatComponent::ReceieveHit(FAtkHitData& HitData)
{
	if (!EnsureReferences() || !combatResComp) return;

	if (iCombatant->HasTag(Tags::StateMachine::Action::Combat::Block)) // Blocking
	{
		if (HitData.bBlockBreaker) HitData.resolvedReaction = EHitReaction::None; // Normal hit reactions will play when an enemy's block breaks
		else
		{
			HitData.resolvedReaction = EHitReaction::BlockHit; // Succesfully blocked
			HitData.dmg = 0.0f; // No damage on a successfull block
		}
	}
}