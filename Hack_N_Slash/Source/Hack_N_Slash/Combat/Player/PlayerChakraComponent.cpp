#include "PlayerChakraComponent.h"

UPlayerChakraComponent::UPlayerChakraComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UPlayerChakraComponent::BeginPlay()
{
	chakraNature = EChakraNature::None;
	chakraNaturePrevious = EChakraNature::None;
	OnChakraNatureChange.Broadcast(chakraNature);
}

void UPlayerChakraComponent::SetChakraMax(int32 Num)
{
	float prevChakPerc = GetChakraPercentage();
	chakraMax = Num < 0 ? 0 : Num;
	float newChakPrec = GetChakraPercentage();
	OnChakraUpdate.Broadcast(newChakPrec, prevChakPerc);
}

float UPlayerChakraComponent::GetChakraPercentage() const
{
	if (chakraMeter <= 0 || chakraMax <= 0) return 0.0f;
	else return static_cast<float>(chakraMeter) / chakraMax;
}

void UPlayerChakraComponent::UpdateChakraMeterPercent(float Percent)
{
	Percent = FMath::Clamp(Percent, 0, 1);
	if (Percent == 0.0f) return;
	
	float prevChakPerc = GetChakraPercentage(); // Calc previous chakra percentage

	chakraMeter += (chakraMax * Percent);
	chakraMeter = FMath::Clamp(chakraMeter, 0, chakraMax);

	float newChakPrec = GetChakraPercentage(); // Calc new chakra percentage

	OnChakraUpdate.Broadcast(newChakPrec, prevChakPerc); // Broadcast that the chakra has changed
}

void UPlayerChakraComponent::UpdateChakraMeterWhole(int32 Num)
{
	if (Num == 0) return;

	float prevChakPerc = GetChakraPercentage(); // Calc previous chakra percentage

	chakraMeter += Num;
	chakraMeter = FMath::Clamp(chakraMeter, 0, chakraMax);

	float newChakPrec = GetChakraPercentage(); // Calc new chakra percentage

	OnChakraUpdate.Broadcast(newChakPrec, prevChakPerc); // Broadcast that the chakra has changed
}

void UPlayerChakraComponent::SetChakraNature(EChakraNature Nature)
{
	if (Nature == chakraNature) ToggleChakraMode(); // If already using the nature, enter its chakra mode
	else // Else change the player's chakra nature
	{
		chakraNaturePrevious = chakraNature;
		chakraNature = Nature;
		OnChakraNatureChange.Broadcast(chakraNature);
	}
}

void UPlayerChakraComponent::ToggleChakraMode()
{
	bChakraMode = !bChakraMode;
	OnChakraModeUpdate.Broadcast();
}