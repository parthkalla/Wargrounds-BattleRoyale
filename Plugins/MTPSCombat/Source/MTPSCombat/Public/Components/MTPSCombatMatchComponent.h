#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSCombatMatchTypes.h"
#include "UObject/SoftObjectPtr.h"
#include "MTPSCombatMatchComponent.generated.h"

class UMTPSCombatScoringComponent;
class UMTPSCombatWinConditionBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSCombatOnMatchPhaseChanged, EMTPSCombatMatchPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSCombatOnMatchEnded, const FMTPSCombatMatchResult&, Result);

/**
 * Match phase + timers + win-condition evaluation.
 *
 * Mobile-friendly: no Tick; uses timers and event-driven evaluation.
 * Intended to live on GameState (replicated).
 */
UCLASS(ClassGroup = (MTPSCombat), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatMatchComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatMatchComponent();

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Match")
	FMTPSCombatOnMatchPhaseChanged OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Match")
	FMTPSCombatOnMatchEnded OnMatchEnded;

	/** Soft class refs to win conditions (loaded on server when match starts). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Match", meta = (AllowedClasses = "/Script/MTPSCombat.MTPSCombatWinConditionBase"))
	TArray<TSoftClassPtr<UMTPSCombatWinConditionBase>> WinConditionClassRefs;

	/** How often to re-check "team empty" / roster-dependent conditions. 0 disables polling. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Match", meta = (ClampMin = "0.0"))
	float RosterCheckIntervalSeconds = 2.0f;

	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Match")
	void StartPreMatch(float PreMatchDurationSeconds);

	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Match")
	void StartMatch(float MatchDurationSeconds);

	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Match")
	void EndMatch(const FMTPSCombatMatchResult& Result);

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Match")
	EMTPSCombatMatchPhase GetMatchPhase() const { return ReplicatedMatchState.Phase; }

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Match")
	float GetRemainingPreMatchSeconds() const;

	/** During PreMatch returns pre-match countdown; during InMatch returns match time left; otherwise 0. */
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Match")
	float GetRemainingMatchSeconds() const;

	/** Re-evaluate all win conditions (server only). */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Match")
	void EvaluateWinConditions();

	/** Convenience hook: call this when score changes to evaluate conditions. */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Match")
	void NotifyScoreChanged();

	/** Access scoring component on owner (if present). */
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Match")
	UMTPSCombatScoringComponent* GetScoringComponent() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_ReplicatedMatchState();

private:
	bool HasAuthorityOwner() const;
	void SetMatchPhase(EMTPSCombatMatchPhase NewPhase);

	void HandlePreMatchExpired();
	void HandleMatchExpired();
	void HandleRosterCheckTick();

	void EnsureWinConditionsLoaded();

	void RefreshServerHUDCountdownInState();
	void EnsureHUDCountdownReplicationTimer();
	void ClearHUDCountdownReplicationTimer();

	/** Phase + end times + end flags replicate together so clients never read mismatched timer fields. */
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedMatchState)
	FMTPSCombatMatchReplicatedState ReplicatedMatchState;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMTPSCombatWinConditionBase>> WinConditions;

	FTimerHandle PreMatchTimerHandle;
	FTimerHandle MatchTimerHandle;
	FTimerHandle RosterCheckTimerHandle;
	FTimerHandle HUDCountdownReplicationTimerHandle;
};

