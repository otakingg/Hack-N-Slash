#include "ProjectileBase.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "../../Interfaces/Damageable.h"

AProjectileBase::AProjectileBase()
{
	PrimaryActorTick.bCanEverTick = false;

	projectileMovComp = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Projectile Movement"));
	if (projectileMovComp) projectileMovComp->bAutoActivate = false; // Disable because we want to set parameters 1st
}

void AProjectileBase::Activate() { if (projectileMovComp) projectileMovComp->Activate(); }

void AProjectileBase::AimAtTarget()
{
	if (!target || !projectileMovComp) return;

	FVector actorLoc = GetActorLocation();
	FVector targetLoc = target->GetActorLocation();

    FVector dirToTarget = targetLoc - actorLoc;
	projectileMovComp->Velocity = dirToTarget * projectileMovComp->InitialSpeed; // New Velocity
}

void AProjectileBase::SetRotationFollowsVelocity(bool bRotFollowsVelocity) { if (projectileMovComp) projectileMovComp->bRotationFollowsVelocity = bRotFollowsVelocity; }

void AProjectileBase::HandleDamage(AActor* HitActor, const FHitResult& HitResult)
{
	if (!HitActor) return;

    FAtkHitData hitData = FAtkHitData::FAtkHitData(); // Create hit data

    // Source
	hitData.attacker = GetInstigator(); // The instigator is the one who caused the attack
	hitData.damager = this; // The damager is the direct dealer of damage, which in this case is the projectile itself

    // Special Properties
	hitData.dmg = damage;
	hitData.penetration = penetration;
	hitData.poise = poise;
    
	hitData.attackMotion = attackMotion;
    hitData.attackReaction = attackReaction;
	hitData.attackType = attackType;
    hitData.elements = elements;
    hitData.bBlockBreaker = bBlockBreaker;
    hitData.bBypassPoise = bBypassPoise;
    hitData.bIsFinalHit = bIsFinalHit;
    hitData.bIsFirstHit = bIsFirstHit;
    hitData.lowerPoiseDuration = lowerPoiseDuration;

    // Knockback
    hitData.knockBackType = knockBackType;
    hitData.velocityOnFinishMode = velocityOnFinishMode;
    hitData.velocityOnFinish = velocityOnFinish;
    hitData.clampVelocityOnFinish = clampVelocityOnFinish;
    hitData.bAdditive = bAdditive;
    hitData.localDir = localDir;
    hitData.distance = distance;
    hitData.duration = duration;
    hitData.strengthOverTime = strengthOverTime;
    hitData.bRestrictSpeedToExpected = bRestrictSpeedToExpected;
    hitData.moveToLoc = GetActorLocation() + GetActorRotation().RotateVector(moveToOffset);
    hitData.gbExtraBounceHeight = gbExtraBounceHeight;
    hitData.bGBAdditive = bGBAdditive;
    hitData.gbSOT = gbSOT;
    hitData.gbCVOF = gbCVOF;

    // Feedback
    hitData.hitImpactNormal = HitResult.ImpactNormal;
    hitData.hitImpactPoint = HitResult.ImpactPoint;
	hitData.hitLoc = HitResult.Location;
    hitData.hitSFX = hitSFX;
    hitData.hitVFX = hitVFX;
    hitData.hitVFXScale = hitVFXScale;

	if (IDamageable* iDmgble = Cast<IDamageable>(HitActor))
    {
        iDmgble->ReceiveHit(hitData); // Apply damage via custom damage system
        if (IDamageable* iDmgbleInst = Cast<IDamageable>(GetInstigator())) iDmgbleInst->NotifyHitResult(hitData); // Pass the hit result to the attacker
    }
	else UGameplayStatics::ApplyDamage(HitActor, hitData.dmg, GetInstigatorController(), this, UDamageType::StaticClass()); // Apply damage via Unreal's damage system
}