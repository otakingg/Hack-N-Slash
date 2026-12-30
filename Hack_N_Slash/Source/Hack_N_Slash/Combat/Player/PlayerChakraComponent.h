#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../../Enums/EChakraNature.h"
#include "PlayerChakraComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnChakraModeUpdate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChakraNatureChange, EChakraNature, NewNature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChakraUpdate, float, NewPercent, float, PrevPercent);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API UPlayerChakraComponent : public UActorComponent
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditAnywhere)
	bool bDebug = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	EChakraNature chakraNature = EChakraNature::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	EChakraNature chakraNaturePrevious = EChakraNature::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bChakraMode = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 100))
	int32 chakraMax = 100;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ClampMin = 0))
	int32 chakraMeter = 0;

	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void ToggleChakraMode();

public:
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChakraModeUpdate OnChakraModeUpdate;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChakraNatureChange OnChakraNatureChange;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChakraUpdate OnChakraUpdate;

	UPlayerChakraComponent();

	/* ---------------- Chakra Meter ---------------------- */
	int32 GetChakraMax() const { return chakraMax; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetChakraMax(int32 Num);

	int32 GetChakraMeter() const { return chakraMeter; }
	bool GetChakraMode() const { return bChakraMode; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetChakraPercentage() const;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void UpdateChakraMeterPercent(float Percent);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void UpdateChakraMeterWhole(int32 Num);


	/* ---------------- Chakra Nature ---------------------- */
	EChakraNature GetChakraNature() const { return chakraNature; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetChakraNature(EChakraNature Nature);
};