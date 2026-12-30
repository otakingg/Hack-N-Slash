#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EAtkType.h"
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
	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "All enemies currently engaged in combat"))
	TArray<AActor*> engagedEnemies;

	FTimerHandle TH_AtkRequest;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Is the combat director curretly allowing attacks?"))
	bool bOnCooldownAtk = false;

	UPROPERTY(BlueprintReadWrite, Category = "Combat Director", meta = (ToolTip = "Atk cooldown can only occur if there are more enemies than this engaged in combat"))
	int32 cooldownAtkThreshold = 2;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Max amount of time to wait before allowing attacks"))
	int32 atkRequestCooldownMax = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Min amount of time to wait before allowing attacks"))
	int32 atkRequestCooldownMin = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Limits the type of attacks enemies can use. Assign each enemy attack a threat number"))
    int32 threatCapacity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Current threat capacity"))
	int32 threatCapacityCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ClampMin = 0, ToolTip = "Limits amount of enemies that can attack. Assign each enemy a token number"))
    int32 tokensAtk = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Current token count"))
	int32 tokensAtkCount = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Limits amount of enemies that can attack for specific types. Negative #s means infinite tokens"))
	TMap<EAtkType, int32> tokensAtkTypes;

	UPROPERTY(BlueprintReadOnly, Category = "Combat Director", meta = (ToolTip = "Current token count for each atk type"))
	TMap<EAtkType, int32> tokensAtkTypesCount;

	UFUNCTION() void EndCooldownAtkRequest() { bOnCooldownAtk = false; };

public:
	//virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Combat Director")
	void LoadSettings(UCombatDifficultyData* Settings);


	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this if 'CanAttackMelee' returns true"))
	void RegisterEnemy(AActor* Enemy) { if (Enemy) engagedEnemies.AddUnique(Enemy); }

	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this if 'CanAttackMelee' returns true"))
	void UnregisterEnemy(AActor* Enemy) { if (Enemy) engagedEnemies.Remove(Enemy); }


	UFUNCTION(BlueprintPure, Category = "Combat Director")
    bool CanAttack(int32 Threat, int32 Tokens, EAtkType AtkType) const; // Called by enemies when they want to attack


	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this when a melee attack finishes or is interrupted"))
	void ReleaseAttack(int32 Threat, int32 Tokens, EAtkType AtkType); // Called when an enemy finishes or interrupts its attack

	UFUNCTION(BlueprintCallable, Category = "Combat Director", meta = (ToolTip = "Call this if 'CanAttackMelee' returns true"))
	void ReserveAttack(int32 Threat, int32 Tokens, EAtkType AtkType); // Called when an enemy finishes or interrupts its attack
};
