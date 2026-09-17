#pragma once

#include "CoreMinimal.h"
#include "WinConditions/MTPSCombatWinConditionBase.h"
#include "MTPSCombatWinCondition_TimeoutHigherScore.generated.h"

/**
 * When match timer hits 0, ends match by highest team score (or draw on tie).
 * This condition should be present if you want deterministic timeout behavior.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API UMTPSCombatWinCondition_TimeoutHigherScore : public UMTPSCombatWinConditionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	FName WinReason = FName(TEXT("Timeout_WinByScore"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	FName DrawReason = FName(TEXT("Timeout_Draw"));

	virtual bool EvaluateCondition_Implementation(
		UMTPSCombatMatchComponent* Match,
		UMTPSCombatScoringComponent* Scoring,
		FMTPSCombatMatchResult& Result) const override;
};

