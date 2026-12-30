#include "CombatDirector.h"
#include "../Public/CombatDifficultyData.h"

void UCombatDirector::Deinitialize()
{
    if (UWorld* world = GetWorld()) world->GetTimerManager().ClearTimer(TH_AtkRequest);
    engagedEnemies.Empty();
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

bool UCombatDirector::CanAttack(int32 Threat, int32 Tokens, EAtkType AtkType) const
{
    const int32 atkTypeTokens = tokensAtkTypesCount.FindRef(AtkType);
    return !bOnCooldownAtk && Threat > 0 && Threat <= threatCapacityCount && Tokens > 0 && Tokens <= tokensAtkCount && (atkTypeTokens < 0 || Tokens <= atkTypeTokens);
}

void UCombatDirector::ReleaseAttack(int32 Threat, int32 Tokens, EAtkType AtkType)
{
    threatCapacityCount = FMath::Clamp(threatCapacityCount + Threat, 0, threatCapacity);
    tokensAtkCount      = FMath::Clamp(tokensAtkCount + Tokens, 0, tokensAtk);

    const int32 atkTypeTokensCount = tokensAtkTypesCount.FindRef(AtkType);
    const int32 atkTypeTokens = tokensAtkTypes.FindRef(AtkType);
    if (atkTypeTokens >= 0 && atkTypeTokensCount >= 0) tokensAtkTypesCount.FindOrAdd(AtkType) = FMath::Clamp(atkTypeTokensCount + Tokens, 0, atkTypeTokens);
}

void UCombatDirector::ReserveAttack(int32 Threat, int32 Tokens, EAtkType AtkType)
{
    threatCapacityCount -= Threat;
    tokensAtkCount      -= Tokens;

    const int32 atkTypeTokensCount = tokensAtkTypesCount.FindRef(AtkType);
    if (atkTypeTokensCount >= 0) tokensAtkTypesCount.FindOrAdd(AtkType) = atkTypeTokensCount - Tokens;

    if (engagedEnemies.Num() > cooldownAtkThreshold) // Only try and go on cooldown if there enough enemies engaged in combat
    {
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
}