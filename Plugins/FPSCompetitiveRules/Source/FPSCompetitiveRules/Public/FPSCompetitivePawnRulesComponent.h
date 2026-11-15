#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "FPSCompetitivePawnRulesComponent.generated.h"

/**
 * Optional pawn-side hooks for competitive rounds (alive flag, bomb interactions in Blueprint, etc.).
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitivePawnRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitivePawnRulesComponent();

	/** Server: marks owning pawn's PlayerState competitive component as dead for the current round (if present). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Pawn")
	void ServerMarkDeadForCurrentRound();

	/** Server: marks owning pawn's PlayerState competitive component alive (respawn / new round). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Pawn")
	void ServerMarkAliveForCurrentRound();

protected:
	bool HasAuthorityOwner() const;
};
