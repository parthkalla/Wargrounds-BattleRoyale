#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Shared/BR_Enums.h"
#include "BR_GameMode.generated.h"

class UDA_BR_MatchRules;
class ABR_GameState;
class ABR_BotController;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABR_GameMode();

	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|GameMode")
	void OnPlayerEliminated(APlayerState* EliminatedPlayer, APlayerState* Killer = nullptr);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "BattleRoyale|GameMode")
	TSoftObjectPtr<UDA_BR_MatchRules> MatchRules;

protected:
	UFUNCTION()
	void HandleMatchPhaseChanged(EBR_MatchPhase NewPhase);

	void UpdateAliveCount();
	void CheckWinCondition();
	void SpawnWarGroundsVehicles();
	void SpawnLootZones();
	void SpawnPUBGStyleSettlement();
	void SpawnRoadNetwork();
	bool IsTeamMode() const;

	ABR_GameState* GetBRGameState() const;

	/** Keeps the lobby topped up with bots: MaxPlayers minus connected humans. */
	void TickBots();
	bool SpawnBot();
	void RemoveBot(ABR_BotController* Bot);

	FTimerHandle BotTimerHandle;
	TArray<TWeakObjectPtr<ABR_BotController>> Bots;
	TArray<FVector> BotSpawnPoints;
	int32 BotSerial = 0;
	bool bSettlementSpawned = false;
	bool bRoadsSpawned = false;
};
