#include "PlayerTargettingComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"

#include "../../Interfaces/Damageable.h"
#include "../../Interfaces/Enemy.h"
#include "../../Characters/Shared/LocomotionComponent.h"

UPlayerTargettingComponent::UPlayerTargettingComponent() { PrimaryComponentTick.bCanEverTick = true; }

void UPlayerTargettingComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickEnabled(false);
	EnsureReferences();
}

// Only tick when locked-on
// Tick when locked-on so when exiting targetting range the player will automatically lock off
void UPlayerTargettingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (!EnsureReferences()) return;

	if (!currentTarget) // Can happen. EX: An enemy is destroyed while locked onto them
	{
		HardTargetStop(); // Lock off
		ToggleHardTarget(); // Attempt to find a different lock on target
		if (!currentTarget) return; // Leave if no target was found
	}

	// Can't lock on to target if they're out of range
	double distance = FVector::Distance(ownerChar->GetActorLocation(), currentTarget->GetActorLocation());
	if (distance > hardTargetRadius) HardTargetStop();
}

bool UPlayerTargettingComponent::EnsureReferences()
{
    if (!ownerChar) ownerChar = Cast<ACharacter>(GetOwner());
    if (!ownerChar)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerTargettingComponent] Owner isn't an 'ACharacter': %s"), *GetNameSafe(GetOwner()));
        return false;
    }

    if (!moveComp) moveComp = ownerChar->FindComponentByClass<UCharacterMovementComponent>();
    if (!moveComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerTargettingComponent] No CharacterMovementComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!camComp) camComp = ownerChar->FindComponentByClass<UCameraComponent>();
	if (!camComp)
    {
        UE_LOG(LogTemp, Warning, TEXT("[UPlayerTargettingComponent] No CameraComponent on: %s"), *GetNameSafe(ownerChar));
        return false;
    }

	if (!locoComp) locoComp = ownerChar->FindComponentByClass<ULocomotionComponent>();

    return true;
}

void UPlayerTargettingComponent::SoftTarget(ETargetingStyle TargetingStyle, const FVector2D& Move, float TargettingRadius, float TargetHeightCeiling)
{
	if (!EnsureReferences() || !locoComp || bLockedOn) return;

	UWorld* world = GetWorld();
	if (!world) return;

	locoComp->ClearWarpData(); // Clear pevious data

	FVector ownerLoc = ownerChar->GetActorLocation();
	TArray<AActor*> Targets = GetEnemiesInRadius(TargettingRadius);
	float bestDProduct = -1.0f; // Used for alignment targeting
	float bestDistance = FLT_MAX; // Used for distance targeting
	AActor* bestTarget = nullptr;
	for (AActor* target : Targets)
	{
		if (!target) continue;
		FVector targetLoc = target->GetActorLocation();

		// Make sure the target is within soft lock height
		if (TargetHeightCeiling > 0.0f && FMath::Abs((targetLoc - ownerLoc).Z) > TargetHeightCeiling) continue;

		// Make sure nothing is blocking the player's line of sight to the target
		FHitResult outHit;
		TArray<AActor*> ignore = {ownerChar};
		if (bDebug) UKismetSystemLibrary::SphereTraceSingle(world, ownerLoc, targetLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::ForDuration, outHit, true, FLinearColor::Red, FLinearColor::Green, 1.0f);
		else UKismetSystemLibrary::SphereTraceSingle(world, ownerLoc, targetLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::None, outHit, true, FLinearColor::Red, FLinearColor::Green);
		if (!outHit.bBlockingHit || outHit.GetActor() != target) continue;

		switch (TargetingStyle)
		{
			case ETargetingStyle::AlignCam:
			{
				double dProduct = GetCameraToTargetAlignment(ownerLoc, targetLoc);
				//if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("DotProd Target: %f"), dProduct));
				
				if (dProduct >= targetAlignmentTolerance && dProduct > bestDProduct)
				{
					bestDProduct = dProduct;
					bestTarget = target;
				}
				break;
			}
			case ETargetingStyle::AlignMove:
			{
				double dProduct = GetDirToTargetAlignment2D(target, Move);
				//if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("DotProd Target: %f"), dProduct));
				
				if (dProduct >= targetAlignmentTolerance && dProduct > bestDProduct)
				{
					bestDProduct = dProduct;
					bestTarget = target;
				}
				break;
			}
			case ETargetingStyle::AlignMoveOrCam:
			{
				double dProduct = 0.0f;
				if (Move.IsNearlyZero()) dProduct = GetCameraToTargetAlignment(ownerLoc, targetLoc);
				else                     dProduct = GetDirToTargetAlignment2D(target, Move);
				//if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("DotProd Target: %f"), dProduct));
				
				if (dProduct >= targetAlignmentTolerance && dProduct > bestDProduct)
				{
					bestDProduct = dProduct;
					bestTarget = target;
				}
				break;
			}
			case ETargetingStyle::AlignMoveOrDist:
			{
				if (Move.IsNearlyZero())
				{
					float distance = FVector::Distance(ownerLoc, targetLoc);
					//if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("Target Distance: %f"), distance));

					if (distance < bestDistance)
					{
						bestDistance = distance;
						bestTarget = target;
					}
				}
				else
				{
					double dProduct = GetDirToTargetAlignment2D(target, Move);
					//if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("DotProd Target: %f"), dProduct));

					if (dProduct >= targetAlignmentTolerance && dProduct > bestDProduct)
					{
						bestDProduct = dProduct;
						bestTarget = target;
					}
				}
				break;
			}
			case ETargetingStyle::Dist:
			{
				float distance = FVector::Distance(ownerLoc, targetLoc);
				//if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("Target Distance: %f"), distance));

				if (distance < bestDistance)
				{
					bestDistance = distance;
					bestTarget = target;
				}
				break;
			}
		}
	}

	if (bDebug && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3, FColor::Blue, FString::Printf(TEXT("Best DProd: %f"), bestDProduct));
		GEngine->AddOnScreenDebugMessage(-1, 3, FColor::Blue, FString::Printf(TEXT("Best Distance: %f"), bestDistance));
	}

	if (bestTarget)
	{
		if (bestTarget != currentTarget)
		{
			ClearCurrentTarget();
			currentTarget = bestTarget;
			IEnemy::Execute_OnSoftTargetStart(currentTarget);
		}
	}
	else ClearCurrentTarget();
}

