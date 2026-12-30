#include "PlayerBlockComponent.h"
#include "Kismet/KismetMathLibrary.h"

#include "../../Interfaces/Combatant.h"
#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../../Structs/FAtkHitData.h"
#include "PlayerAttackComponent.h"
#include "PlayerChakraComponent.h"
#include "../../Characters/Shared/StateMachineComponent.h"
#include "../../Utility/Tags.h"

UPlayerBlockComponent::UPlayerBlockComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UPlayerBlockComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureReferences();
}

bool UPlayerBlockComponent::EnsureReferences()
{
    AActor* owner = GetOwner();
    if (!owner)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerBlockComponent] Owner is not valid"));
        return false;
    }

	if (!animInst)
	{
		if (USkeletalMeshComponent* skeletalMeshComp = owner->GetComponentByClass<USkeletalMeshComponent>()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());
	}
	if (!animInst)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerBlockComponent] Owner's skeletal mesh does not have a valid UCombatAnimInstance: %s"), *GetNameSafe(owner));
		return false;
	}


	if (!iCombatant) iCombatant = Cast<ICombatant>(owner);
	if (!iCombatant)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerBlockComponent] Owner does not implement ICombatant: %s"), *GetNameSafe(owner));
		return false;
	}

	if (!stateMachineComp) stateMachineComp = owner ? owner->FindComponentByClass<UStateMachineComponent>() : nullptr;
	if (!stateMachineComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerBlockComponent] No StateMachineComponent on: %s"), *GetNameSafe(owner));
        return false;
    }

    if (!atkComp) atkComp = owner ? owner->FindComponentByClass<UPlayerAttackComponent>() : nullptr;
    if (!chakraComp) chakraComp = owner ? owner->FindComponentByClass<UPlayerChakraComponent>() : nullptr;

    return true;
}

bool UPlayerBlockComponent::BlockStart()
{
	UWorld* world = GetWorld();
	if (!world || !EnsureReferences() || !blockMontage) return false;

	if (animInst->PlayMontage(blockMontage)) // Try to play block montage
	{
		bPerfectBlockWindow = true; // Open perfect block window
		world->GetTimerManager().SetTimer(TH_BlockPerfect, this, &UPlayerBlockComponent::ClosePerfectBlockWindow, perfectBlockWindow, false);
		return true;
	}
	else return false;
}

bool UPlayerBlockComponent::BlockHold()
{
	if (!EnsureReferences() || !blockMontage) return false;

	if (animInst->PlayMontage(blockMontage)) return true;
	else return false;
}

void UPlayerBlockComponent::BlockStop() { if (animInst && blockMontage) animInst->Montage_JumpToSection("End", blockMontage); }

void UPlayerBlockComponent::ClosePerfectBlockWindow()
{
	if (UWorld* world = GetWorld())
	{
		FTimerManager& timerManager = world->GetTimerManager();
		if (timerManager.IsTimerActive(TH_BlockPerfect)) timerManager.ClearTimer(TH_BlockPerfect);
	}
	bPerfectBlockWindow = false;
}

void UPlayerBlockComponent::StartRegenBlockCount()
{
	UWorld* world = GetWorld();
	if (!world) return;

	bBlockBroken = false;
	world->GetTimerManager().SetTimer(TH_BlockRegen, this, &UPlayerBlockComponent::RegenBlockCount, blockRegenRate, true);
}

void UPlayerBlockComponent::RegenBlockCount()
{	
	--blockCount;
	blockCount = FMath::Clamp(blockCount, 0, maxBlockHits);

	if (blockCount <= 0) if (UWorld* world = GetWorld()) world->GetTimerManager().ClearTimer(TH_BlockRegen);
}

void UPlayerBlockComponent::ReceieveHit(FAtkHitData& HitData)
{
	if (!EnsureReferences()) return;

	UWorld* world = GetWorld();
	if (!world || !iCombatant->HasTag(Tags::StateMachine::Action::Combat::Block, true)) return;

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
	timerManager.SetTimer(TH_BlockRegenDelay, this, &UPlayerBlockComponent::StartRegenBlockCount, blockRegenDelay, false);
}

void UPlayerBlockComponent::TryBlock(FAtkHitData &HitData)
{
	++blockCount;
	if (blockCount > maxBlockHits) HitData.resolvedReaction = EHitReaction::BlockBreak;
	else                           HitData.resolvedReaction = EHitReaction::BlockHit;
}

void UPlayerBlockComponent::TryPerfectBlock(FAtkHitData& HitData)
{
	FPlayerAtkData* perfectBlockData = atkComp ? atkComp->GetAtkData(perfectBlockAtkDataID, "Perfect Block") : nullptr;
	if (!perfectBlockData || !perfectBlockData->montage) TryBlock(HitData); // If no perfect block montage, treat it as a regular block
	else
	{
		HitData.resolvedReaction = EHitReaction::Nullify; // Perfect block nullifies the incoming hit

		blockCount = 0; // Perfect blocks reset the block count
		if (chakraComp) chakraComp->UpdateChakraMeterPercent(chakraRefundPerfectBlock); // Refund chakra to the player

		// Face the damage source
        AActor* owner = GetOwner();
		if (owner && HitData.damager)
		{
			FRotator desiredRot = UKismetMathLibrary::FindLookAtRotation(owner->GetActorLocation(), HitData.damager->GetActorLocation());
			desiredRot.Pitch = 0.0f;
			desiredRot.Roll = 0.0f;
			owner->SetActorRotation(desiredRot);
		}
		else if (owner)
		{
			FRotator desiredRot = UKismetMathLibrary::FindLookAtRotation(owner->GetActorLocation(), HitData.hitLoc);
			desiredRot.Pitch = 0.0f;
			desiredRot.Roll = 0.0f;
			owner->SetActorRotation(desiredRot);
		}

		// Treat perfect block as entering the attack state since we want the attack state's "Exit State" functionality
		UActionState* attackState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Attack);
		if (stateMachineComp->ChangeActionState(attackState, true)) atkComp->Attack(perfectBlockData, {0, 0});
		else stateMachineComp->ClearActionState();
	}
}
