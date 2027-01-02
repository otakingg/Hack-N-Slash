#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "EnemyBrainComponent.generated.h"

// This class handles the Enemy AI logic
// The brain is event based, meaning enemies will only react to events and not constantly tick

// It stores UObjects called "Enemy Sequences"
// The sequences represnt the actions an enemy can take
// All sequences inherit from the "EnemySequence" class, but can have their own custom blueprint code
// Sequence are spliut into "Proactive" & "Reactive" sequences
// Proactive: Attacking, Strafing, Flanking, etc.
// Reactive: Blocking, Dodging, etc.

class AEnemyController;
class ICombatant;
class UEnemySequence;
class UEnemSeqProactive;
class UEnemSeqReactive;
class UStateMachineComponent;
struct FAtkHitData;
struct FEnvQueryResult;
struct FGameplayTag;

USTRUCT(BlueprintType)
struct FEnemyBlackboard // Custom blackboard
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) AActor* TargetActor = nullptr;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) double TargetDistance = -1.0f;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) double TargetHeightDifference = 0.0f;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) AActor* LastDamageSource = nullptr;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) FVector LastKnownLocation = FVector::ZeroVector;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) FVector HomeLocation = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) double LastAttackTime = -1.0f;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) int32 RecentHits = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) TArray<AActor*> EQS_Actors;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) TArray<FVector> EQS_Locs;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) bool bLockedOn = false;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) bool bForgotTarget = false;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class HACK_N_SLASH_API UEnemyBrainComponent : public UActorComponent
{
    GENERATED_BODY()

protected:
    UPROPERTY(EditAnywhere, Category = "Brain")
    bool bDebug = false;

    UPROPERTY(Transient) APawn* owner = nullptr;
    UPROPERTY(Transient) AEnemyController* controller = nullptr;
    UPROPERTY(Transient) UStateMachineComponent* smComp = nullptr;
    ICombatant* iCombatant = nullptr;

    FTimerHandle TH_Decision; // Timer handle for proactive decision making
    FTimerHandle TH_ForgetTarget; // Timer handle for forgetting this enemy's target

    float forgetSeenActorGracePeriod = 5.0f;

    bool bEvaluatingProactive = false; // Currently evaluating proactive sequences?
    bool bEvaluatingReactive = false; // Currently evaluating reactive sequences?
    bool bTryStartOnCooldownFlag = true; // Flag for starting sequences on cooldown that want to be on cooldown at 1st engaement

    UPROPERTY(VisibleAnywhere, Category = "Brain")
    bool bActive = true;

    UPROPERTY(EditAnywhere, Category = "Brain", meta = (ToolTip = "Can this enemy forget their target via the perception component?"))
    bool bCanForget = false;

    UPROPERTY(EditDefaultsOnly, Category = "Brain")
    float decisionInterval = 0.2f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Brain", meta = (ClampMin = "0", ToolTip = "How much of a threat is this enemy to the player? Used by the Combat director's token system"))
    int32 tokens = 0;


    UPROPERTY(VisibleAnywhere, Category = "Brain|Cooldown", meta = (ClampMin = 0))
    int32 atkCooldown = 0;
    
    UPROPERTY(EditAnywhere, Category = "Brain|Cooldown", meta = (ClampMin = 0))
    int32 atkCooldownMax = 2;

    UPROPERTY(EditAnywhere, Category = "Brain|Cooldown", meta = (ClampMin = 0))
    int32 atkCooldownMin = 0;


    UPROPERTY(EditAnywhere, Category = "Brain|Pressure", meta = (ClampMin = 0.01f, ToolTip = "How long after being hit does this enemy forget the hits"))
    float recentHitsResetDelay = 1.5f;

    UPROPERTY(VisibleAnywhere, Category = "Brain|Pressure")
    double lastHitTime = -1.0f;


    UPROPERTY(EditDefaultsOnly, Category = "Brain|Sequences", meta = (ClampMin = "0", ClampMax = "1", ToolTip = "Low = Allow lower scores, High = Require higher scores. Proactive sequences only"))
    float selectionThreshold = 0.7f; // Sequences need to score within this percent of the highest scoring sequence to be selectable

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Brain|Sequences")
    UEnemySequence* activeSequence = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "Brain|Sequences")
    TArray<TSubclassOf<UEnemSeqProactive>> proactiveSequenceClasses; // Stores the classes of the proactive enemy sequences to instantiate

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Brain|Sequences")
    TArray<UEnemSeqProactive*> proactiveSequenceInstances; // Stores the instantiated proactive enemy sequences

    UPROPERTY(EditDefaultsOnly, Category = "Brain|Sequences")
    TArray<TSubclassOf<UEnemSeqReactive>> reactiveSequenceClasses; // Stores the classes of the reactive enemy sequences to instantiate

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Brain|Sequences")
    TArray<UEnemSeqReactive*> reactiveSequenceInstances; // Stores the instantiated reactive enemy sequences

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    bool EnsureReferences();    // Initializes pointer variables
    void InitializeSequences(); // Instantiates sequence objects
    bool CountsAsHit(const FAtkHitData& HitData) const;

    void DecisionTick(); // Decides which proactive sequence to execute. Runs every "decisionInterval" seconds
    void CalculateTargetDistance();
    void EvaluateSequencesProactive();
    UEnemSeqProactive* GetBestSequenceOffCoolDownProactive() const;
    UEnemSeqProactive* GetBestSequenceProactive() const;
    UEnemSeqReactive* GetBestSequenceReactive(const FAtkHitData& HitData) const;

    /** Event handlers */
    void HandleSensedSight(AActor* SeenActor);
    void HandleLostSight(AActor* LostActor);
    void HandleForgetSeenTarget();
    void HandleEQSQueryFinished(const FEnvQueryResult& Result);
    void HandleMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result);

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brain")
    FEnemyBlackboard blackboard;

    UPROPERTY(VisibleAnywhere, Category = "Brain|Sequences")
    FName prevSequenceName = NAME_None;

    UEnemyBrainComponent();

    UFUNCTION(BlueprintPure, Category = "Brain")
    AEnemyController* GetEnemyController() const { return controller; }

    UFUNCTION(BlueprintPure, Category = "Brain")
    UStateMachineComponent* GetStateMachine() const { return smComp; }

    UFUNCTION(BlueprintCallable, Category = "Brain")
    void PauseBrain();

    UFUNCTION(BlueprintCallable, Category = "Brain")
    void UnpauseBrain();

    UFUNCTION(BlueprintCallable, Category = "Brain")
    void ResetBrain();

    UFUNCTION(BlueprintCallable, Category = "Brain")
    void RegisterAtk();

    UFUNCTION(BlueprintPure, Category = "Brain")
    bool IsOffAtkCooldown() const;

    UFUNCTION(BlueprintPure, Category = "Brain")
    UEnemySequence* GetActiveSequence() const { return activeSequence; }

    void ActivateSequenceProactive(UEnemSeqProactive* Sequence);
    void ActivateSequenceReactive(UEnemSeqReactive* Sequence, const FAtkHitData& HitData);
    void DeactivateSequence();

    UFUNCTION(BlueprintCallable, Category = "Brain")
    void RemoveActiveSequence(); // Used by enemy sequences to null themselves out

    /** Event handlers */
    void HandleAnimNotify(const FGameplayTag& NotifyTag);
    void HandleReceiveHitPre(FAtkHitData& HitData); // Logic before calculating damage. For custom logic like: Blocking, dodging, nullifying specific attaks, etc.
    void HandleReceiveHitPost(const FAtkHitData& HitData); // Logic after calculating damage. For cusotm logic like: Phase shifts
};