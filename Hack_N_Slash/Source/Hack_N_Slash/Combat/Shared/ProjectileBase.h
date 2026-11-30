// Helpful Video: https://youtu.be/hkQ9bEwpfV8?si=Duu4bDhCBd4R4zKx

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../../Interfaces/Damageable.h"
#include "../../Structs/FAtkHitData.h"
#include "ProjectileBase.generated.h"

// Defines the logic for a projectile in this game
// Implements the "Damageable" interface so it can react to being countered

class UBoxComponent;
class UNiagaraSystem;
class UProjectileMovementComponent;

UCLASS()
class HACK_N_SLASH_API AProjectileBase : public AActor, public IDamageable
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ExposeOnSpawn = true))
	bool bDebug = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Projectile", meta = (ToolTip = "Was this projectile countered?"))
	bool bCountered = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ExposeOnSpawn = true))
	bool bIgnoreSelf = true; // Ignore the actor that spawned this projectile?

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (ExposeOnSpawn = true))
	AActor* target = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	USoundBase* spawnSFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	USoundBase* destroyedSFX = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
    UNiagaraSystem* destroyedVFX = nullptr;

    //--------------------------------
    // Special
    //--------------------------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ClampMin = 0))
    float damage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ClampMin = 0))
    float penetration = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ClampMin = 0, ToolTip = "Exact poise used for reaction calculation"))
    int poise = 0;
    
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (Categories = "Attack.Motion."))
	FGameplayTag attackMotion;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ToolTip = "The hit reaction this projectile will try to elicit"))
    EHitReaction attackReaction = EHitReaction::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (Categories = "Attack.Type."))
	FGameplayTag attackType;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ToolTip = "Can this attack break blocks?"))
    bool bBlockBreaker = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ToolTip = "Is this the final hit of the attack?"))
    bool bIsFinalHit = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ToolTip = "Is this the first hit of the attack?"))
    bool bIsFirstHit = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ToolTip = "Should this attack reduce the victim's poise to the lowest level?"))
    bool bLowerPoise = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (ClampMin = "0", EditCondition = "bLowerPoise", EditConditionHides, ToolTip = "How long the victim's poise should be lowered for"))
    float lowerPoiseDuration = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Special Properties", meta = (Categories = "Element."))
    TArray<FGameplayTag> elements;

    //--------------------------------
    // Knockback
    //--------------------------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (ToolTip = "Should the knockback force be a 'Constant' or 'MoveTo' Root Motion Source?"))
    EKnockbackType knockBackType = EKnockbackType::Constant;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides))
    ERootMotionFinishVelocityMode velocityOnFinishMode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "VelocityOnFinishMode == ERootMotionFinishVelocityMode::SetVelocity", EditConditionHides))
    FVector velocityOnFinish = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "VelocityOnFinishMode == ERootMotionFinishVelocityMode::ClampVelocity", EditConditionHides, ClampMin = 0))
    float clampVelocityOnFinish = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (ClampMin = 0, ToolTip = "How long it'll take for the victim to cover the distance"))
    float duration = 0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ToolTip = "Should this add to existing forces or override them?"))
    bool bAdditive = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ToolTip = "How the knockback force will behave over time"))
    UCurveFloat* strengthOverTime = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ToolTip = "Local-space knockback direction. Will be normalized so only direction matters"))
    FVector localDir = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::Constant", EditConditionHides, ClampMin = "0.0", ToolTip = "Distance the victim will be moved"))
    float distance = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::MoveTo", EditConditionHides))
	bool bRestrictSpeedToExpected = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "KnockBackType == EKnockbackType::MoveTo", EditConditionHides, ToolTip = "Will be added to the location of the attacker, which will be the move to location"))
    FVector moveToOffset = {100.0f, 0.0f, 100.0f};

    /* --------- Knockback: Ground Bounce ------*/
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides, ClampMin = 0))
    float gbExtraBounceHeight = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides))
    bool bGBAdditive = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides))
    UCurveFloat* gbSOT = nullptr;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Knockback", meta = (EditCondition = "AttackReaction == EHitReaction::BounceGround", EditConditionHides, ClampMin = 0))
    float gbCVOF = 300.0f;

    //--------------------------------
    // Feedback
    //--------------------------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Feedback")
    USoundBase* hitSFX = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Feedback")
    UNiagaraSystem* hitVFX = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile|Hit Data|Feedback")
    FVector hitVFXScale = FVector(1.0f, 1.0f, 1.0f);

	//virtual void BeginPlay() override;
	//virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void HandleDamage(AActor* HitActor, const FHitResult& HitResult);

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UProjectileMovementComponent* projectileMovComp;

	AProjectileBase();

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void Activate();

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void AimAtTarget();

	void SetDebug(bool bDebugMode) { bDebug = bDebugMode; }
	void SetIgnoreSelf(bool bIgnore) { bIgnoreSelf = bIgnore; }
	void SetTarget(AActor* InTarget) { target = InTarget; }
	void SetRotationFollowsVelocity(bool bRotFollowsVelocity);

	UFUNCTION(BlueprintNativeEvent, Category = "Projectile")
	void CounteredHelper(AActor* Counteror, const FString& Reason);
	virtual void CounteredHelper_Implementation(AActor* Counteror, const FString& Reason) {}

	/* Damageable Interface Functions*/
	virtual void Countered(AActor* Counteror, const FString& Reason) override { CounteredHelper(Counteror, Reason); } // Parry or Perfect Block has succeeded
};
