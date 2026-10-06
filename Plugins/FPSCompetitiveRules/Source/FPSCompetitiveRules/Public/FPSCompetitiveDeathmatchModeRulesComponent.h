#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSCompetitiveRulesTypes.h"

class APlayerState;

#include "FPSCompetitiveDeathmatchModeRulesComponent.generated.h"

/**
 * Lives on GameState. Team Deathmatch flow: pre-match countdown, match timer, team scores, and auto team sizing.
 * Bind widget Text blocks to BindPreMatchTimerText / BindMatchTimerText (BlueprintPure, HUD|Binding category).
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitiveDeathmatchModeRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitiveDeathmatchModeRulesComponent();

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Deathmatch")
	FFPSCompetitiveOnDeathmatchPhaseChanged OnDeathmatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Deathmatch")
	FFPSCompetitiveOnDeathmatchScoreChanged OnDeathmatchScoreChanged;

	/** Max players per side (e.g. 2 = 2v2, 4 = 4v4). Used by auto team assignment on the game mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Deathmatch|Teams", meta = (ClampMin = "1", ClampMax = "16"))
	int32 PlayersPerTeam = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Deathmatch|Teams")
	bool bAutoAssignTeamsOnJoin = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Deathmatch|Timers", meta = (ClampMin = "0.0"))
	float PreMatchDurationSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Deathmatch|Timers", meta = (ClampMin = "1.0"))
	float MatchDurationSeconds = 600.0f;

	/** If > 0, first team to reach this score wins the match (kill limit). 0 = time limit only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Deathmatch|Match", meta = (ClampMin = "0"))
	int32 ScoreLimitToWin = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Deathmatch|Match")
	bool bEndMatchOnScoreLimit = true;

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	FFPSCompetitiveDeathmatchRepState GetDeathmatchState() const { return DeathmatchRep; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	EFPSCompetitiveDeathmatchPhase GetDeathmatchPhase() const { return DeathmatchRep.Phase; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	int32 GetTeamAScore() const { return DeathmatchRep.TeamAScore; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	int32 GetTeamBScore() const { return DeathmatchRep.TeamBScore; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	float GetPreMatchRemainingSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	float GetMatchRemainingSeconds() const;

	/** UMG Text binding: remaining pre-match time as MM:SS (or "0:00" when inactive). */
	UFUNCTION(BlueprintPure, Category = "Competitive|HUD|Binding")
	FText BindPreMatchTimerText() const;

	/** UMG Text binding: remaining match time as MM:SS (or "0:00" when inactive). */
	UFUNCTION(BlueprintPure, Category = "Competitive|HUD|Binding")
	FText BindMatchTimerText() const;

	/** Server: start pre-match then live match. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Deathmatch")
	void ServerStartDeathmatch();

	UFUNCTION(BlueprintCallable, Category = "Competitive|Deathmatch")
	void ServerResetDeathmatchToWaiting();

	/**
	 * Server: call when a player is eliminated. Awards team kill, updates victim stats, optional assist credit.
	 * Killer / assisters must be valid PlayerStates on opposing teams for a team score increment.
	 */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Deathmatch")
	void ServerRegisterKill(
		APlayerState* VictimPlayerState,
		APlayerState* KillerPlayerState,
		const TArray<APlayerState*>& AssistPlayerStates);

	/** Server: pick Team A or B for a joining player (balances by PlayersPerTeam). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Deathmatch")
	EFPSCompetitiveTeam ServerPickBalancedTeamForNewPlayer() const;

	UFUNCTION(BlueprintPure, Category = "Competitive|Deathmatch")
	int32 GetTeamPlayerCount(EFPSCompetitiveTeam Team) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_DeathmatchRep();

	UPROPERTY(ReplicatedUsing = OnRep_DeathmatchRep, BlueprintReadOnly, Category = "Competitive|Deathmatch", meta = (AllowPrivateAccess = "true"))
	FFPSCompetitiveDeathmatchRepState DeathmatchRep;

	EFPSCompetitiveDeathmatchPhase ClientLastKnownPhase = EFPSCompetitiveDeathmatchPhase::WaitingToStart;
	int32 ClientLastTeamAScore = 0;
	int32 ClientLastTeamBScore = 0;

	FTimerHandle PhaseTimerHandle;
	FTimerHandle PollTimerHandle;

	void ServerPollTimers();
	void ServerEnterPhase(EFPSCompetitiveDeathmatchPhase NewPhase, float OptionalTimedPhaseSeconds);
	void ServerBeginMatchLive();
	void ServerHandlePreMatchFinished();
	void ServerHandleMatchTimeFinished();
	void ServerAddTeamScore(EFPSCompetitiveTeam ScoringTeam, int32 Delta);
	void ServerCheckScoreLimitWin();
	void ClearPhaseTimers();

	bool HasAuthorityOwner() const;

	static FText FormatSecondsAsTimerText(float Seconds);
};
