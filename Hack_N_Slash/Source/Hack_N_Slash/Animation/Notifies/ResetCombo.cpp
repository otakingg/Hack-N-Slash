#include "ResetCombo.h"
#include "../../Combat/Player/PlayerAttackComponent.h"

UResetCombo::UResetCombo()
{
    #if WITH_EDITORONLY_DATA
        NotifyColor = FColor::Red;
    #endif
}

void UResetCombo::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    if (!MeshComp) return;

    AActor* owner = MeshComp->GetOwner();
    if (!owner) return;

    UPlayerAttackComponent* playerAtkComp = owner->FindComponentByClass<UPlayerAttackComponent>();
	if (playerAtkComp) playerAtkComp->ResetCombo();
}