void UPlayerTargettingComponent::ToggleHardTarget()
{
	if (bLockedOn) HardTargetStop();
	else if (HardTargetStart(0.0f)) // Passing in "0" locks onto the the target in best alignment with the player camera
	{
		bLockedOn = true;
		SetComponentTickEnabled(true);
	}
}

bool UPlayerTargettingComponent::HardTargetStart(float Yaw)
{
	if (Yaw != 0 && !bLockedOn) return false; // If trying to switch lock on target and not locked-on to begin with, don't try it

	TArray<AActor*> enemies = GetEnemiesInRadius(hardTargetRadius);
	AActor* enemy = nullptr;
	if (Yaw < 0.0f) enemy = FindBestTargetToLeft(enemies);       // Find target to left of current target
	else if (Yaw > 0.0f) enemy = FindBestTargetToRight(enemies); // Find target to right of current target
	else enemy = FindBestTarget(enemies);                        // Find 1st target

	if (!enemy) return false;

	if (currentTarget)
	{
		IEnemy::Execute_OnHardTargetStop(currentTarget);
		IEnemy::Execute_OnSoftTargetStop(currentTarget);
	}
	currentTarget = enemy;
	IEnemy::Execute_OnHardTargetStart(currentTarget);
	return true;
}

void UPlayerTargettingComponent::HardTargetStop()
{
	SetComponentTickEnabled(false);
	bLockedOn = false;
	if (currentTarget)
	{
		IEnemy::Execute_OnHardTargetStop(currentTarget);
		IEnemy::Execute_OnSoftTargetStop(currentTarget);
	}
	currentTarget = nullptr;
}

void UPlayerTargettingComponent::ClearCurrentTarget()
{
	if (bLockedOn || !currentTarget) return;
	
	if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("[PlayerTargettingComp] Clearing Current Target"));
	IEnemy::Execute_OnSoftTargetStop(currentTarget);
	currentTarget = nullptr;
}

