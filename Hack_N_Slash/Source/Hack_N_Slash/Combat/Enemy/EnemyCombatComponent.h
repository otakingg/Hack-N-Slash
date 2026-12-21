#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyCombatComponent.generated.h"

// This class handles all the enemy combat functionality
// Attacking, Blocking, etc.

class ICombatant;
class UCombatantAnimInstance;
class UStateMachineComponent;
struct FAtkHitData;
struct FEnemyAtkData;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API UEnemyCombatComponent : public UActorComponent
{
	GENERATED_BODY()

protected:
	ICombatant* iCombatant = nullptr;
	UPROPERTY(Transient) APawn* ownerPawn = nullptr;
	UPROPERTY(Transient) UCombatantAnimInstance* animInst = nullptr;
	UPROPERTY(Transient) UStateMachineComponent* stateMachineComp = nullptr;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	bool bDebug = false;

	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool EnsureReferences();

public:
	UEnemyCombatComponent();

	/* -------------------- Attack -----------------------*/
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Attack(const FEnemyAtkData& AtkData);

	/* ----------------- Block ---------------*/
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Block();

	/* -------------------- Event Handling -----------------------*/
	void ReceieveHit(FAtkHitData& HitData); // Handles addtional functionality the enemy wants when processing a hit
};