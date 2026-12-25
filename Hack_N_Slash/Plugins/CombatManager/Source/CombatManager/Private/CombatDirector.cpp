#include "CombatDirector.h"
#include "../Public/CombatDifficultyData.h"

/*void UCombatDirector::Deinitialize()
{
    if (UWorld* world = GetWorld()) world->GetTimerManager().ClearTimer(TH_AtkRequest);
    Super::Deinitialize();
}*/

void UCombatDirector::LoadSettings(UCombatDifficultyData* Settings)
{
    if (!Settings) return;

    tokensAtkMax = Settings->tokensAtkMax;
    tokensAtk = tokensAtkMax;
    /*atkRequestCooldownMax = Settings->atkRequestCooldownMax;
    atkRequestCooldownMin = Settings->atkRequestCooldownMin;*/

}

bool UCombatDirector::CanAttack(int32 Tokens) const { return Tokens <= tokensAtk; }
void UCombatDirector::ReleaseAttack(int32 Tokens) { tokensAtk += Tokens; }
void UCombatDirector::ReserveAttack(int32 Tokens) { tokensAtk -= Tokens; }

/*bool UCombatDirector::RequestAttack(AActor* Attacker, int32 Tokens)
{
    if (!Attacker || Tokens > tokensAtk || bOnCooldownAtkRequest) return false;

    tokensAtk -= Tokens;
    if (UWorld* world = GetWorld())
    {
        int32 cooldown = FMath::RandRange(atkRequestCooldownMin, atkRequestCooldownMax);
        if (cooldown > 0)
        {
            bOnCooldownAtkRequest = true;
            world->GetTimerManager().SetTimer(TH_AtkRequest, this, &UCombatDirector::EndCooldownAtkRequest, cooldown, false);
        }
    }
    return true;
}*/