TArray<AActor*> UPlayerTargettingComponent::GetEnemiesInRadius(float Radius)
{
	TArray<AActor*> enemies;
    if (!EnsureReferences()) return enemies;

	TArray<FHitResult> outHits;
	FVector startLoc = ownerChar->GetActorLocation();
	TArray<AActor*> ignore = {ownerChar};

	// Trace through the "Enemy" channel (ECC_GameTraceChannel2)
	if (bDebug) UKismetSystemLibrary::SphereTraceMulti(GetWorld(), startLoc, startLoc, Radius, UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel2), false, ignore, EDrawDebugTrace::ForDuration, outHits, true, FLinearColor::Red, FLinearColor::Green, 1.0f);
	else UKismetSystemLibrary::SphereTraceMulti(GetWorld(), startLoc, startLoc, Radius, UEngineTypes::ConvertToTraceType(ECC_GameTraceChannel2), false, ignore, EDrawDebugTrace::None, outHits, true, FLinearColor::Red, FLinearColor::Green);

	for (const FHitResult& hit : outHits)
	{
		AActor* enemy = hit.GetActor();

		if (IDamageable* iDmgbl = Cast<IDamageable>(enemy)) if (!iDmgbl->IsAlive()) continue; // Ignore dead enemies
		if (enemy) enemies.AddUnique(enemy);
	}
	return enemies;
}

double UPlayerTargettingComponent::GetCameraToTargetAlignment(FVector StartLoc, FVector EndLoc) const
{
	// -1.0 = Directly behind
	// -0.5 = Mostly behind
	// 0.0 = Target is to the side
	// 0.5 = Somewhat facing target
	// 1.0 = Looking directly at target
	FVector dirToTarget = (EndLoc - StartLoc).GetSafeNormal(); // Direction from the player to the enemy
	FVector camFwdVec = camComp->GetForwardVector(); // Forward direction the player camera is facing
	return FVector::DotProduct(camFwdVec, dirToTarget); // How close the player and their camera are to facing the same direction
}

double UPlayerTargettingComponent::GetDirToTargetAlignment2D(AActor* Target, FVector2D Dir) const
{
	// Formula for rotation in the Z-direciton of "Dir": (CR^z * Dir)
	// Get the dot product of that and the line between the target and the player to see how close they are to pointing in the same direciton
	// (CR^z * Dir) DOT (Enemy Loc - Player Loc)
	// Use the normals of the 2 lines as we only care about their directions
	FRotator playerCR = ownerChar->GetControlRotation(); // Player control rotation
	FRotator playerCRY = FRotator(0.0f, playerCR.Yaw, 0.0f); // Player yaw (z) control rotation
	FVector playerCRYFwdVec = UKismetMathLibrary::GetForwardVector(playerCRY); // Player control rotation yaw (z) forward vec
	FVector playerCRYRVec = UKismetMathLibrary::GetRightVector(playerCRY); // Player control rotation yaw (z) right vec
	FVector worldDirection = playerCRYFwdVec * Dir.Y + playerCRYRVec * Dir.X;
	FVector worldDirectionNorm = UKismetMathLibrary::Normal(worldDirection);

	FVector playerLoc = ownerChar->GetActorLocation();
	FVector targetLoc = Target->GetActorLocation();
	FVector dirToTarget = targetLoc - playerLoc;
	FVector dirToTargetNorm = UKismetMathLibrary::Normal(dirToTarget);

	return FVector::DotProduct(worldDirectionNorm, dirToTargetNorm);
}

AActor* UPlayerTargettingComponent::FindBestTarget(const TArray<AActor*>& Targets)
{
	if (!EnsureReferences() || Targets.IsEmpty()) return nullptr;

	AActor* bestTarget = nullptr;
	double bestDotProd = -1.0f;

	for (AActor* target : Targets)
	{
		if (!target) continue;
		FHitResult outHit;
		FVector startLoc = camComp->GetComponentLocation();
		FVector endLoc = target->GetActorLocation();
		TArray<AActor*> ignore = {ownerChar};

		// Check for something blocking the player's line of sight to the enemy
		if (bDebug) UKismetSystemLibrary::SphereTraceSingle(GetWorld(), startLoc, endLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::ForDuration, outHit, true, FLinearColor::Red, FLinearColor::Green, 1.0f);
		else UKismetSystemLibrary::SphereTraceSingle(GetWorld(), startLoc, endLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::None, outHit, true, FLinearColor::Red, FLinearColor::Green);
		if (!outHit.bBlockingHit || outHit.GetActor() != target) continue;

		// Make sure the camera aligns closely with the enemy
		double camAlignmentToTarget = GetCameraToTargetAlignment(startLoc, endLoc);
		if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("Cam Alignment to Target: %f"), camAlignmentToTarget));

		if (camAlignmentToTarget < targetAlignmentTolerance || camAlignmentToTarget < bestDotProd) continue;
		bestTarget = target;
		bestDotProd = camAlignmentToTarget;
	}
    return bestTarget;
}

