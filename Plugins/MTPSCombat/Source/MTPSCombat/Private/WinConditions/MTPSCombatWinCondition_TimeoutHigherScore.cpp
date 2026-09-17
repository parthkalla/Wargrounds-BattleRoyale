#include "WinConditions/MTPSCombatWinCondition_TimeoutHigherScore.h"

#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatScoringComponent.h"

bool UMTPSCombatWinCondition_TimeoutHigherScore::EvaluateCondition_Implementation(
	UMTPSCombatMatchComponent* Match,
	UMTPSCombatScoringComponent* Scoring,
	FMTPSCombatMatchResult& Result) const
{
	Result = FMTPSCombatMatchResult();
	if (!Match || !Scoring)
	{
		return false;
	}

	// Only decide when timer has expired.
	if (Match->GetRemainingMatchSeconds() > 0.0f)
	{
		return false;
	}

	uint8 BestTeamId = 0;
	bool bTie = false;
	Scoring->GetHighestTeamScore(BestTeamId, bTie);

	if (bTie || BestTeamId == 0)
	{
		Result.bHasWinner = false;
		Result.bDraw = true;
		Result.WinnerTeamId = 0;
		Result.Reason = DrawReason;
		return true;
	}

	Result.bHasWinner = true;
	Result.bDraw = false;
	Result.WinnerTeamId = BestTeamId;
	Result.Reason = WinReason;
	return true;
}

