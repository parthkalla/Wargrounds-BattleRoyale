#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerStart.h"
#include "FPSCompetitiveRulesTypes.h"

#include "FPSCompetitiveTeamPlayerStart.generated.h"

/**
 * Team-filtered PlayerStart. Place in the level and set Spawn Team in Details.
 * Team A / B spawns are used by AFPSCompetitiveGameModeBase and Team Deathmatch game modes.
 * Free For All spawns accept any player; Any accepts all teams when no team-specific start is found.
 */
UCLASS(BlueprintType, Blueprintable)
class FPSCOMPETITIVERULES_API AFPSCompetitiveTeamPlayerStart : public APlayerStart
{
	GENERATED_BODY()

public:
	AFPSCompetitiveTeamPlayerStart(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Spawn")
	EFPSCompetitiveSpawnTeam SpawnTeam = EFPSCompetitiveSpawnTeam::Any;

	/** If false, this start is ignored by competitive game modes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Spawn")
	bool bSpawnEnabled = true;

	UFUNCTION(BlueprintPure, Category = "Competitive|Spawn")
	bool CanSpawnPlayerTeam(EFPSCompetitiveTeam PlayerTeam) const;
};
