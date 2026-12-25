#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CombatDirector.generated.h"

class UCombatDifficultyData;

/**
 * 
 */
UCLASS()
class COMBATMANAGER_API UCombatDirector : public UWorldSubsystem
{
	GENERATED_BODY()

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Combat Director")
	int32 tokensAtkMax = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director")
	int32 tokensAtk = 0;

	/*FTimerHandle TH_AtkRequest;
	bool bOnCooldownAtkRequest = false;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director")
	int32 atkRequestCooldownMax = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director")
	int32 atkRequestCooldownMin = 0;

	//UFUNCTION() void EndCooldownAtkRequest() { bOnCooldownAtkRequest = false; };*/

public:
	//virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	//virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Combat Director")
	void LoadSettings(UCombatDifficultyData* Settings);

	UFUNCTION(BlueprintPure, Category = "Combat Director")
    bool CanAttack(int32 Tokens) const; // Called by enemies when they want to attack

	UFUNCTION(BlueprintCallable, Category = "Combat Director")
	void ReleaseAttack(int32 Tokens); // Called when an enemy finishes or interrupts its attack

	UFUNCTION(BlueprintCallable, Category = "Combat Director")
	void ReserveAttack(int32 Tokens); // Called when an enemy finishes or interrupts its attack
};
