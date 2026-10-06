#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Shared/BR_Enums.h"
#include "DA_BR_MatchRules.generated.h"

UCLASS(BlueprintType, meta = (DisplayName = "BR Match Rules"))
class BATTLEROYALEFRAMEWORK_API UDA_BR_MatchRules : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Mode")
	EBR_TeamSize TeamSize = EBR_TeamSize::Squad;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Mode")
	EBR_GameModeType GameModeType = EBR_GameModeType::Classic;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float LobbyWaitTime = 45.0f;

	/** Lobby countdown runs from the moment the lobby opens; the match starts at zero with whoever joined. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers")
	bool bLobbyCountdownStartsImmediately = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers")
	bool bPlayIntroCinematic = true;

	/** PreMatch length when the intro cinematic plays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "4.0"))
	float IntroCinematicDuration = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float PreMatchDuration = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float PlaneDuration = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float DropGraceDuration = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float ZoneStartDelay = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float MatchDuration = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Timers", meta = (ClampMin = "0.0"))
	float PostMatchDuration = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Players", meta = (ClampMin = "1"))
	int32 MinPlayersToStart = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Players", meta = (ClampMin = "1"))
	int32 MaxPlayers = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Players")
	bool bAutoStartWhenFull = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Players")
	bool bAllowLateJoinAfterPlane = false;
};
