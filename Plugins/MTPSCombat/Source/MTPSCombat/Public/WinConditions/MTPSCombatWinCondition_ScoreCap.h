#pragma once

#include "CoreMinimal.h"
#include "WinConditions/MTPSCombatWinConditionBase.h"
#include "MTPSCombatWinCondition_ScoreCap.generated.h"

/** Ends match when any team score reaches or exceeds ScoreCap. */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API UMTPSCombatWinCondition_ScoreCap : public UMTPSCombatWinConditionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition", meta = (ClampMin = "1"))
	int32 ScoreCap = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	FName Reason = FName(TEXT("ScoreCap"));

	virtual bool EvaluateCondition_Implementation(
		UMTPSCombatMatchComponent* Match,
		UMTPSCombatScoringComponent* Scoring,
		FMTPSCombatMatchResult& Result) const override;
};

