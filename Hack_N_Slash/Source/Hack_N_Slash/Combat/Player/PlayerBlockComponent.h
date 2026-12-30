#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerBlockComponent.generated.h"

class ICombatant;
class UCombatantAnimInstance;
class UPlayerAttackComponent;
class UPlayerChakraComponent;
class UStateMachineComponent;
struct FAtkHitData;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API UPlayerBlockComponent : public UActorComponent
{
	GENERATED_BODY()

protected:
	FTimerHandle TH_BlockPerfect; // Timer handle for disabling perfect block window
	FTimerHandle TH_BlockRegenDelay; // After block breaks, will have to wait before the block starts regenerating
	FTimerHandle TH_BlockRegen; // Block hits will reduce back down to 0 over a period of time

	ICombatant* iCombatant = nullptr;
	UPROPERTY(Transient) UCombatantAnimInstance* animInst = nullptr;
	UPROPERTY(Transient) UPlayerAttackComponent* atkComp = nullptr;
	UPROPERTY(Transient) UPlayerChakraComponent* chakraComp = nullptr;
	UPROPERTY(Transient) UStateMachineComponent* stateMachineComp = nullptr;

	UPROPERTY(EditAnywhere)
	bool bDebug = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ToolTip = "The montage to play when blocking. Include Start, Loop, End & Break sections in the montage"))
	UAnimMontage* blockMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ToolTip = "The montage to play when blocking a hit. Include End & Break sections in the montage"))
	UAnimMontage* blockHitMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (ClampMin = 0, ToolTip = "Max # of hits the player can block before their guard is borken"))
	int32 maxBlockHits = 5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ClampMin = 0, ToolTip = "Number of hits the player has blocked. Will dcrease over time"))
	int32 blockCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "Can't block anymore. Will slowly reset after 'block regen delay' seconds"))
	bool bBlockBroken = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.01, Tooltip = "How long after blocking a hit before it starts regenerating"))
	float blockRegenDelay = 3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.01, Tooltip = "Your current block count will reduce by 1 every 'this' seconds"))
	float blockRegenRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ToolTip = "Can the player block attacks that normally break armor"))
	bool bCanBlockBlockBreaker = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "Is the perfect block window open?"))
	bool bPerfectBlockWindow = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0.01, ToolTip = "Duration of the perfect block window"))
	float perfectBlockWindow = 0.13f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ToolTip = " This name will be searched for in the active attack data table. Will be executed when a perfect block occurs"))
	FName perfectBlockAtkDataID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0, ClampMax = 1, ToolTip = "Percent of chakra regenerated on successfull perfect blocks"))
	float chakraRefundPerfectBlock = 0.1f;

	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool EnsureReferences();
	void TryBlock(FAtkHitData& HitData);
	void TryPerfectBlock(FAtkHitData& HitData);
	UFUNCTION() void StartRegenBlockCount();
	UFUNCTION() void RegenBlockCount();

public:	
	UPlayerBlockComponent();

	bool BlockStart();
	bool BlockHold();
	void BlockStop();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ClosePerfectBlockWindow();

	void ReceieveHit(FAtkHitData& HitData);
};
