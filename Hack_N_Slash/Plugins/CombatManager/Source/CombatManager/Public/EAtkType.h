#pragma once

#include "CoreMinimal.h"

// Defines all the different stats that an actor can have
// Defense: Reduces the amount of damage taken
// Penetration: Reduces the amount of defense used in damage calculation. Penetration is between 0 and 1, where 0 means no penetration and 1 means full penetration
// Strength: Represents the base damage of the actor

UENUM(BlueprintType)
enum class EAtkType : uint8
{
	None UMETA(DisplayName = "None"),
	AOE UMETA(DisplayName = "AOE"),
	Melee UMETA(DisplayName = "Melee"),
	Range UMETA(DisplayName = "Range")
};