#pragma once

#include "CoreMinimal.h"

class APlayerState;

#include "FPSCompetitiveRulesTypes.generated.h"

UENUM(BlueprintType)
enum class EFPSCompetitiveTeam : uint8
{
	None UMETA(DisplayName = "None / Spectator"),
	Terrorists UMETA(DisplayName = "Terrorists"),
	CounterTerrorists UMETA(DisplayName = "Counter-Terrorists")
};

UENUM(BlueprintType)
enum class EFPSCompetitiveMatchPhase : uint8
{
	WaitingToStart UMETA(DisplayName = "Waiting To Start"),
	FreezeTime UMETA(DisplayName = "Freeze / Buy"),
	RoundLive UMETA(DisplayName = "Round Live"),
	RoundDecided UMETA(DisplayName = "Round Decided"),
	HalfTime UMETA(DisplayName = "Half Time"),
	MatchEnded UMETA(DisplayName = "Match Ended")
};

UENUM(BlueprintType)
enum class EFPSCompetitiveRoundEndReason : uint8
{
	Unknown UMETA(DisplayName = "Unknown"),
	TimeExpired UMETA(DisplayName = "Time Expired"),
	Elimination UMETA(DisplayName = "Elimination"),
	BombPlanted UMETA(DisplayName = "Bomb Planted (still ticking)"),
	BombDefused UMETA(DisplayName = "Bomb Defused"),
	BombDetonated UMETA(DisplayName = "Bomb Detonated"),
	Admin UMETA(DisplayName = "Admin / Script")
};

UENUM(BlueprintType)
enum class EFPSCompetitiveBombPhase : uint8
{
	Inactive UMETA(DisplayName = "Inactive"),
	SpawnedWorld UMETA(DisplayName = "Spawned (world)"),
	Carried UMETA(DisplayName = "Carried"),
	Planted UMETA(DisplayName = "Planted"),
	Defused UMETA(DisplayName = "Defused"),
	Detonated UMETA(DisplayName = "Detonated")
};

USTRUCT(BlueprintType)
struct FFPSCompetitiveModeRepState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Competitive")
	EFPSCompetitiveMatchPhase Phase = EFPSCompetitiveMatchPhase::WaitingToStart;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive")
	int32 CurrentRoundIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive")
	int32 ScoreCounterTerrorists = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive")
	int32 ScoreTerrorists = 0;

	/** Server world seconds when the current phase ends (0 = no timed end). */
	UPROPERTY(BlueprintReadOnly, Category = "Competitive")
	float PhaseEndTimeServerSeconds = 0.0f;

	/** Increments after each completed round (used for half-time breaks). */
	UPROPERTY(BlueprintReadOnly, Category = "Competitive")
	int32 CompletedRounds = 0;
};

USTRUCT(BlueprintType)
struct FFPSCompetitiveBombRepState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Bomb")
	EFPSCompetitiveBombPhase BombPhase = EFPSCompetitiveBombPhase::Inactive;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Bomb")
	FVector PlantLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Bomb")
	APlayerState* CarrierPlayerState = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Bomb")
	float FuseEndTimeServerSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Bomb")
	float DefuseEndTimeServerSeconds = 0.0f;
};

USTRUCT(BlueprintType)
struct FFPSCompetitivePlayerRulesRepState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Player")
	EFPSCompetitiveTeam Team = EFPSCompetitiveTeam::None;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Player")
	int32 Money = 800;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Player")
	int32 ConsecutiveRoundLosses = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Player")
	bool bIsAliveThisRound = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFPSCompetitiveOnMatchPhaseChanged, EFPSCompetitiveMatchPhase, OldPhase, EFPSCompetitiveMatchPhase, NewPhase);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FFPSCompetitiveOnRoundEnded, int32, RoundIndex, EFPSCompetitiveTeam, WinnerTeam, EFPSCompetitiveRoundEndReason, Reason, bool, bSwapSidesNext);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFPSCompetitiveOnBombPhaseChanged, EFPSCompetitiveBombPhase, OldPhase, EFPSCompetitiveBombPhase, NewPhase);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FFPSCompetitiveOnPurchaseResult, bool, bSuccess, FName, RowName, FText, Message);

/** Team Deathmatch / spawn filtering (Team A & B map to Terrorists / Counter-Terrorists in competitive team enums). */
UENUM(BlueprintType)
enum class EFPSCompetitiveSpawnTeam : uint8
{
	Any UMETA(DisplayName = "Any Team"),
	TeamA UMETA(DisplayName = "Team A"),
	TeamB UMETA(DisplayName = "Team B"),
	FreeForAll UMETA(DisplayName = "Free For All")
};

UENUM(BlueprintType)
enum class EFPSCompetitiveDeathmatchPhase : uint8
{
	WaitingToStart UMETA(DisplayName = "Waiting To Start"),
	PreMatch UMETA(DisplayName = "Pre Match"),
	MatchLive UMETA(DisplayName = "Match Live"),
	MatchEnded UMETA(DisplayName = "Match Ended")
};

USTRUCT(BlueprintType)
struct FFPSCompetitiveDeathmatchRepState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Deathmatch")
	EFPSCompetitiveDeathmatchPhase Phase = EFPSCompetitiveDeathmatchPhase::WaitingToStart;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Deathmatch")
	int32 TeamAScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Deathmatch")
	int32 TeamBScore = 0;

	/** Server world seconds when pre-match ends (0 = no timed pre-match). */
	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Deathmatch")
	float PreMatchEndTimeServerSeconds = 0.0f;

	/** Server world seconds when the live match ends (0 = no timed match). */
	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Deathmatch")
	float MatchEndTimeServerSeconds = 0.0f;
};

USTRUCT(BlueprintType)
struct FFPSCompetitivePlayerStatsRepState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Stats")
	int32 Kills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Stats")
	int32 Deaths = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Stats")
	int32 Assists = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Competitive|Stats")
	APlayerState* LastKilledByPlayerState = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFPSCompetitiveOnDeathmatchPhaseChanged, EFPSCompetitiveDeathmatchPhase, OldPhase, EFPSCompetitiveDeathmatchPhase, NewPhase);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FFPSCompetitiveOnDeathmatchScoreChanged, int32, OldTeamAScore, int32, NewTeamAScore, int32, OldTeamBScore, int32, NewTeamBScore);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FFPSCompetitiveOnPlayerStatsChanged, int32, OldKills, int32, NewKills, int32, OldDeaths, int32, NewDeaths);
