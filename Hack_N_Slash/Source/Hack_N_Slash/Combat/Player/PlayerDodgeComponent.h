#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../../Structs/MovementModifiers/FMoveModifierFloat.h"
#include "GameFramework/RootMotionSource.h"
#include "PlayerDodgeComponent.generated.h"

class ICombatant;
class UCombatantAnimInstance;
class ULocomotionComponent;
class UPlayerInputComponent;
class UStateMachineComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API UPlayerDodgeComponent : public UActorComponent
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditAnywhere)
	bool bDebug = false;

	UPROPERTY(Transient) UCombatantAnimInstance* animInst = nullptr;
	ICombatant* iCombatant = nullptr;
	UPROPERTY(Transient) UPlayerInputComponent* inputComp = nullptr;
	UPROPERTY(Transient) ULocomotionComponent* locoComp = nullptr;
	UPROPERTY(Transient) ACharacter* ownerChar = nullptr;
	UPROPERTY(Transient) UStateMachineComponent* stateMachineComp = nullptr;

	UAnimMontage* currentDodgeMont = nullptr; // Stores the current dodge montage playing

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	UAnimMontage* airDodgeMont = nullptr; // The montage to play for dodging in the air

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	UAnimMontage* groundDodgeMont = nullptr; // The montage to play for dodging on the ground

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = 0, ToolTip = "Max # of dodges the player can do in the air"))
	int32 maxAirDodges = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ClampMin = 0))
	int32 airDodgeCount = 0; // Number of dodges the player has done in the air

	UPROPERTY(EditDefaultsOnly, meta = (ClampMin = 0))
	float distance = 600.0f; // Dodge distance

	UPROPERTY(EditDefaultsOnly, meta = (ClampMin = 0))
	float duration = 0.2f; // Dodge duration

	UPROPERTY(EditDefaultsOnly, meta = (ToolTip = "Should the dodge be additive or override the character's existing velocity"))
    bool bIsAdditive = false;

    UPROPERTY(EditDefaultsOnly, meta = (ToolTip = "Behavior of the dodge velocity over time"))
    UCurveFloat* strengthOverTime = nullptr;

	UPROPERTY(EditDefaultsOnly)
    ERootMotionFinishVelocityMode velocityOnFinishMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;

	UPROPERTY(EditDefaultsOnly, meta = (EditCondition = "VelocityOnFinishMode == ERootMotionFinishVelocityMode::SetVelocity", EditConditionHides, ToolTip = "Velocity to set after movement finishes in SetVelocity mode. Ignored otherwise"))
    FVector setVelocityOnFinish = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, meta = (EditCondition = "VelocityOnFinishMode == ERootMotionFinishVelocityMode::ClampVelocity", EditConditionHides, ClampMin = 0, ToolTip = "Clamp value to use after movement finishes in Clamp mode. Ignored otherwise"))
    float clampVelocityOnFinish = 0.0f;

	UPROPERTY(EditDefaultsOnly)
	FMoveModifierFloat sprintFallWalkSpeedModifier;

	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	bool EnsureReferences();
	UFUNCTION() void DodgeEnd(UAsyncRootMovement* RootMotion);
	void SprintStart();
	UFUNCTION() void HandleLanded(const FHitResult& Hit) { airDodgeCount = 0; } // Handles functionality for when the player lands on the gorund

public:
	UPlayerDodgeComponent();

	bool Dodge(const FVector2D& Move = FVector2D::ZeroVector);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SprintStop(); // Call this during all action states' "Exit State" function except "Jump". Jump is exempt so the player can keep their speed when jumping
	
	UFUNCTION(BlueprintPure, Category = "Combat")
	UAnimMontage* GetCurrentDodgeMontage() const { return currentDodgeMont; }
};
