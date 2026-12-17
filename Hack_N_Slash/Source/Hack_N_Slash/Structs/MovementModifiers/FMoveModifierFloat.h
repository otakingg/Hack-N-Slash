#pragma once

#include "CoreMinimal.h"
#include "FMoveModifierFloat.generated.h"

// Represents data for any modification to the character's float movement properties
// This is added via the "Locomotion" component's "AddModifier" functions

USTRUCT(BlueprintType)
struct FMoveModifierFloat
{
	GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ToolTip = "Unique ID for the effect source"))
    FGuid ID = FGuid::NewGuid();

	//UPROPERTY(EditAnywhere, BlueprintReadOnly)
	//FName ID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0, ToolTip = "How much does this modifier want to take effect? Bigger #s means greater priority"))
	int32 priority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float value = 1.5f;

	bool operator==(const FMoveModifierFloat& Other) const { return ID == Other.ID; }
};