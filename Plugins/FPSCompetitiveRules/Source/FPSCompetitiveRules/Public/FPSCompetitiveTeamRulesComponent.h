#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSCompetitiveRulesTypes.h"

class APlayerState;

#include "FPSCompetitiveTeamRulesComponent.generated.h"

/**
 * Lives on GameState (recommended). Exposes Terrorist / Counter-Terrorist default pawn classes for Blueprint game modes.
 * Pair with UFPSCompetitivePlayerStateRulesComponent for per-player team assignment.
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitiveTeamRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitiveTeamRulesComponent();

	/** Pawn class spawned for Terrorists (dropdown in Details). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Spawn|Terrorists")
	TSubclassOf<APawn> TerroristPawnClass;

	/** Pawn class spawned for Counter-Terrorists (dropdown in Details). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Spawn|Counter-Terrorists")
	TSubclassOf<APawn> CounterTerroristPawnClass;

	UFUNCTION(BlueprintPure, Category = "Competitive|Team")
	TSubclassOf<APawn> GetPawnClassForTeam(EFPSCompetitiveTeam Team) const;

	/** Server: assigns team on the player's UFPSCompetitivePlayerStateRulesComponent (add that component to your PlayerState). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Team")
	void ServerAssignPlayerToTeam(APlayerState* PlayerState, EFPSCompetitiveTeam Team);

	/** Server: convenience swap between T and CT (spectators unchanged). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Team")
	void ServerSwapAllPlayerTeams();

protected:
	bool HasAuthorityOwner() const;
};
