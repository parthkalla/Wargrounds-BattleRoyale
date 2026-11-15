#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "FPSCompetitiveRulesTypes.h"
class UFPSCompetitiveBombRulesComponent;

#include "FPSCompetitiveModeRulesComponent.generated.h"

/**
 * Lives on GameState (recommended). Drives MR-style rounds, freeze/buy, half-time, bomb-driven outcomes, and default economy.
 * Add UFPSCompetitiveBombRulesComponent + UFPSCompetitiveTeamRulesComponent on the same GameState for full CS-like flow.
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitiveModeRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitiveModeRulesComponent();

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Mode")
	FFPSCompetitiveOnMatchPhaseChanged OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Mode")
	FFPSCompetitiveOnRoundEnded OnRoundEnded;

	/** Row struct: FFPSCompetitiveBuyMenuItemRow */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Buy Menu")
	UDataTable* BuyMenuTable = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Timers", meta = (ClampMin = "0.0"))
	float FreezeTimeSeconds = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Timers", meta = (ClampMin = "1.0"))
	float RoundTimeSeconds = 115.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Timers", meta = (ClampMin = "0.0"))
	float RoundDecidedPauseSeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Timers", meta = (ClampMin = "0.0"))
	float HalfTimePauseSeconds = 20.0f;

	/** After this many rounds have finished, a half-time break runs once (swap teams in Blueprint or call ServerRunHalfTimeSideSwap). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Match", meta = (ClampMin = "1"))
	int32 FirstHalfRoundCount = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Match", meta = (ClampMin = "1"))
	int32 RoundsToWinMatch = 13;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Economy", meta = (ClampMin = "0"))
	int32 RoundWinMoney = 3250;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Economy", meta = (ClampMin = "0"))
	int32 RoundLossMoneyFlat = 1400;

	/** If true, ServerNotifyRoundWinner applies money + loss streak changes automatically. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Economy")
	bool bApplyDefaultEconomyOnRoundEnd = true;

	/** If true, ServerRunHalfTimeSideSwap runs automatically after the half-time pause. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Match")
	bool bAutoSwapTeamsOnHalfTime = true;

	UFUNCTION(BlueprintPure, Category = "Competitive|Mode")
	FFPSCompetitiveModeRepState GetModeState() const { return ModeRep; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Mode")
	EFPSCompetitiveMatchPhase GetMatchPhase() const { return ModeRep.Phase; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Mode")
	float GetRemainingPhaseSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Competitive|Mode")
	UDataTable* GetBuyMenuTable() const { return BuyMenuTable; }

	/** Server: begin round 1 from waiting. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Mode")
	void ServerStartMatch();

	/** Server: return to waiting (clears timers). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Mode")
	void ServerResetMatchToWaiting();

	/**
	 * Server: ends the active round if it is live (or freeze if you allow early cancel — not used by default).
	 * Updates scores, economy, and advances flow.
	 */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Mode")
	void ServerNotifyRoundWinner(EFPSCompetitiveTeam WinningTeam, EFPSCompetitiveRoundEndReason Reason);

	/** Server: applies swap on UFPSCompetitiveTeamRulesComponent if present (call at end of half-time). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Mode")
	void ServerRunHalfTimeSideSwap();

	/** Server: default win/loss payments for all connected players with UFPSCompetitivePlayerStateRulesComponent. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Mode")
	void ServerApplyDefaultRoundEndEconomy(EFPSCompetitiveTeam WinningTeam);

	UFUNCTION(BlueprintPure, Category = "Competitive|Mode")
	UFPSCompetitiveBombRulesComponent* FindBombRulesComponent() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_ModeRep();

	UPROPERTY(ReplicatedUsing = OnRep_ModeRep, BlueprintReadOnly, Category = "Competitive|Mode", meta = (AllowPrivateAccess = "true"))
	FFPSCompetitiveModeRepState ModeRep;

	EFPSCompetitiveMatchPhase ClientLastKnownMatchPhase = EFPSCompetitiveMatchPhase::WaitingToStart;

	bool bServerHalfTimeAlreadyHandled = false;

	FTimerHandle PhaseTimerHandle;
	FTimerHandle PollTimerHandle;

	UFUNCTION()
	void HandleBombPhaseChanged(EFPSCompetitiveBombPhase OldPhase, EFPSCompetitiveBombPhase NewPhase);

	void ServerPollRoundAndBombClock();

	bool HasAuthorityOwner() const;

	void ServerEnterMatchPhase(EFPSCompetitiveMatchPhase NewPhase, float OptionalTimedPhaseSeconds);

	void ServerBeginRoundLive();
	void ServerHandleRoundTimerExpired();
	void ServerHandleRoundDecidedPauseFinished();
	void ServerHandleHalfTimeFinished();

	void ClearPhaseTimers();

	UFUNCTION(BlueprintNativeEvent, Category = "Competitive|Mode")
	void OnCompetitiveRoundStarting(int32 ActiveRoundNumber);

	UFUNCTION(BlueprintNativeEvent, Category = "Competitive|Mode")
	void OnCompetitiveRoundEnded(int32 CompletedRoundsAfterThis, EFPSCompetitiveTeam WinningTeam, EFPSCompetitiveRoundEndReason Reason);
};
