#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerStart.h"
#include "MTPSCombatPlayerStart.generated.h"

/**
 * Team-based PlayerStart. Place multiple in a level and set TeamId in Details.
 * Duplicate these to create multiple spawns per team.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API AMTPSCombatPlayerStart : public APlayerStart
{
	GENERATED_BODY()

public:
	/** 0 = any/no-team, 1 = Team A, 2 = Team B, ... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Team", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 TeamId = 0;

	/** If false, this start will never be chosen by MTPSCombatGameModeBase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Team")
	bool bEnabled = true;
};

