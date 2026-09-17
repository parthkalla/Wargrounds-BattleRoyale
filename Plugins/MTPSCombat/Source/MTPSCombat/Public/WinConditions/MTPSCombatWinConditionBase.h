#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MTPSCombatMatchTypes.h"
#include "MTPSCombatWinConditionBase.generated.h"

class UMTPSCombatMatchComponent;
class UMTPSCombatScoringComponent;

/**
 * Base win condition object.
 * Implement EvaluateCondition in BP or C++ to end match when condition is satisfied.
 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class MTPSCOMBAT_API UMTPSCombatWinConditionBase : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	bool bEnabled = true;

	/** Return true when satisfied and fill out Result. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MTPSCombat|WinCondition")
	bool EvaluateCondition(UMTPSCombatMatchComponent* Match, UMTPSCombatScoringComponent* Scoring, FMTPSCombatMatchResult& Result) const;
	virtual bool EvaluateCondition_Implementation(UMTPSCombatMatchComponent* Match, UMTPSCombatScoringComponent* Scoring, FMTPSCombatMatchResult& Result) const;
};

