#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSCombatTypes.h"
#include "MTPSCombatScoringComponent.generated.h"

class AGameStateBase;
class APlayerState;
class UMTPSCombatMatchComponent;
class UMTPSCombatPlayerScoreComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSCombatOnTeamStatsChanged, const TArray<FMTPSCombatTeamMatchStats>&, Teams);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSCombatOnKillRegistered, const FMTPSCombatKillEvent&, KillEvent, uint8, KillerTeamId);

/**
 * Authoritative scoring + team totals.
 * Intended to live on GameState (replicated). Updates per-player stats via UMTPSCombatPlayerScoreComponent on PlayerState.
 */
UCLASS(ClassGroup = (MTPSCombat), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatScoringComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatScoringComponent();

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Score")
	FMTPSCombatOnTeamStatsChanged OnTeamStatsChanged;

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Score")
	FMTPSCombatOnKillRegistered OnKillRegistered;

	/** Points awarded to killer for a kill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score", meta = (ClampMin = "0"))
	int32 KillScore = 100;

	/** Points awarded to assistant for an assist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score", meta = (ClampMin = "0"))
	int32 AssistScore = 50;

	/** Team score added for a kill (TDM style). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score", meta = (ClampMin = "0"))
	int32 TeamKillScore = 1;

	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Score")
	void ResetAllScores();

	/**
	 * Register a kill. Call this from your death/kill Blueprint on the SERVER.
	 * Updates killer/victim/assists player stats + team totals.
	 */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Score")
	bool RegisterKill(const FMTPSCombatKillEvent& KillEvent);

	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Score")
	bool AddTeamScore(uint8 TeamId, int32 ScoreDelta);

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score")
	const TArray<FMTPSCombatTeamMatchStats>& GetTeamStats() const { return ReplicatedTeams; }

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score")
	bool GetTeamScore(uint8 TeamId, int32& OutScore) const;

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score")
	int32 GetHighestTeamScore(uint8& OutBestTeamId, bool& OutTie) const;

	/** Reads team id from PlayerState via MTPSCombatTeamInterface (or returns 0 if none). */
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score")
	uint8 ResolveTeamIdForPlayerState(const APlayerState* PlayerState) const;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_Teams();

private:
	bool HasAuthorityOwner() const;
	UMTPSCombatPlayerScoreComponent* FindOrCreatePlayerScoreComponent(APlayerState* PlayerState) const;
	FMTPSCombatTeamMatchStats& FindOrAddTeam(uint8 TeamId);

	UPROPERTY(ReplicatedUsing = OnRep_Teams)
	TArray<FMTPSCombatTeamMatchStats> ReplicatedTeams;
};

