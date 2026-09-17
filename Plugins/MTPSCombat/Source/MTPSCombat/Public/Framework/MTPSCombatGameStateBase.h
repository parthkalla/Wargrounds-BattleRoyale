#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatScoringComponent.h"
#include "GameFramework/GameStateBase.h"
#include "MTPSCombatGameStateBase.generated.h"

/**
 * GameState with MTPSCombat scoring + match components (default subobjects).
 * Create a Blueprint child and set it as your Game Mode's Game State Class.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API AMTPSCombatGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	AMTPSCombatGameStateBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMTPSCombatScoringComponent> ScoringComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMTPSCombatMatchComponent> MatchComponent;
};
