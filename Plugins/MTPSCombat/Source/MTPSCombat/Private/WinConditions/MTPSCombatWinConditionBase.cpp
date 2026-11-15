#include "WinConditions/MTPSCombatWinConditionBase.h"

bool UMTPSCombatWinConditionBase::EvaluateCondition_Implementation(
	UMTPSCombatMatchComponent* Match,
	UMTPSCombatScoringComponent* Scoring,
	FMTPSCombatMatchResult& Result) const
{
	Result = FMTPSCombatMatchResult();
	return false;
}

