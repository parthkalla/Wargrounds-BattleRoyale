#pragma once

#include "CoreMinimal.h"
#include "MTPSCombatMatchTypes.generated.h"

UENUM(BlueprintType)
enum class EMTPSCombatMatchPhase : uint8
{
	None UMETA(DisplayName = "None"),
	PreMatch UMETA(DisplayName = "Pre-Match"),
	InMatch UMETA(DisplayName = "In-Match"),
	PostMatch UMETA(DisplayName = "Post-Match")
};

USTRUCT(BlueprintType)
struct FMTPSCombatMatchResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Match")
	bool bHasWinner = false;

	/** 0 = "No Team"/Draw by convention. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Match")
	uint8 WinnerTeamId = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Match")
	bool bDraw = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Match")
	FName Reason = NAME_None;
};

/**
 * Single replicated payload so phase + absolute end times stay in sync on clients
 * (avoids WARMUP/timer desync when separate properties replicate out of order).
 */
USTRUCT(BlueprintType)
struct FMTPSCombatMatchReplicatedState
{
	GENERATED_BODY()

	UPROPERTY()
	EMTPSCombatMatchPhase Phase = EMTPSCombatMatchPhase::None;

	/** Absolute world time seconds when pre-match ends (server clock). 0 = inactive. */
	UPROPERTY()
	float PreMatchEndTimeSeconds = 0.0f;

	/** Absolute world time seconds when match ends (server clock). 0 = inactive. */
	UPROPERTY()
	float MatchEndTimeSeconds = 0.0f;

	UPROPERTY()
	bool bMatchEnded = false;

	UPROPERTY()
	FMTPSCombatMatchResult MatchResult;

	/**
	 * Server-refreshed seconds for the main HUD countdown (pre-match or in-match).
	 * Clients read this so the timer does not depend on GetServerWorldTimeSeconds sync.
	 */
	UPROPERTY()
	float SyncHUDCountdownSeconds = 0.0f;
};

