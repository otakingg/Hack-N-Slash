#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CombatDirector.generated.h"

class UCombatDifficultyData;

/**
 * Handles combat management for the game
 * Limits the number of enemies that can attack (Tokens)
 * Limits the types of attacks enemies can perform (Threat Capacity)
 */
UCLASS()
class COMBATMANAGER_API UCombatDirector : public UWorldSubsystem
{
	GENERATED_BODY()

protected:
	FTimerHandle TH_AtkRequest;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Is the combat director curretly allowing attacks?"))
	bool bOnCooldownAtk = false;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Max amount of time to wait before allowing attacks"))
	int32 atkRequestCooldownMax = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Min amount of time to wait before allowing attacks"))
	int32 atkRequestCooldownMin = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Limits the type of attacks enemies can use. Assign each enemy attack a threat number"))
    int32 threatCapacity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Current threat capacity"))
	int32 threatCapacityCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Limits amount of enemies that can melee attack. Assign each enemy a token number"))
    int32 tokensAtkMelee = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Amount of melee tokens currently available"))
	int32 tokensAtkMeleeCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Limits amount of enemies that can range attack. Assign each enemy a token number"))
    int32 tokensAtkRange = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Amount of melee tokens currently available"))
	int32 tokensAtkRangeCount = 0;

	UFUNCTION() void EndCooldownAtkRequest() { bOnCooldownAtk = false; };

public:
	//virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Combat Director")
	void LoadSettings(UCombatDifficultyData* Settings);


	UFUNCTION(BlueprintPure, Category = "Combat Director")
    bool CanAttackMelee(int32 Threat, int32 Tokens) const; // Called by enemies when they want to melee attack

	UFUNCTION(BlueprintPure, Category = "Combat Director")
    bool CanAttackRange(int32 Threat, int32 Tokens) const; // Called by enemies when they want to melee attack


	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this when a melee attack finishes or is interrupted"))
	void ReleaseAttackMelee(int32 Threat, int32 Tokens); // Called when an enemy finishes or interrupts its attack

	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this when a range attack finishes or is interrupted"))
	void ReleaseAttackRange(int32 Threat, int32 Tokens); // Called when an enemy finishes or interrupts its attack

	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this if 'CanAttackMelee' returns true"))
	void ReserveAttackMelee(int32 Threat, int32 Tokens); // Called when an enemy finishes or interrupts its attack

	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this if 'CanAttackRange' returns true"))
	void ReserveAttackRange(int32 Threat, int32 Tokens); // Called when an enemy finishes or interrupts its attack
};
