#include "WinConditions/MTPSCombatWinCondition_ScoreCap.h"

#include "Components/MTPSCombatScoringComponent.h"

bool UMTPSCombatWinCondition_ScoreCap::EvaluateCondition_Implementation(
	UMTPSCombatMatchComponent* Match,
	UMTPSCombatScoringComponent* Scoring,
	FMTPSCombatMatchResult& Result) const
{
	Result = FMTPSCombatMatchResult();
	if (!Scoring || ScoreCap <= 0)
	{
		return false;
	}

	const TArray<FMTPSCombatTeamMatchStats>& Teams = Scoring->GetTeamStats();
	for (const FMTPSCombatTeamMatchStats& Team : Teams)
	{
		if (Team.Score >= ScoreCap)
		{
			Result.bHasWinner = true;
			Result.WinnerTeamId = Team.TeamId;
			Result.bDraw = false;
			Result.Reason = Reason;
			return true;
		}
	}

	return false;
}

