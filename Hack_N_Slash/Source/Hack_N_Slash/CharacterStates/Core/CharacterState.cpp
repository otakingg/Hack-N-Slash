#include "CharacterState.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "../../Animation/AnimInstances/CombatantAnimInstance.h"
#include "../../Interfaces/Combatant.h"
#include "../../Characters/Shared/LocomotionComponent.h"
#include "../../Characters/Shared/StateMachineComponent.h"

/*--------------------------------- UCharacterState ---------------------------------*/
bool UCharacterState::CanEnterState_Implementation(const UCharacterState* CurrentState) const { return ownerStateMachineComp && iCombatant && ownerChar && moveComp; }

void UCharacterState::Initialize_Implementation(UStateMachineComponent* InSM, ACharacter* InOwner)
{
    if (bInitialized) return;

    ownerStateMachineComp = InSM;
    ownerChar = InOwner;
    if (USkeletalMeshComponent* skeletalMeshComp = ownerChar->GetMesh()) animInst = Cast<UCombatantAnimInstance>(skeletalMeshComp->GetAnimInstance());
    moveComp = ownerChar ? ownerChar->GetCharacterMovement() : nullptr;
    locoComp = ownerChar ? ownerChar->FindComponentByClass<ULocomotionComponent>() : nullptr;
    iCombatant = Cast<ICombatant>(ownerChar);

    if (ownerStateMachineComp && ownerChar && moveComp) bInitialized = true;
    else UE_LOG(LogTemp, Warning, TEXT("[%s] Initialization failed. StateMachineComp and/or Character and/or CharacterMovement is null"), *GetNameSafe(this));
}

void UCharacterState::EnterState_Implementation()
{
    if (bDebug)
    {
        const FString ClassName = GetNameSafe(this);

        UE_LOG(LogTemp, Log, TEXT("%s: EnterState"), *ClassName);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("%s: EnterState"), *ClassName));
    }
    AddTag(stateTag);
}

void UCharacterState::ExitState_Implementation()
{
    if (bDebug)
    {
        const FString ClassName = GetNameSafe(this);

        UE_LOG(LogTemp, Log, TEXT("%s: ExitState"), *ClassName);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("%s: ExitState"), *ClassName));
    }
    if (UWorld* world = GetWorld()) world->GetTimerManager().ClearAllTimersForObject(this);
    RemoveTag(stateTag);
}

void UCharacterState::AddTag(FGameplayTag Tag) { if (iCombatant) iCombatant->AddTag(Tag); }

void UCharacterState::AddTags(TArray<FGameplayTag> Tags) { if (iCombatant) iCombatant->AddTags(Tags); }

void UCharacterState::RemoveTag(FGameplayTag Tag) { if (iCombatant) iCombatant->RemoveTag(Tag); }

void UCharacterState::RemoveTags(TArray<FGameplayTag> Tags) { if (iCombatant) iCombatant->RemoveTags(Tags); }

bool UCharacterState::HasTag(FGameplayTag Tag, bool bExact) const { return iCombatant && iCombatant->HasTag(Tag, bExact); }

bool UCharacterState::HasAnyTags(TArray<FGameplayTag> Tags, bool bExact) const { return iCombatant && iCombatant->HasAnyTags(Tags, bExact); }

/*--------------------------------- UMovementState ---------------------------------*/
void UMovementState::EnterState_Implementation()
{
    Super::EnterState_Implementation();
    if (locoComp) locoComp->RefreshMovementStats();
}

FGameplayTag UMovementState::ResolvePlayerInput_Implementation(EPlayerInput PlayerInput, const FVector2D& LookVector, const FVector2D& MoveVector)
{
    switch (PlayerInput)
    {
    case EPlayerInput::AttackHeavyTrigger:
        return Tags::PlayerAction::AttackHeavyHold;

    case EPlayerInput::AttackHeavyStart:
        return Tags::PlayerAction::AttackHeavyStart;

    case EPlayerInput::AttackHeavyComplete:
        return Tags::PlayerAction::AttackHeavyRelease;

    case EPlayerInput::AttackLightTrigger:
        return Tags::PlayerAction::AttackLightHold;

    case EPlayerInput::AttackLightStart:
        return Tags::PlayerAction::AttackLightStart;

    case EPlayerInput::AttackLightComplete:
        return Tags::PlayerAction::AttackLightRelease;

    case EPlayerInput::AttackNinjutsuTrigger:
        return Tags::PlayerAction::AttackNinjutsuHold;

    case EPlayerInput::AttackNinjutsuStart:
        return Tags::PlayerAction::AttackNinjutsuStart;

    case EPlayerInput::AttackNinjutsuComplete:
        return Tags::PlayerAction::AttackNinjutsuRelease;

    case EPlayerInput::BlockTrigger:
        return Tags::PlayerAction::BlockHold;

    case EPlayerInput::BlockStart:
        return Tags::PlayerAction::BlockStart;

    case EPlayerInput::BlockComplete:
        return Tags::PlayerAction::BlockRelease;

    case EPlayerInput::DodgeStart:
        return Tags::PlayerAction::Dodge;

    case EPlayerInput::JumpStart:
        return Tags::PlayerAction::JumpStart;

    case EPlayerInput::JumpComplete:
        return Tags::PlayerAction::JumpRelease;

    case EPlayerInput::LockOnOffStart:
        return Tags::PlayerAction::LockOnOffStart;

    case EPlayerInput::LookMouseTrigger:
        return Tags::PlayerAction::LookMouse;

    case EPlayerInput::LookStickTrigger:
        return Tags::PlayerAction::LookStick;

    case EPlayerInput::MoveTrigger:
        return Tags::PlayerAction::Move;

    case EPlayerInput::MoveComplete:
        return Tags::PlayerAction::MoveRelease;

    case EPlayerInput::RegenChakraTrigger:
        return Tags::PlayerAction::RegenChakraHold;
    
    case EPlayerInput::RegenChakraComplete:
        return Tags::PlayerAction::RegenChakraRelease;
    
    default:
        return Tags::PlayerAction::None;
    }
}

/*--------------------------------- UActionState ---------------------------------*/
void UActionState::OnJumpApexReached_Implementation()
{
    if (animInst)
    {
        if (UAnimMontage* montage = animInst->GetCurrentActiveMontage())
        {
            animInst->Montage_JumpToSection("Apex", montage); // In case the montage has an "Apex" section
            animInst->Montage_Resume(montage); // In case the montage needs it
        }
    }
}

void UActionState::OnAnimNotify_Implementation(const FGameplayTag& NotifyTag)
{
    if (NotifyTag.MatchesTagExact(Tags::NotifyEvent::StateMachine::ClearActionState)) ownerStateMachineComp->ClearActionState();
}

FGameplayTag UActionState::ResolvePlayerAction_Implementation(const FGameplayTag& PlayerAction)
{
    FGameplayTagContainer doNothingTags; // Tags that should usually be ignored
    doNothingTags.AddTag(Tags::PlayerAction::BlockRelease); // Override in block state
    doNothingTags.AddTag(Tags::PlayerAction::RegenChakraRelease); // Override in regen chakra state

    if (PlayerAction.MatchesAnyExact(doNothingTags)) return Tags::PlayerAction::None;
    else return PlayerAction;
}