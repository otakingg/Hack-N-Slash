#include "Player_Base.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/SpringArmComponent.h"

#include "../Combat/Shared/CombatResolutionComponent.h"
#include "../Combat/Shared/CombatTraceComponent.h"
#include "../Structs/FAtkHitData.h"
#include "../Shared/LocomotionComponent.h"
#include "PlayerCamComponent.h"
#include "../Combat/Player/PlayerCombatComponent.h"
#include "PlayerInputComponent.h"
#include "../../Combat/Player/PlayerTargettingComponent.h"
#include "../../Characters/Shared/StateMachineComponent.h"
#include "../../Characters/Shared/StatsComponent.h"
#include "../Utility/Tags.h"

APlayer_Base::APlayer_Base()
{
	PrimaryActorTick.bCanEverTick = false;

	combatComp = CreateDefaultSubobject<UPlayerCombatComponent>(TEXT("Combat"));
	combatResComp = CreateDefaultSubobject<UCombatResolutionComponent>(TEXT("Combat Resolution"));
	combatTraceComp = CreateDefaultSubobject<UCombatTraceComponent>(TEXT("Combat Trace"));
	inputComp = CreateDefaultSubobject<UPlayerInputComponent>(TEXT("Player Input"));
	locoComp = CreateDefaultSubobject<ULocomotionComponent>(TEXT("Locomotion"));
	playerCamComp = CreateDefaultSubobject<UPlayerCamComponent>(TEXT("Player Camera"));
	playerTargettingComp = CreateDefaultSubobject<UPlayerTargettingComponent>(TEXT("Player Targetting"));
	stateMachineComp = CreateDefaultSubobject<UStateMachineComponent>(TEXT("State Machine"));
	statsComp = CreateDefaultSubobject<UStatsComponent>(TEXT("Stats"));
}

void APlayer_Base::BeginPlay()
{
	Super::BeginPlay();

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	moveComp = GetCharacterMovement();
	if (moveComp)
	{
		moveComp->bOrientRotationToMovement = true;
		moveComp->bUseControllerDesiredRotation = false;
	}

	UCameraComponent* camComp = FindComponentByClass<UCameraComponent>();
	if (camComp) camComp->bUsePawnControlRotation = false;
	
	USpringArmComponent* springArmComp = FindComponentByClass<USpringArmComponent>();
	if (springArmComp)
	{
		springArmComp->bDoCollisionTest = true;
		springArmComp->bUsePawnControlRotation = true;
	}
}

void APlayer_Base::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* world = GetWorld()) world->GetTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

// Called to bind functionality to input
void APlayer_Base::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) { Super::SetupPlayerInputComponent(PlayerInputComponent); }

