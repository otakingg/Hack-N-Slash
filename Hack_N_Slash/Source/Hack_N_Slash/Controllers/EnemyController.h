#pragma once

#include "CoreMinimal.h"
#include "DetourCrowdAIController.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
//#include "Navigation/PathFollowingComponent.h"
#include "Navigation/CrowdFollowingComponent.h" // Inherits from PathFollowingComponent
#include "EnemyController.generated.h"

// Event dispatchers for AI Senses
DECLARE_MULTICAST_DELEGATE_OneParam(FOnSensedDamage, AActor*);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnSensedSight, AActor*);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSensedSound, AActor*, const FVector&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnLostSight, AActor*);

DECLARE_MULTICAST_DELEGATE_OneParam(FOnEQSQueryFinished, const FEnvQueryResult&); // EQS query finished
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMoveCompleted, FAIRequestID, EPathFollowingResult::Type); // Move completed

class UAIPerceptionComponent;
class UEnemyBrainComponent;

/**
 *
 */
UCLASS()
class HACK_N_SLASH_API AEnemyController : public ADetourCrowdAIController
{
	GENERATED_BODY()


protected:
	UPROPERTY(EditAnywhere, Category = "Enemy")
	bool bDebug = false;

	UPROPERTY(Transient) UEnemyBrainComponent* enemyBrain;
	UPROPERTY(Transient) UAIPerceptionComponent* aiPercComp;
	UPROPERTY(Transient) UCrowdFollowingComponent* crowdComp;

	//virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UFUNCTION() void SenseUpdated(AActor* SensedActor, FAIStimulus Stimulus); // Will be bound to the AI Perception component's OnTargetPerceptionUpdated delegate
	void OnEQSQueryFinished(TSharedPtr<FEnvQueryResult> Result);

public:
    FOnSensedDamage OnSensedDamage;
    FOnSensedSight OnSensedSight;
    FOnSensedSound OnSensedSound;
    FOnLostSight OnLostSight;
    FOnMoveCompleted OnMoveCompletedDel;
    FOnEQSQueryFinished OnEQSQueryFinishedDel;

	AEnemyController();

	float GetMaxAgeSight() const; // Get max age of sight sense

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsActorSeen(AActor* Actor);
	
    UFUNCTION(BlueprintCallable, Category = "Enemy", meta = (ToolTip = "Uses the 'MoveToActor' function from the AIController class"))
    void MoveToActorAI(AActor* Actor, const float AcceptanceRadius = 50.0f, const bool bStopOnOverlap = true, const bool bUsePathfinding = true, const bool bCanStrafe = false, const bool bAllowPartialPath = true);

    UFUNCTION(BlueprintCallable, Category = "Enemy", meta = (ToolTip = "Uses the 'MoveToLocation' function from the AIController class"))
    void MoveToLocationAI(const FVector Loc, const float AcceptanceRadius = 50.0f, const bool bStopOnOverlap = false, const bool bUsePathfinding = true, const bool bProjectDestinationToNavigation = true, const bool bCanStrafe = true, const bool bAllowPartialPath = true);

	// Override "On Move Completed"
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

	// Run an EQS query template (Pawn is used as querier). Broadcasts OnEQSQueryFinished when done
	UFUNCTION(BlueprintCallable, Category = "Enemy")
    void RunEQSQueryHNS(UEnvQuery* QueryTemplate, TMap<FName, float> QueryParams, EEnvQueryRunMode::Type RunMode = EEnvQueryRunMode::SingleResult);

	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void SetFocusHNS(AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void ClearFocusHNS();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Crowd")
	void SetCrowdSteeringSuspended(bool bSuspend) { if (crowdComp) crowdComp->SuspendCrowdSteering(bSuspend); } // True means "suspended" & vice versa
};