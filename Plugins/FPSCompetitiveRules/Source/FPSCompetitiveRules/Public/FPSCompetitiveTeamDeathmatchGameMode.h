#pragma once

#include "CoreMinimal.h"
#include "FPSCompetitiveGameModeBase.h"

#include "FPSCompetitiveTeamDeathmatchGameMode.generated.h"

/**
 * Team Deathmatch game mode. Pair with GameState components:
 * UFPSCompetitiveDeathmatchModeRulesComponent, UFPSCompetitiveTeamRulesComponent.
 * PlayerState: UFPSCompetitivePlayerStateRulesComponent + UFPSCompetitivePlayerStatsComponent.
 *
 * Set Players Per Team on the deathmatch component (2 = 2v2, 3 = 3v3, 4 = 4v4).
 * Call ServerStartDeathmatch on the deathmatch component when the lobby is ready.
 */
UCLASS(BlueprintType, Blueprintable)
class FPSCOMPETITIVERULES_API AFPSCompetitiveTeamDeathmatchGameMode : public AFPSCompetitiveGameModeBase
{
	GENERATED_BODY()

public:
	AFPSCompetitiveTeamDeathmatchGameMode();

	/** Server: starts pre-match + match timers on UFPSCompetitiveDeathmatchModeRulesComponent. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Deathmatch")
	void StartTeamDeathmatch();

protected:
	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	UFUNCTION(BlueprintNativeEvent, Category = "Competitive|Deathmatch")
	bool ShouldAutoStartDeathmatchOnBeginPlay();

	virtual EFPSCompetitiveTeam PickTeamForNewPlayer_Implementation(APlayerState* PlayerState) override;
};
