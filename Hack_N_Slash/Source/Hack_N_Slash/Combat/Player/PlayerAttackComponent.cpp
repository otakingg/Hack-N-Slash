#include "PlayerAttackComponent.h"

#include "../../Interfaces/Combatant.h"
#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../../Structs/FAtkHitData.h"
#include "PlayerChakraComponent.h"
#include "../../Characters/Player/PlayerInputComponent.h"
#include "../../Utility/Tags.h"

UPlayerAttackComponent::UPlayerAttackComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UPlayerAttackComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureReferences();
}

bool UPlayerAttackComponent::EnsureReferences()
{
    AActor* owner = GetOwner();
    if (!owner)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerAttackComponent] Owner is not valid"));
        return false;
    }

	if (!animInst)
	{
		if (USkeletalMeshComponent* skeletalMeshComp = owner->GetComponentByClass<USkeletalMeshComponent>()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());
	}
	if (!animInst)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerAttackComponent] Owner's skeletal mesh does not have a valid UCombatAnimInstance: %s"), *GetNameSafe(owner));
		return false;
	}

	if (!iCombatant) iCombatant = Cast<ICombatant>(owner);
	if (!iCombatant)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UPlayerAttackComponent] Owner does not implement ICombatant: %s"), *GetNameSafe(owner));
		return false;
	}

	if (!inputComp) inputComp = owner->FindComponentByClass<UPlayerInputComponent>();
	if (!inputComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerAttackComponent] No PlayerInputComponent on: %s"), *GetNameSafe(owner));
        return false;
    }

	if (!chakraComp) chakraComp = owner->FindComponentByClass<UPlayerChakraComponent>();
	if (!chakraComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerAttackComponent] No PlayerChakraComponent on: %s"), *GetNameSafe(owner));
        return false;
    }


    return true;
}

bool UPlayerAttackComponent::Attack(FPlayerAtkData* AtkData, const FVector2D& Move)
{
	if (!EnsureReferences() || !AtkData) return false;

	currentAtkData = AtkData; // Set current attack data to new attack data
	move = Move; // Set current move stick value to new move stick value
	bResetCombo = false; // Every attack sets this to false. Use animation notifies to set it to true

	if (animInst->PlayMontage(currentAtkData->montage, currentAtkData->montageSection))
	{
		chakraComp->UpdateChakraMeterWhole(-AtkData->chakraCost); // Reduce chakra by the attack's cost
		return true;
	}
	else return false;
}

void UPlayerAttackComponent::ClearAtkData()
{
	currentAtkData = nullptr;
	move = FVector2D::ZeroVector;
}

FPlayerAtkData* UPlayerAttackComponent::GetAtkDataByContext(const FGameplayTag& ActionTag, const FVector2D& Move) const
{
	if (!chakraComp) return nullptr;

	EChakraNature chakraNature = chakraComp->GetChakraNature();

	UDataTable* activeAtkDT = atkDataTBs[chakraNature];
	if (!activeAtkDT) return nullptr;

	FPlayerAtkData* nextAtkData = nullptr; // Respresents the attack we'll be selecting

	if (!currentAtkData || bResetCombo) // Search every row in the active data table if the system doesn't have a current attack already OR the system wants to start from scratch
	{
		static const FString contextStr(TEXT("[PlayerAttackComp] Getting Initial Attack"));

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
		static const FString contextStr(TEXT("[PlayerAttackComp] Getting Next Attack"));

		TArray<FName> nextAtkIDs;
		if (chakraNature == EChakraNature::None)           nextAtkIDs = currentAtkData->nextAtkIDsBase;
		else if (chakraNature == EChakraNature::Lightning) nextAtkIDs = currentAtkData->nextAtkIDsLightning;
		else if (chakraNature == EChakraNature::Fire)      nextAtkIDs = currentAtkData->nextAtkIDsFire;
		else if (chakraNature == EChakraNature::Wind)      nextAtkIDs = currentAtkData->nextAtkIDsWind;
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

bool UPlayerAttackComponent::IsAtkContextValid(const FPlayerAtkData& AtkData, const FGameplayTag& PlayerAction, const FVector2D& Move) const
{	
	const bool bActionMatch = AtkData.actionTag == PlayerAction; // Does the player action match this attack's required action? EX: Attack.Heavy.Hold

	const bool bChakraCostMatch = chakraComp->GetChakraMeter() >= AtkData.chakraCost; // Enough chakra?

	const bool bChakraModeMatch = AtkData.bChakraMode == chakraComp->GetChakraMode(); // Do the chakra modes match?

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
		bLockRequirementMatch = iCombatant && !iCombatant->GetLockedOn();
		break;
	
	case ELockRequirement::On:
		bLockRequirementMatch = iCombatant && iCombatant->GetLockedOn();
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
		AActor* target = iCombatant ? iCombatant->GetCurrentTarget() : nullptr;
		ICombatant* iCombatantTarget = Cast<ICombatant>(target);
		bMovementStateTargetMatch = iCombatantTarget ? iCombatantTarget->HasTag(AtkData.movementStateTarget) : false;
	}
	
    return bActionMatch && bChakraCostMatch && bChakraModeMatch && bInputDelayMatch && bInputHoldTimeMatch && bLockRequirementMatch && bMoveInputMatch && bMovementStatePlayerMatch && bMovementStateTargetMatch;
}

bool UPlayerAttackComponent::HasHigherAtkPriority(FPlayerAtkData* CurrentChoice, FPlayerAtkData* EvaluatingChoice) const
{
	if (!EvaluatingChoice) return false; // Null so obviously we can't choose it

	if (!CurrentChoice) return true; // Current choice is null, so obviously choose the new one

	if (EvaluatingChoice->moveInputPriority > CurrentChoice->moveInputPriority) return true; // Move prioirty is the most important

	return EvaluatingChoice->bInputDelay && !CurrentChoice->bInputDelay; // Input Delay has next prioirty
}

FPlayerAtkData* UPlayerAttackComponent::GetAtkData(const FName& ID, const FString& Reason, UDataTable* DataTable) const
{
	if (DataTable) return DataTable->FindRow<FPlayerAtkData>(ID, Reason);
	else if (chakraComp)
	{
		UDataTable* atkDataTable = atkDataTBs[chakraComp->GetChakraNature()];
		return atkDataTable ? atkDataTable->FindRow<FPlayerAtkData>(ID, Reason) : nullptr;
	}
	else return nullptr;
}

FPlayerAtkData UPlayerAttackComponent::GetAtkData_BP(const FName& ID, const FString& Reason, UDataTable* DataTable) const
{
	FPlayerAtkData* atkData = GetAtkData(ID, Reason, DataTable);
	return atkData ? *atkData : FPlayerAtkData();
}

void UPlayerAttackComponent::NotifyHitResult(const FAtkHitData& HitData)
{
	if (!chakraComp || !currentAtkData || currentAtkData->chakraCost > 0 ||
		HitData.resolvedReaction == EHitReaction::None || HitData.resolvedReaction == EHitReaction::Nullify
		|| HitData.resolvedReaction == EHitReaction::BlockHit || HitData.resolvedReaction == EHitReaction::BlockBreak || HitData.resolvedReaction == EHitReaction::Counter) return;
	chakraComp->UpdateChakraMeterPercent(chakraRefund);
}