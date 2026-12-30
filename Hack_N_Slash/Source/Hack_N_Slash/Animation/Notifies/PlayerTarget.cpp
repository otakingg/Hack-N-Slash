#include "PlayerTarget.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetMathLibrary.h"

#include "../../Characters/Shared/LocomotionComponent.h"
#include "../../Combat/Player/PlayerAttackComponent.h"
#include "../../Combat/Player/PlayerTargettingComponent.h"

UPlayerTarget::UPlayerTarget()
{
    #if WITH_EDITORONLY_DATA
        NotifyColor = FColor::Purple;
    #endif
}

void UPlayerTarget::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    ACharacter* ownerChar = MeshComp->GetOwner<ACharacter>();
    if (!ownerChar) return;

    ULocomotionComponent* locoComp = ownerChar->FindComponentByClass<ULocomotionComponent>();
    if (!locoComp) return;

    locoComp->ClearWarpData(); // Always reset warp data, when trying to get another target

    UPlayerAttackComponent* playerAtkComp = ownerChar->FindComponentByClass<UPlayerAttackComponent>();
    if (!playerAtkComp) return;

    UPlayerTargettingComponent* playerTargetingComp = ownerChar->FindComponentByClass<UPlayerTargettingComponent>();
    if (!playerTargetingComp) return;

    float targetingRadius = 0.0f;
    switch (targetingStyle)
    {
        case ETargetingStyle::AlignCam:
            targetingRadius = softRadius;
            break;

        case ETargetingStyle::AlignMove:
            targetingRadius = freeFlowRadius;
            break;

        case ETargetingStyle::AlignMoveOrCam:
        case ETargetingStyle::AlignMoveOrDist:
            targetingRadius = playerAtkComp->move.IsNearlyZero() ? softRadius : freeFlowRadius;
            break;

        case ETargetingStyle::Dist:
            targetingRadius = softRadius;
            break;
        
        default:
            if (bSnapToInputDirectionIfNoTarget) SnapToMoveInputDirection(ownerChar, playerAtkComp->move);
            return;
    }

    playerTargetingComp->SoftTarget(targetingStyle, playerAtkComp->move, targetingRadius, softHeightCeiling);

    AActor* target = playerTargetingComp->GetCurrentTarget();
    if (!target)
    {
        if (bSnapToInputDirectionIfNoTarget) SnapToMoveInputDirection(ownerChar, playerAtkComp->move);
        return;
    }

    FVector targetLoc = target->GetActorLocation();
    if (playerTargetingComp->GetLockedOn() && bLimitWarpDistLockOn && FVector::Dist(ownerChar->GetActorLocation(), targetLoc) > softRadius) return;

    FVector predLoc = targetLoc;
    if (predictionTime > 0)
    {
        if (UMovementComponent* targetMoveComp = target->FindComponentByClass<UMovementComponent>()) predLoc += (targetMoveComp->Velocity * predictionTime);
    }

    FVector warpLoc;
    FRotator warpRot;
    locoComp->CalcWarpLocRot(predLoc, warpLoc, warpRot, offsetDistance, offsetVertical, bIgnorePitch, bIgnoreRoll, bIgnoreYaw, bIgnoreTranslation);
    locoComp->UpdateWarpData(warpLoc, warpRot);

    if (bDebug)
    {
        UWorld* world = ownerChar->GetWorld();
        if (!world) return;

        if (ownerChar->GetActorLocation().Equals(warpLoc, 10.0f)) DrawDebugSphere(world, warpLoc, 25.0f, 12, FColor::Red, false, 2.0f);
        else                                                      DrawDebugSphere(world, warpLoc, 25.0f, 12, FColor::Green, false, 2.0f);
    }
}

void UPlayerTarget::SnapToMoveInputDirection(ACharacter* Owner, FVector2D Input)
{
    if (!Owner || Input.IsNearlyZero()) return;

    // Rotate in direction of input
    const FRotator controlRot = Owner->GetControlRotation();
    const FRotator yawRot(0.f, controlRot.Yaw, 0.f);

    const FVector forward = UKismetMathLibrary::GetForwardVector(yawRot);
    const FVector right   = UKismetMathLibrary::GetRightVector(yawRot);

    FVector worldDir = forward * Input.Y + right * Input.X;
    worldDir.Z = 0.f;
    worldDir.Normalize();

    Owner->SetActorRotation(worldDir.Rotation());
}