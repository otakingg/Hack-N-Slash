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
    threatCapacity = Settings->threatCapacity;
    threatCapacityCount = threatCapacity;
    tokensAtk = Settings->tokensAtk;
    tokensAtkCount = tokensAtk;
    tokensAtkTypes = Settings->tokensAtkTypes;
    tokensAtkTypesCount = tokensAtkTypes;
}

bool UCombatDirector::CanAttack(int32 Threat, int32 Tokens, EAtkType AtkType) const { return !bOnCooldownAtk && Threat > 0 && Threat <= threatCapacityCount && Tokens > 0 && Tokens <= tokensAtkCount && Tokens <= tokensAtkTypesCount.FindRef(AtkType); }

void UCombatDirector::ReleaseAttack(int32 Threat, int32 Tokens, EAtkType AtkType)
{
    threatCapacityCount = FMath::Clamp(threatCapacityCount + Threat, 0, threatCapacity);
    tokensAtkCount      = FMath::Clamp(tokensAtkCount + Tokens, 0, tokensAtk);

    const int32 currentTypeTokens = tokensAtkTypesCount.FindRef(AtkType);
    const int32 maxTypeTokens = tokensAtkTypes.FindRef(AtkType);
    tokensAtkTypesCount.FindOrAdd(AtkType) = FMath::Clamp(currentTypeTokens + Tokens, 0, maxTypeTokens);
}

void UCombatDirector::ReserveAttack(int32 Threat, int32 Tokens, EAtkType AtkType)
{
    threatCapacityCount -= Threat;
    tokensAtkCount      -= Tokens;

    const int32 currentTypeTokens = tokensAtkTypesCount.FindRef(AtkType);
    tokensAtkTypesCount.FindOrAdd(AtkType) = FMath::Max(currentTypeTokens - Tokens, 0);

    if (UWorld* world = GetWorld())
    {
        const int32 cooldown = FMath::RandRange(atkRequestCooldownMin, atkRequestCooldownMax);
        if (cooldown > 0)
        {
            bOnCooldownAtk = true;
            world->GetTimerManager().SetTimer(TH_AtkRequest, this, &UCombatDirector::EndCooldownAtkRequest, cooldown, false);
        }
    }
}