void APlayer_Base::TryAction(const FGameplayTag Action, const FVector2D Look, const FVector2D Move)
{
	// NOTE: Don't buffer hold actions, as they don't really make sense to buffer since the player will continuously hold the action

	if (!inputComp) return;

	if (Action.MatchesTag(Tags::PlayerAction::Attack) && combatComp)
	{
		FPlayerAtkData* atkData = combatComp->GetPotentialAtkData(Action, Move); // Try to get potential attack data
		if (!atkData || !atkData->montage) return; // Leave if there's none

		bool bStateBlocked = false;

		if (stateMachineComp) // If state machine exists, try to enter attack state
		{
			UActionState* attackState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Attack);
			if (!stateMachineComp->ChangeActionState(attackState, false)) bStateBlocked = true; // If can't enter state, mark it as blocked
		}

		if (bStateBlocked)
		{
			if (Action != Tags::PlayerAction::AttackHeavyHold && Action != Tags::PlayerAction::AttackLightHold && Action != Tags::PlayerAction::AttackNinjutsuHold) inputComp->SetActionBuffer(Action, Move);
		}
		else if (combatComp->Attack(atkData, Move)) // Try to attack
		{
			inputComp->ClearActionBuffer();
			inputComp->ResetInputTimingsAtk();
		}
		else if (stateMachineComp) stateMachineComp->ClearActionState(); // If attack wasn't successful, clear the action state
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::BlockStart) && combatComp)
	{
		if (stateMachineComp) // If state machine exists, try to enter block state
		{
			UActionState* blockState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Block);
			if (!stateMachineComp->ChangeActionState(blockState, false)) return;
		}

		if (combatComp->BlockStart()) inputComp->ClearActionBuffer();
		else if (stateMachineComp) stateMachineComp->ClearActionState();
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::BlockHold) && combatComp)
	{
		if (stateMachineComp) // If state machine exists, try to enter block state
		{
			UActionState* blockState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Block);
			if (!stateMachineComp->ChangeActionState(blockState, false)) return;
		}

		if (combatComp->BlockHold()) inputComp->ClearActionBuffer();
		else if (stateMachineComp) stateMachineComp->ClearActionState();
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::BlockRelease) && combatComp)
	{
		combatComp->BlockStop();
		if (stateMachineComp) stateMachineComp->ClearActionState(); 
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::Dodge) && combatComp)
	{
		bool bStateBlocked = false;

		if (stateMachineComp)
		{
			UActionState* dodgeState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Dodge);
			if (!stateMachineComp->ChangeActionState(dodgeState, false)) bStateBlocked = true;
		}

		if (bStateBlocked)                inputComp->SetActionBuffer(Action, Move);
		else if (combatComp->Dodge(Move)) inputComp->ClearActionBuffer();
		else if (stateMachineComp)        stateMachineComp->ClearActionState();
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::JumpStart) && locoComp)
	{
		bool bStateBlocked = false;

		if (stateMachineComp)
		{
			UActionState* jumpState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Jump);
			if (!stateMachineComp->ChangeActionState(jumpState, false)) bStateBlocked = true;
		}

		if (bStateBlocked)              inputComp->SetActionBuffer(Action, Move);
		else if (locoComp->JumpStart()) inputComp->ClearActionBuffer();
		else if (stateMachineComp)      stateMachineComp->ClearActionState();
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::JumpRelease) && locoComp)                locoComp->JumpStop();
	else if (Action.MatchesTagExact(Tags::PlayerAction::LockOnOffStart) && playerTargettingComp) playerTargettingComp->ToggleHardTarget();
	else if (Action.MatchesTagExact(Tags::PlayerAction::LookMouse) && playerCamComp)             playerCamComp->AddLookMouseInput(Look);
	else if (Action.MatchesTagExact(Tags::PlayerAction::LookStick) && playerCamComp)             playerCamComp->AddLookStickInput(Look);
	else if (Action.MatchesTagExact(Tags::PlayerAction::Move))
	{
		if (inputComp) inputComp->AddToMoveInputHistory(Move);
		if (locoComp) locoComp->Move(Move);
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::MoveRelease) && combatComp)              combatComp->SprintStop();
}

void APlayer_Base::TryBufferedAction(const FGameplayTag Action, const FVector2D Move)
{
	// NOTE: Don't set any new buffered actions from this function as it's being called by the buffer system already. Buffered actions can't buffer new actions

	if (!inputComp) return;
	bool bSuccess = false;

	if (Action.MatchesTag(Tags::PlayerAction::Attack) && combatComp)
	{
		FPlayerAtkData* atkData = combatComp->GetPotentialAtkData(Action, Move);
		if (!atkData || !atkData->montage) return;

		if (stateMachineComp)
		{
			UActionState* attackState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Attack);
			if (!stateMachineComp->ChangeActionState(attackState, false)) return;
		}

		if (combatComp->Attack(atkData, Move))
		{
			bSuccess = true;
			inputComp->ResetInputTimingsAtk();
		}
		else if (stateMachineComp) stateMachineComp->ClearActionState();
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::Dodge) && combatComp)
	{
		if (stateMachineComp)
		{
			UActionState* dodgeState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Dodge);
			if (!stateMachineComp->ChangeActionState(dodgeState, false)) return;
		}

		bSuccess = combatComp->Dodge(Move);
		if (!bSuccess && stateMachineComp) stateMachineComp->ClearActionState();
	}
	else if (Action.MatchesTagExact(Tags::PlayerAction::JumpStart) && locoComp)
	{
		if (stateMachineComp)
		{
			UActionState* jumpState = stateMachineComp->GetActionStateByTag(Tags::StateMachine::Action::Combat::Jump);
			if (!stateMachineComp->ChangeActionState(jumpState, false)) return;
		}

		bSuccess = locoComp->JumpStart();
		if (!bSuccess && stateMachineComp) stateMachineComp->ClearActionState();
	}

	if (bSuccess) inputComp->ClearActionBuffer();
}

void APlayer_Base::SwitchTarget(float Yaw) { if (playerTargettingComp) playerTargettingComp->HardTargetStart(Yaw); }

void APlayer_Base::HandleActorDeath(AActor* Actor)
{
	if (playerTargettingComp && playerTargettingComp->GetCurrentTarget() == Actor) playerTargettingComp->HardTargetStop();
}

/************************************ Combatant Interface Functions *************************************/
const TMap<FGameplayTag, int32>& APlayer_Base::GetTags() const { return gameplayTags; }

