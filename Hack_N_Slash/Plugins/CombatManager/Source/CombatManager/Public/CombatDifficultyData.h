#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CombatDifficultyData.generated.h"

/**
 * 
 */
UCLASS()
class COMBATMANAGER_API UCombatDifficultyData : public UDataAsset
{
	GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director")
    int32 tokensAtkMax = 0;

    /*UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director")
    int32 atkRequestCooldownMax = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director")
    int32 atkRequestCooldownMin = 0;*/
};
