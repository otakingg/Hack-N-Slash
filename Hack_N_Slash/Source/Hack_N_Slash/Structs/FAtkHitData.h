#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/RootMotionSource.h"
#include "FAtkHitData.generated.h"

class UNiagaraSystem;

// Defines wether the player needs to be locked on or not to perform an attack
/**
 * Funcions to reference when modifying these ENUM values:
 * UCombatResolutionComponent: ReceiveHit
 * UEnemyBrainComponent: CountsAsHit
 */
UENUM(BlueprintType)
enum class EHitReaction : uint8
{
    None,    // Null
    NoReact, // No hit reaction, but still counts as a hit in the system. EX: Hit VFX & SFX can still play
    Nullify, // No hit reaction, and the system acts as if the hit never happened. EX: No hit VFX/SFX will play
    Air,
    BlockBreak,
    BlockHit,
    BounceGround,
    BounceWall,
    Counter,
    LaunchDown,
    LaunchFwdHard,
    LaunchFwdSoftBack,
    LaunchFwdSoftFront,
    LaunchUp,
    StaggerBack,
    StaggerDownFront1,
    StaggerDownFront2,
    StaggerUpFront1,
    StaggerUpFront2,
    WallSplat
};

UENUM(BlueprintType)
enum class EKnockbackType : uint8
{
    Constant,
    MoveTo
};

// This is the data that will be passed into the custom damage system
USTRUCT(BlueprintType)
struct FAtkHitData
{
    GENERATED_BODY()
    
    //--------------------------------
    // Hit Source
    //--------------------------------

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Source", meta = (ToolTip = "The actor that caused the attack"))
    AActor* attacker = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Source", meta = (ToolTip = "The actor that directly caused damage. Could be the attacker or maybe a projectile spawned by the attacker"))
    AActor* damager = nullptr;

    //--------------------------------
    // Special
    //--------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (Categories = "Attack.Motion."))
	FGameplayTag attackMotion;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ToolTip = "The hit reaction this attack will try to elicit"))
    EHitReaction attackReaction = EHitReaction::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (Categories = "Attack.Type."))
	FGameplayTag attackType;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ToolTip = "Can this attack break blocks?"))
    bool bBlockBreaker = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ToolTip = "Should this attack bypass poise?"))
    bool bBypassPoise = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ToolTip = "Is this the final hit of the attack?"))
    bool bIsFinalHit = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ToolTip = "Is this the first hit of the attack?"))
    bool bIsFirstHit = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ToolTip = "Should this attack reduce the victim's poise to the lowest level?"))
    bool bLowerPoise = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (ClampMin = "0", ToolTip = "If > 0, the victim's poise will be set to 1 for this amount of time. 0 means don't lower"))
    float lowerPoiseDuration = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Special Properties", meta = (Categories = "Element."))
    TArray<FGameplayTag> elements;


    //--------------------------------
    // Numbers
    //--------------------------------

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Numbers")
    float dmg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Numbers")
    float penetration = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Numbers", meta = (ClampMin = 0, ToolTip = "Will = base poise + poise plus"))
    int poise = 0;

    //--------------------------------
    // Knockback
    //--------------------------------

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (ToolTip = "Should the knockback force be a 'Constant' or 'MoveTo' Root Motion Source?"))
    EKnockbackType knockBackType = EKnockbackType::Constant;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback")
    ERootMotionFinishVelocityMode velocityOnFinishMode = ERootMotionFinishVelocityMode::SetVelocity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "VelocityOnFinishMode == ERootMotionFinishVelocityMode::SetVelocity", EditConditionHides))
    FVector velocityOnFinish = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "VelocityOnFinishMode == ERootMotionFinishVelocityMode::ClampVelocity", EditConditionHides, ClampMin = 0))
    float clampVelocityOnFinish = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (ClampMin = "0.0", ToolTip = "How long it'll take for the victim to cover the distance"))
    float duration = 0.25f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ToolTip = "Should this knockback add to existing forces or override them?"))
    bool bAdditive = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ToolTip = "Local-space knockback direction"))
    FVector localDir = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ClampMin = "0.0", ToolTip = "Distance the victim will be moved"))
    float distance = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ToolTip = "How the knockback force will behave over time"))
    UCurveFloat* strengthOverTime = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::MoveTo", EditConditionHides))
	bool bRestrictSpeedToExpected = true;

    FVector moveToLoc = FVector::ZeroVector;

    /* --------- Knockback: Ground Bounce ------*/
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides, ClampMin = 0))
    float gbExtraBounceHeight = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides))
    bool bGBAdditive = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides))
    UCurveFloat* gbSOT = nullptr;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides, ClampMin = 0))
    float gbCVOF = 300.0f;

    //--------------------------------
    // Feedback
    //--------------------------------

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Feedback")
    bool bKilled = false;
    
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Feedback")
    float dmgDealt = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Feedback")
    FVector hitImpactNormal = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Feedback")
    FVector hitImpactPoint = FVector::ZeroVector;
    
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Feedback")
    FVector hitLoc = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
    USoundBase* hitSFX = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
    UNiagaraSystem* hitVFX = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
    FVector hitVFXScale = FVector(1.0f, 1.0f, 1.0f);

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Feedback")
    EHitReaction resolvedReaction = EHitReaction::None;
};