void APlayer_Base::AddTag(const FGameplayTag& Tag)
{
	if (!Tag.IsValid()) return;

	int32& count = gameplayTags.FindOrAdd(Tag);
	++count;

	OnTagsUpdated.Broadcast();
}

void APlayer_Base::AddTags(const TArray<FGameplayTag>& Tagss)
{
	for (const FGameplayTag& tag : Tagss) AddTag(tag);
}

void APlayer_Base::RemoveTag(const FGameplayTag& Tag)
{
	if (!Tag.IsValid()) return;

	int32* count = gameplayTags.Find(Tag);
	if (!count) return;

	--(*count);
	if (*count <= 0) gameplayTags.Remove(Tag);

	OnTagsUpdated.Broadcast();
}

void APlayer_Base::RemoveTags(const TArray<FGameplayTag>& Tagss)
{
	for (const FGameplayTag& tag : Tagss) RemoveTag(tag);
}

bool APlayer_Base::HasTag(const FGameplayTag& Tag, bool bExact) const
{
	if (!Tag.IsValid()) return false;

	for (const TPair<FGameplayTag, int32>& pair : gameplayTags)
	{
		// Ignore tags with no active count
		if (pair.Value <= 0) continue;

		if (bExact && pair.Key.MatchesTagExact(Tag)) return true;
		else if (!bExact && pair.Key.MatchesTag(Tag)) return true;
	}

	return false;
}

bool APlayer_Base::HasAnyTags(const TArray<FGameplayTag>& TagArray, bool bExact) const
{
	if (TagArray.Num() == 0) return false;

	for (const FGameplayTag& tag : TagArray)
	{
		if (HasTag(tag, bExact)) return true;
	}

	return false;
}

bool APlayer_Base::HasAllTags(const TArray<FGameplayTag>& TagArray, bool bExact) const
{
	if (TagArray.Num() == 0) return false;

	for (const FGameplayTag& tag : TagArray)
	{
		if (!HasTag(tag, bExact)) return false;
	}

	return true;
}

AActor* APlayer_Base::GetCurrentTarget() const { return playerTargettingComp ? playerTargettingComp->GetCurrentTarget() : nullptr; }
bool APlayer_Base::GetLockedOn() const { return playerTargettingComp ? playerTargettingComp->GetLockedOn() : false; }

/************************************ Damageable Interface Functions ********************************/
bool APlayer_Base::IsAlive() const { return statsComp ? statsComp->IsAlive() : false; }

void APlayer_Base::NotifyHitResult(const FAtkHitData& HitData) { if (combatComp) combatComp->NotifyHitResult(HitData); }

void APlayer_Base::ReceiveHit(FAtkHitData& HitData)
{
	if (!IsAlive()) return;

	ICombatant* iCombatantAtker = Cast<ICombatant>(HitData.attacker);
	if (iCombatantAtker && iCombatantAtker->GetTeamID() == teamID) return;

	if (bDebug)
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Blue, FString::Printf(TEXT("[%s] Received Hit from %s"), *GetName(), *GetNameSafe(HitData.attacker)));
		UE_LOG(LogTemp, Warning, TEXT("ReceiveHit CALLED on %s by %s"), *GetName(), *GetNameSafe(HitData.attacker));
	}
	
	const bool bHasCombatRes = combatResComp != nullptr;
	const bool bHasCombatComp = combatComp != nullptr;
	const bool bHasStateMachine = stateMachineComp != nullptr;
	const bool bHasStats = statsComp != nullptr;
	HitData.resolvedReaction = EHitReaction::None;

	// --- Custom Hit Logic ---
	if (bHasCombatComp) combatComp->ReceieveHit(HitData);

	// --- Apply Damage ---
	if (bHasStats) HitData.dmgDealt = statsComp->ApplyDamage(HitData.dmg, HitData.penetration);
	if (!IsAlive()) HitData.bKilled = true;
	
	// --- Standard Hit Reaction Logic ---
	if (bHasCombatRes) combatResComp->RecieveHit(HitData);

	if (bDebug)
	{
		const FString reactionName = StaticEnum<EHitReaction>()->GetNameStringByValue(static_cast<int64>(HitData.resolvedReaction));
		
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Blue, FString::Printf(TEXT("[%s] HitData.resolvedReaction = %s"), *GetName(), *reactionName));
		UE_LOG(LogTemp, Display, TEXT("[%s] HitData.resolvedReaction = %s"), *GetName(), *reactionName);
	}

	// --- State Machine ---
	if (bHasStateMachine) stateMachineComp->HandleReceiveHit(HitData);

	OnHit.Broadcast(HitData);
}