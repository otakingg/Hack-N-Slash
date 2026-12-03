#include "CombatTraceNS.h"
#include "Kismet/KismetMathLibrary.h"

#include "../../Combat/Shared/CombatResolutionComponent.h"
#include "../../Combat/Shared/CombatTraceComponent.h"
#include "../../Characters/Shared/StatsComponent.h"

UCombatTraceNS::UCombatTraceNS()
{
    #if WITH_EDITORONLY_DATA
        NotifyColor = FColor::Red;
    #endif
}

void UCombatTraceNS::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    AActor* owner = MeshComp->GetOwner();
    if (!owner) return;

    UStatsComponent* statsComp = owner->FindComponentByClass<UStatsComponent>();
    if (!statsComp) return;

    UCombatTraceComponent* traceComp = owner->FindComponentByClass<UCombatTraceComponent>();
    if (!traceComp) return;

    UCombatResolutionComponent* combatResComp = owner->FindComponentByClass<UCombatResolutionComponent>();

    FAtkHitData hitData = FAtkHitData::FAtkHitData(); // Create hit data

    // Source
    // Both the attacker and damager are the owner in this case
    hitData.attacker = owner;
    hitData.damager = owner;

    // Special Properties
	hitData.dmg = statsComp->GetStat(EStat::Strength) * dmgMult;
	hitData.penetration = statsComp->GetStat(EStat::Penetration);
	hitData.poise = combatResComp ? combatResComp->GetPoiseCalc() : 0;

	float critRate = statsComp->GetStat(EStat::CritRate);
	if (critRate > 0.0f && UKismetMathLibrary::RandomFloatInRange(0.0f, 1.0f) <= critRate) hitData.dmg *= statsComp->GetStat(EStat::CritDmg);
    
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
    hitData.localDir = localDir.GetSafeNormal();
    hitData.distance = distance;
    hitData.duration = duration;
    hitData.strengthOverTime = strengthOverTime;
    hitData.bRestrictSpeedToExpected = bRestrictSpeedToExpected;
    hitData.moveToLoc = owner->GetActorLocation() + owner->GetActorRotation().RotateVector(moveToOffset);
    hitData.gbExtraBounceHeight = gbExtraBounceHeight;
    hitData.bGBAdditive = bGBAdditive;
    hitData.gbSOT = gbSOT;
    hitData.gbCVOF = gbCVOF;

    // Feedback
    hitData.hitSFX = hitSFX;
    hitData.hitVFX = hitVFX;
    hitData.hitVFXScale = hitVFXScale;

    if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("[CombatTraceNS] Setting Hit Data"));
    traceComp->SetHitData(hitData); // Set the Hit Data the combat trace component will use during hit detection
}

void UCombatTraceNS::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    AActor* owner = MeshComp->GetOwner();
    if (!owner) return;

    UCombatTraceComponent* traceComp = owner->FindComponentByClass<UCombatTraceComponent>();
    if (traceComp) traceComp->Trace(MeshComp, hitBoxes, true);
}

void UCombatTraceNS::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    AActor* owner = MeshComp->GetOwner();
    if (!owner) return;

    UCombatTraceComponent* traceComp = owner->FindComponentByClass<UCombatTraceComponent>();
    if (!traceComp) return;

    if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("[CombatTraceNS] Clearing hit actors"));
    traceComp->ClearHitActors(); // Clear hit actors at the end of the trace to allow any hit actors to be hit again
}