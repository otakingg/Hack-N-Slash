#include "AirFloat.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "../../Characters/Shared/LocomotionComponent.h"
#include "../../Utility/Tags.h"

UAirFloat::UAirFloat()
{
    #if WITH_EDITORONLY_DATA
        NotifyColor = FColor(0, 255, 255);
    #endif
}

void UAirFloat::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    ACharacter* ownerChar = MeshComp->GetOwner<ACharacter>();
    if (!ownerChar) return;

    UCharacterMovementComponent* charMoveComp = ownerChar->GetCharacterMovement();
    if (!charMoveComp) return;

    ULocomotionComponent* locoComp = ownerChar->FindComponentByClass<ULocomotionComponent>();
    if (!locoComp) return;

    if (ownerChar->IsJumpProvidingForce()) ownerChar->StopJumping();

    locoComp->AddModifierGravity(gravityModifier); // Add the gravity modifier

    // An aerial attack cancels upward momentum and limits downward momentum
    if (charMoveComp->Velocity.Z < minFallSpeed) charMoveComp->Velocity.Z = minFallSpeed;
    else if (bRestrictUpwardVelocity && charMoveComp->Velocity.Z > 0.0f) charMoveComp->Velocity.Z = 0.0f;
}

void UAirFloat::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    AActor* owner = MeshComp->GetOwner();
    if (!owner) return;

    ULocomotionComponent* locoComp = owner->FindComponentByClass<ULocomotionComponent>();
    if (locoComp) locoComp->RemoveModifierGravity(gravityModifier);
}