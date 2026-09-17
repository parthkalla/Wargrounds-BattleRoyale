#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatPlayerScoreComponent.h"
#include "Components/MTPSCombatScoringComponent.h"
#include "MTPSCombatMatchTypes.h"
#include "MTPSCombatTypes.h"
#include "MTPSCombatUIBindingComponent.generated.h"

class APlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMTPSCombatOnUIRefresh);

/**
 * UI helper component:
 * - Binds to score/match delegates for instant updates
 * - Also fires a low-frequency refresh event (timer) so UMG can update match timer text easily
 *
 * Suggested attach: PlayerController (or HUD actor).
 */
UCLASS(ClassGroup = (MTPSCombat), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatUIBindingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatUIBindingComponent();

	/** How often to broadcast OnUIRefresh (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|UI", meta = (ClampMin = "0.1"))
	float UIRefreshIntervalSeconds = 0.5f;

	/** Broadcast every UIRefreshIntervalSeconds on clients. */
	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|UI")
	FMTPSCombatOnUIRefresh OnUIRefresh;

	/** Team score changed (replicated) or refreshed. */
	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|UI")
	FMTPSCombatOnTeamStatsChanged OnTeamStatsChanged;

	/** Local player's stats changed (replicated) or refreshed. */
	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|UI")
	FMTPSCombatOnPlayerStatsChanged OnLocalPlayerStatsChanged;

	/** Match phase changed (replicated). */
	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|UI")
	FMTPSCombatOnMatchPhaseChanged OnMatchPhaseChanged;

	/** Match ended (replicated). */
	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|UI")
	FMTPSCombatOnMatchEnded OnMatchEnded;

	/** Force refresh broadcasts once (useful after widget construct). */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|UI")
	void RefreshNow();

	/** Convenience getters for widgets (no ticking needed). */
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|UI")
	float GetRemainingPreMatchSeconds() const;

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|UI")
	float GetRemainingMatchSeconds() const;

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|UI")
	EMTPSCombatMatchPhase GetMatchPhase() const;

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|UI")
	bool GetLocalPlayerStats(FMTPSCombatPlayerMatchStats& OutStats) const;

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|UI")
	const TArray<FMTPSCombatTeamMatchStats>& GetTeamStats() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void TryBind();
	void HandleUIRefreshTick();

	UMTPSCombatMatchComponent* ResolveMatch() const;
	UMTPSCombatScoringComponent* ResolveScoring() const;
	APlayerState* ResolveLocalPlayerState() const;
	UMTPSCombatPlayerScoreComponent* ResolveLocalPlayerScoreComponent() const;

	/** Dynamic delegate sinks must be UFUNCTION so AddDynamic / RemoveDynamic are reliable. */
	UFUNCTION()
	void HandleTeamsChanged(const TArray<FMTPSCombatTeamMatchStats>& Teams);

	UFUNCTION()
	void HandleLocalStatsChanged(const FMTPSCombatPlayerMatchStats& Stats);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMTPSCombatMatchPhase Phase);

	UFUNCTION()
	void HandleMatchEnded(const FMTPSCombatMatchResult& Result);

	void UnbindAll();

	FTimerHandle RefreshTimerHandle;
	FTimerHandle RebindTimerHandle;

	/** Objects we have registered On* delegates on (for clean RemoveDynamic). */
	UPROPERTY(Transient)
	TWeakObjectPtr<UMTPSCombatScoringComponent> BoundScoring;

	UPROPERTY(Transient)
	TWeakObjectPtr<UMTPSCombatMatchComponent> BoundMatch;

	UPROPERTY(Transient)
	TWeakObjectPtr<UMTPSCombatPlayerScoreComponent> BoundLocalScore;
};

