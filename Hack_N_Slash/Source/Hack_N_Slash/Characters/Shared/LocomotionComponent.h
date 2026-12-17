#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AsyncRootMovement.h"
#include "../../Structs/MovementModifiers/FMoveModifierFloat.h"
#include "GameFramework/RootMotionSource.h"
#include "LocomotionComponent.generated.h"

// This class handles all the locomotion functionality for characters
// Defines all the properties associated with the different movement modes
// Handles LaunchCharacter, Root Motion Sources, Jumping, etc.

class ICombatant;
class UCharacterMovementComponent;
class UCombatantAnimInstance;
class UMotionWarpingComponent;
class UStateMachineComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class HACK_N_SLASH_API ULocomotionComponent : public UActorComponent
{
    GENERATED_BODY()

protected:
    UPROPERTY(EditAnywhere, Category="Locomotion")
    bool bDebug = false;

    ICombatant* iCombatant = nullptr;
    UPROPERTY(Transient) ACharacter* ownerChar = nullptr;
    UPROPERTY(Transient) UCombatantAnimInstance* animInst = nullptr;
    UPROPERTY(Transient) UMotionWarpingComponent* motionWarpComp = nullptr;
    UPROPERTY(Transient) UCharacterMovementComponent* moveComp = nullptr;
    UPROPERTY(Transient) UStateMachineComponent* stateMachineComp = nullptr;
    UPROPERTY(Transient) UAsyncRootMovement* asyncRootMotionOverride = nullptr; // Stores the active root motion source that overrides movement
    UPROPERTY(Transient) TArray<UAsyncRootMovement*> asyncRootMotionsAdditive; // Stores all the active root motion sources that are additive



    UPROPERTY(EditDefaultsOnly, Category="Locomotion|Jump", meta = (ClampMin="0.0"))
    float jumpZVelocity = 680.0f;

    UPROPERTY(EditDefaultsOnly, Category="Locomotion|Jump", meta = (ClampMin="0.0"))
    float coyoteSeconds = 0.10f; // The duration of the coyote jump window

    UPROPERTY(VisibleAnywhere, Category="Locomotion|Jump")
    float lastGroundedTime = -1000.0f; // Safe default far in past


    UPROPERTY(EditAnywhere, Category = "Locomotion|General", meta = (ClampMin = "0.0"))
    float gravity = 1.5f;

    UPROPERTY(VisibleAnywhere, Category = "Locomotion|General")
    TArray<FMoveModifierFloat> gravityModifiers;

    UPROPERTY(EditAnywhere, Category = "Locomotion|General", meta = (ClampMin = "0.0"))
    float maxAcceleration = 6000.0f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|General", meta = (ClampMin = "0.0"))
    float brakingFrictionFactor = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|General", meta = (ClampMin = "0.0"))
    float brakingFriction = 8.5f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|General")
    bool bUseSeparateBrakingFriction = true;

    

    UPROPERTY(EditAnywhere, Category = "Locomotion|Ground", meta = (ClampMin = "0.0"))
    float groundMaxSpeed = 800.0f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Ground", meta = (ClampMin = "0.0"))
    float groundFriction = 10.0f;
 
    UPROPERTY(EditAnywhere, Category = "Locomotion|Ground", meta = (ClampMin = "0.0"))
    float groundBrakingDecelleration = 5200.0f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Ground")
    FRotator groundRotationRate = FRotator(0.f, 720.0f, 0.0f);



    UPROPERTY(EditAnywhere, Category = "Locomotion|Falling", meta = (ClampMin = "0.0"))
    float fallingAirControl = 0.28;
 
    UPROPERTY(EditAnywhere, Category = "Locomotion|Falling", meta = (ClampMin = "0.0"))
    float fallingAirControlBoostMult = 1.15f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Falling", meta = (ClampMin = "0.0"))
    float fallingAirControlBoostVeloctiyThreshold = 1.15f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Falling", meta = (ClampMin = "0.0"))
    float fallingBrakingDecelleration = 320.0f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Falling", meta = (ClampMin = "0.0"))
    float fallingLateralFriction = 0.22f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Falling")
    FRotator fallingRotationRate = FRotator(0.f, 720.0f, 0.0f);



    UPROPERTY(EditAnywhere, Category = "Locomotion|Flying", meta = (ClampMin = "0.0"))
    float flyingBrakingDecelleration = 320.0f;

    UPROPERTY(EditAnywhere, Category = "Locomotion|Flying")
    FRotator flyingRotationRate = FRotator(0.f, 720.0f, 0.0f);

    virtual void BeginPlay() override;
    
    bool EnsureReferences();

public:
    // Warp properties are used by all the systems that want to warp the character towards a specific location/rotation
    // EX: Motion Warping, Root Motion Source_MoveTo, Rotate To Target Notify State, etc.
    UPROPERTY(BlueprintReadOnly) FVector warpLocation;
    UPROPERTY(BlueprintReadOnly) FRotator warpRotation;

    ULocomotionComponent();

    /* ---------------- Coyote Time ----------------*/
    void UpdateLastGroundedTime();
    bool IsCoyoteJump();

