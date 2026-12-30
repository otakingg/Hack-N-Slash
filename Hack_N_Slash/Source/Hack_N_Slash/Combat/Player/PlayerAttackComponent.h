#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../../Enums/EChakraNature.h"
#include "../../Structs/FPlayerAtkData.h"
#include "PlayerAttackComponent.generated.h"

class ICombatant;
class UCombatantAnimInstance;
class UPlayerChakraComponent;
class UPlayerInputComponent;
struct FAtkHitData;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API UPlayerAttackComponent : public UActorComponent
{
	GENERATED_BODY()

protected:
	FPlayerAtkData* currentAtkData = nullptr; // Stores the current attack data the player has
	ICombatant* iCombatant = nullptr;
	UPROPERTY(Transient) UCombatantAnimInstance* animInst = nullptr;
	UPROPERTY(Transient) UPlayerChakraComponent* chakraComp = nullptr;
	UPROPERTY(Transient) UPlayerInputComponent* inputComp = nullptr;

	UPROPERTY(EditAnywhere)
	bool bDebug = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TMap<EChakraNature, UDataTable*> atkDataTBs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "Has the player sucessfully waited before attacking again. Used for attacks that require a slight input delay. Will be opened by the anim notify system"))
	bool bAtkDelayWindow = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "Should player attack selection start from scratch?"))
	bool bResetCombo = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0, ClampMax = 1, ToolTip = "Percent of chakra regenerated on successfull attack hits"))
	float chakraRefund = 0.05f;

	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool EnsureReferences();
    bool IsAtkContextValid(const FPlayerAtkData& AtkData, const FGameplayTag& PlayerAction, const FVector2D& Move) const; // Context-based attack selection
	bool HasHigherAtkPriority(FPlayerAtkData* CurrentChoice, FPlayerAtkData* EvaluatingChoice) const; // Does the attack we're looking at have > prioirty than the current choice

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "Holds the move input of the last attack. Used by anim notifies for player targeting"))
	FVector2D move = FVector2D::ZeroVector;

	UPlayerAttackComponent();

    bool Attack(FPlayerAtkData* AtkData, const FVector2D& Move); // Actually performs the attack (Plays the montage, sets the current attack data, etc.)

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ClearAtkData(); // Call this in the player's Attack State "Exit" function

	FPlayerAtkData* GetAtkData(const FName& ID, const FString& Reason, UDataTable* DataTable = nullptr) const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	FPlayerAtkData GetAtkData_BP(const FName& ID, const FString& Reason, UDataTable* DataTable = nullptr) const;

	FPlayerAtkData* GetAtkDataByContext(const FGameplayTag& ActionTag, const FVector2D& Move) const; // Searches the active attack data table for valid attacks based on player context

	void ResetCombo() { bResetCombo = true; }
	void SetAtkDelayWindow(bool bflag) { bAtkDelayWindow = bflag; }

	void NotifyHitResult(const FAtkHitData& HitData); // Lets the player know iformaiton about their hit
};
