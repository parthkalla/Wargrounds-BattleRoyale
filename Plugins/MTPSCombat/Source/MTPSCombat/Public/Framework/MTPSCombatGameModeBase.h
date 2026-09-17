#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MTPSCombatGameModeBase.generated.h"

/**
 * GameMode wired by default to MTPSCombat GameState / PlayerController / PlayerState bases.
 * No extra components on the GameMode itself — scoring and match live on GameState.
 * Create a Blueprint child for map rules, default pawn, etc.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API AMTPSCombatGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMTPSCombatGameModeBase();
};
