#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FPSCompetitiveRulesTypes.h"

#include "FPSCompetitiveGameModeBase.generated.h"

class AFPSCompetitiveTeamPlayerStart;
class UFPSCompetitiveTeamRulesComponent;

/**
 * Base competitive game mode: team-based pawn class, AFPSCompetitiveTeamPlayerStart filtering, optional auto team assign.
 */
UCLASS(BlueprintType, Blueprintable)
class FPSCOMPETITIVERULES_API AFPSCompetitiveGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFPSCompetitiveGameModeBase();

	/** When true, PostLogin assigns Team A/B via deathmatch rules (if present) or balanced pick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Competitive|Teams")
	bool bAutoAssignTeamsOnLogin = true;

	UFUNCTION(BlueprintPure, Category = "Competitive|Teams")
	EFPSCompetitiveTeam GetPlayerCompetitiveTeam(APlayerState* PlayerState) const;

	UFUNCTION(BlueprintCallable, Category = "Competitive|Teams")
	void AssignPlayerToTeam(APlayerState* PlayerState, EFPSCompetitiveTeam Team);

protected:
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	UFUNCTION(BlueprintNativeEvent, Category = "Competitive|Teams")
	EFPSCompetitiveTeam PickTeamForNewPlayer(APlayerState* PlayerState);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Spawn")
	AFPSCompetitiveTeamPlayerStart* FindTeamPlayerStart(AController* Player) const;

	UFPSCompetitiveTeamRulesComponent* FindTeamRulesOnGameState() const;
};
