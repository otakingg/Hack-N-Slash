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
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director", meta = (ClampMin = 0, ToolTip = "Max amount of time to wait before allowing attacks"))
    int32 atkRequestCooldownMax = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director", meta = (ClampMin = 0, ToolTip = "Min amount of time to wait before allowing attacks"))
    int32 atkRequestCooldownMin = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director", meta = (ClampMin = 0, ToolTip = "Limits amount of enemies that can melee attack. Assign each enemy a token number"))
    int32 tokensAtkMelee = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director", meta = (ClampMin = 0, ToolTip = "Limits amount of enemies that can range attack. Assign each enemy a token number"))
    int32 tokensAtkRange = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Director", meta = (ClampMin = 0, ToolTip = "Limits the type of attacks enemies can use. Assign each enemy attack a threat number"))
    int32 threatCapacity = 0;
};