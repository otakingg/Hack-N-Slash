#include "CombatDirector.h"
#include "../Public/CombatDifficultyData.h"

void UCombatDirector::Deinitialize()
{
    if (UWorld* world = GetWorld()) world->GetTimerManager().ClearTimer(TH_AtkRequest);
    Super::Deinitialize();
}

void UCombatDirector::LoadSettings(UCombatDifficultyData* Settings)
{
    if (!Settings) return;

    atkRequestCooldownMax = Settings->atkRequestCooldownMax;
    atkRequestCooldownMin = Settings->atkRequestCooldownMin;
    tokensAtkMelee = Settings->tokensAtkMelee;
    tokensAtkMeleeCount = tokensAtkMelee;
    tokensAtkRange = Settings->tokensAtkRange;
    tokensAtkRangeCount = tokensAtkRange;
    threatCapacity = Settings->threatCapacity;
    threatCapacityCount = threatCapacity;
}

bool UCombatDirector::CanAttackMelee(int32 Threat, int32 Tokens) const { return !bOnCooldownAtk && Threat > 0 && Threat <= threatCapacityCount && Tokens > 0 && Tokens <= tokensAtkMeleeCount; }
bool UCombatDirector::CanAttackRange(int32 Threat, int32 Tokens) const { return !bOnCooldownAtk && Threat > 0 && Threat <= threatCapacityCount && Tokens > 0 && Tokens <= tokensAtkRangeCount; }

void UCombatDirector::ReleaseAttackMelee(int32 Threat, int32 Tokens)
{
    threatCapacityCount = FMath::Clamp(threatCapacityCount + Threat, 0, threatCapacity);
    tokensAtkMeleeCount = FMath::Clamp(tokensAtkMeleeCount + Tokens, 0, tokensAtkMelee);
}

void UCombatDirector::ReleaseAttackRange(int32 Threat, int32 Tokens)
{
    threatCapacityCount = FMath::Clamp(threatCapacityCount + Threat, 0, threatCapacity);
    tokensAtkRangeCount = FMath::Clamp(tokensAtkRangeCount + Tokens, 0, tokensAtkRange);
}

void UCombatDirector::ReserveAttackMelee(int32 Threat, int32 Tokens)
{
    threatCapacityCount -= Threat;
    tokensAtkMeleeCount -= Tokens;
    if (UWorld* world = GetWorld())
    {
        int32 cooldown = FMath::RandRange(atkRequestCooldownMin, atkRequestCooldownMax);
        if (cooldown > 0)
        {
            bOnCooldownAtk = true;
            world->GetTimerManager().SetTimer(TH_AtkRequest, this, &UCombatDirector::EndCooldownAtkRequest, cooldown, false);
        }
    }
}
void UCombatDirector::ReserveAttackRange(int32 Threat, int32 Tokens)
{
    threatCapacityCount -= Threat;
    tokensAtkRangeCount -= Tokens;
    if (UWorld* world = GetWorld())
    {
        int32 cooldown = FMath::RandRange(atkRequestCooldownMin, atkRequestCooldownMax);
        if (cooldown > 0)
        {
            bOnCooldownAtk = true;
            world->GetTimerManager().SetTimer(TH_AtkRequest, this, &UCombatDirector::EndCooldownAtkRequest, cooldown, false);
        }
    }
}