    /* ---------------- Movement Tuning ---------------- */
    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void AddModifierGravity(const FMoveModifierFloat& Modifier)
    {
        gravityModifiers.Add(Modifier);
        RefreshMovementStats();
    }

    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void RemoveModifierGravity(const FMoveModifierFloat& Modifier)
    {
        gravityModifiers.Remove(Modifier);
        RefreshMovementStats();
    }
    
    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void RefreshMovementStats();
    
    /* ---------------- Movement Actions ------------------------------*/
    bool Move(const FVector2D& Move); // Uses the "AddMovementInput" function

    UFUNCTION(BlueprintCallable, Category = "Locomotion", meta = (ToolTip = "Uses the 'MoveToActor' function from the AIController class"))
    void MoveToActorAI(AActor* Actor, const float AcceptanceRadius = 50.0f, const bool bStopOnOverlap = true, const bool bUsePathfinding = true, const bool bCanStrafe = false, const bool bAllowPartialPath = true);

    UFUNCTION(BlueprintCallable, Category = "Locomotion", meta = (ToolTip = "Uses the 'MoveToLocation' function from the AIController class"))
    void MoveToLocationAI(const FVector Loc, const float AcceptanceRadius = 50.0f, const bool bStopOnOverlap = false, const bool bUsePathfinding = true, const bool bProjectDestinationToNavigation = true, const bool bCanStrafe = true, const bool bAllowPartialPath = true);

    bool JumpStart(); // Uses Unreal's "Jump" funciton
    void JumpStop(); // Uses Unreal's "StopJumping" funciton
    void LaunchChar(FVector Velocity, bool OverrideXY = true, bool OverrideZ = true, AActor* Actor = nullptr); // Uses unreal's "LaunchCharacter" function
    
	/* ---------------- Warping ------------------------------*/
    UFUNCTION(BlueprintPure, Category = "Locomotion")
    void CalcWarpLocRot(FVector TargetLoc, FVector& WarpLoc, FRotator& WarpRot, float DistanceOffset, float VerticalOffset = 0.0f, bool bIgnorePitch = true, bool bIgnoreRoll = true, bool bIgnoreYaw = false, bool bIgnoreTranslation = false) const;
    
    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void UpdateWarpData(const FVector& DesiredLoc, const FRotator& DesiredRot);
	
    void ClearWarpData();


    UFUNCTION(BlueprintPure, Category = "Locomotion")
    UAsyncRootMovement* GetActiveRootMotionOverrideSource() const { return asyncRootMotionOverride; }

    UFUNCTION(BlueprintPure, Category = "Locomotion")
    TArray<UAsyncRootMovement*> GetActiveRootMotionAdditiveSources() const { return asyncRootMotionsAdditive; }

    // Exists so blueprints can add a root motion source to this component when calling "Apply Root Motion" Node
    // C++ shouldn't call this function. They should call the below "Apply" functions 
    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void AddRootMotionSource_BP(UAsyncRootMovement* RootMotion, bool bAdditive = false);

    UAsyncRootMovement* ApplyRootMotionSourceConstant(float Duration, FVector Force, ERootMotionFinishVelocityMode VelocityOnFinishMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity, FVector VelocityOnFinish = FVector::ZeroVector, float ClampVelocityOnFinish = 0.0f, UCurveFloat* StrengthOverTime = nullptr, bool bAdditive = false);
    UAsyncRootMovement* ApplyRootMotionSourceJump(FVector Direction, float Distance = 600.0f, float Height = 300.0f, float Duration = 0.6f, ERootMotionFinishVelocityMode VelocityOnFinishMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity, FVector VelocityOnFinish = FVector::ZeroVector, float ClampVelocityOnFinish = 0.0f);
    UAsyncRootMovement* ApplyRootMotionSourceMoveTo(FVector TargetLoc, float Duration, bool bRestrictSpeedToExpected = true, ERootMotionFinishVelocityMode VelocityOnFinishMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity, FVector VelocityOnFinish = FVector::ZeroVector, float ClampVelocityOnFinish = 0.0f);
    UAsyncRootMovement* ApplyRootMotionSourceMoveToDynamic(FVector InitTargetLoc, float Duration, bool bRestrictSpeedToExpected = true, ERootMotionFinishVelocityMode VelocityOnFinishMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity, FVector VelocityOnFinish = FVector::ZeroVector, float ClampVelocityOnFinish = 0.0f);
    UAsyncRootMovement* ApplyRootMotionSourceRadial(FVector Origin, float Radius, float Strength, float Duration, bool bIsPush = true, UCurveFloat* StrengthOverTime = nullptr);

    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void OnRootMotionComplete(UAsyncRootMovement* RootMotion = nullptr); // Cleans up the root motion source when it finishes

    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void ClearRootMotionSource(UAsyncRootMovement* RootMotion); // Cancels the given root motion source's movement and cleans up its reference

    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void ClearRootMotionSourceOverride(); // Cancels the current active root motion override source

    UFUNCTION(BlueprintCallable, Category = "Locomotion")
    void ClearAllRootMotionSources(); // Cancels all the active root motion source and cleans up their references
};
