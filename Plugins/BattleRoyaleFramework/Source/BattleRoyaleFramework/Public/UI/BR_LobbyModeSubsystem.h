#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Online/BR_PartySubsystem.h"
#include "BR_LobbyModeSubsystem.generated.h"

class UUserWidget;

/**
 * Lobby level (ExtremeMultiplayerLobby, WB_Lobby menu): turns the multiplayer game mode cards into the
 * battle royale team modes (solo, duo, trio, squad, strike team) and points START MATCH at the battle map.
 * The pick is the only place the team mode is chosen; the match reads it through BR.TeamMode.
 */
UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_LobbyModeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION()
	void PickSolo();
	UFUNCTION()
	void PickDuo();
	UFUNCTION()
	void PickTrio();
	UFUNCTION()
	void PickSquad();
	UFUNCTION()
	void PickStrike();
	UFUNCTION()
	void StartMatch();
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void PickFPP();
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void PickTPP();
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Lobby")
	void SetMapPath(const FString& MapPath);

	/** Team mode 0-4 in BR_TeamSizeOrder. */
	void Pick(int32 Index);
	int32 GetPickedIndex() const;

	/** Battle map START MATCH travels to. */
	FString BattleMap = TEXT("/Game/maps/Level_Battle");

private:
	void Hook(UUserWidget* Lobby);
	void HideOtherModes(UUserWidget* Lobby);
	void RefreshCards();

	TWeakObjectPtr<UUserWidget> HookedLobby;
	TArray<TWeakObjectPtr<UUserWidget>> Cards;
	float SearchCooldown = 0.f;
	float TestTime = 0.f;
	int32 Searches = 0;
};