AActor* UPlayerTargettingComponent::FindBestTargetToLeft(const TArray<AActor*>& Targets)
{
    if (!EnsureReferences() || Targets.IsEmpty()) return nullptr;

    AActor* bestTarget = nullptr;
    double bestAlignment = -1.0;

    const FVector startLoc = camComp->GetComponentLocation();
    const FVector camRight = camComp->GetRightVector();

    for (AActor* target : Targets)
    {
        if (!target || target == currentTarget) continue;

        const FVector endLoc = target->GetActorLocation();
        TArray<AActor*> ignore = {ownerChar};
        FHitResult outHit;

        if (bDebug) UKismetSystemLibrary::SphereTraceSingle(GetWorld(), startLoc, endLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::ForDuration,outHit, true, FLinearColor::Red, FLinearColor::Green, 1.0f);
        else UKismetSystemLibrary::SphereTraceSingle(GetWorld(), startLoc, endLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::None, outHit, true, FLinearColor::Red, FLinearColor::Green);
        if (!outHit.bBlockingHit || outHit.GetActor() != target) continue;

        const FVector dirToTarget = (endLoc - startLoc).GetSafeNormal(); // Direction from camera to target
        const double sideDot = FVector::DotProduct(camRight, dirToTarget); // Negative = left, positive = right
        if (sideDot >= 0.0) continue; // Keep only targets on the LEFT

        const double camAlignmentToTarget = FVector::DotProduct(camComp->GetForwardVector(), dirToTarget);
        if (camAlignmentToTarget < targetAlignmentTolerance || camAlignmentToTarget < bestAlignment) continue;

        bestTarget = target;
        bestAlignment = camAlignmentToTarget;
    }
	if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("Cam Alignment to Target: %f"), bestAlignment));

    return bestTarget;
}

AActor* UPlayerTargettingComponent::FindBestTargetToRight(const TArray<AActor*>& Targets)
{
    if (!EnsureReferences() || Targets.IsEmpty()) return nullptr;

    AActor* bestTarget = nullptr;
    double bestAlignment = -1.0;

    const FVector startLoc = camComp->GetComponentLocation();
    const FVector camRight = camComp->GetRightVector();

    for (AActor* target : Targets)
    {
        if (!target || target == currentTarget) continue;

        const FVector endLoc = target->GetActorLocation();
        TArray<AActor*> ignore = {ownerChar};
        FHitResult outHit;

        if (bDebug) UKismetSystemLibrary::SphereTraceSingle(GetWorld(), startLoc, endLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::ForDuration,outHit, true, FLinearColor::Red, FLinearColor::Green, 1.0f);
        else UKismetSystemLibrary::SphereTraceSingle(GetWorld(), startLoc, endLoc, 20.0f, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, ignore, EDrawDebugTrace::None, outHit, true, FLinearColor::Red, FLinearColor::Green);
        if (!outHit.bBlockingHit || outHit.GetActor() != target) continue;

        const FVector dirToTarget = (endLoc - startLoc).GetSafeNormal(); // Direction from camera to target
        const double sideDot = FVector::DotProduct(camRight, dirToTarget); // Negative = left, positive = right
        if (sideDot <= 0.0) continue; // Keep only targets on the RIGHT

        const double camAlignmentToTarget = FVector::DotProduct(camComp->GetForwardVector(), dirToTarget);
        if (camAlignmentToTarget < targetAlignmentTolerance || camAlignmentToTarget < bestAlignment) continue;

        bestTarget = target;
        bestAlignment = camAlignmentToTarget;
    }
	if (bDebug && GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, FString::Printf(TEXT("Cam Alignment to Target: %f"), bestAlignment));

    return bestTarget;
}