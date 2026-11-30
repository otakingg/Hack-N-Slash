#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyCombatComponent.generated.h"

// This class handles all the enemy combat functionality
// Attacking, Blocking, etc.

class ICombatant;
class UCombatantAnimInstance;
class UCombatResolutionComponent;
class UCombatTraceComponent;
class ULocomotionComponent;
class UStateMachineComponent;
struct FAtkHitData;
struct FEnemyAtkData;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API UEnemyCombatComponent : public UActorComponent
{
	GENERATED_BODY()

private:
	ICombatant* iCombatant = nullptr;
	UPROPERTY(Transient) UCombatantAnimInstance* animInst = nullptr;
	UPROPERTY(Transient) ACharacter* ownerChar = nullptr;
	UPROPERTY(Transient) UStateMachineComponent* stateMachineComp = nullptr;
	UPROPERTY(Transient) UCombatResolutionComponent* combatResComp = nullptr;
	UPROPERTY(Transient) UCombatTraceComponent* traceComp = nullptr;
	UPROPERTY(Transient) ULocomotionComponent* locoComp = nullptr;
	FTimerHandle TH_Vulnerable; // Timer handle for ending the vulnerability window

	bool EnsureReferences();

protected:
	UPROPERTY(EditAnywhere, Category = "Combat")
	bool bDebug = false;

	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    //--------------------------------
    // Vulnerability
    //--------------------------------

    void EnterVulnerable(float Duration); // Sets poise to -1
    UFUNCTION() void ExitVulnerable(); // Returns poise back to what it was

public:
	UEnemyCombatComponent();

	/* ----------------- Intents ---------------*/
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Attack(const FEnemyAtkData& AtkData);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Block();

	/* -------------------- Attack -----------------------*/
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ClearTargetingData(); // Call this in the enemy Attack State's "Exit" function

	/* -------------------- Event Handling -----------------------*/
	void ReceieveHit(FAtkHitData& HitData); // Handles addtional functionality the enemy wants when processing a hit
};