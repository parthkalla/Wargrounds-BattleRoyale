#include "WinConditions/MTPSCombatWinCondition_TeamEmpty.h"

#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatScoringComponent.h"

#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

static bool MTPS_IsActivePlayerState(const APlayerState* PS, bool bIgnoreSpectators)
{
	if (!PS)
	{
		return false;
	}
	if (bIgnoreSpectators && PS->IsOnlyASpectator())
	{
		return false;
	}
	return true;
}

bool UMTPSCombatWinCondition_TeamEmpty::EvaluateCondition_Implementation(
	UMTPSCombatMatchComponent* Match,
	UMTPSCombatScoringComponent* Scoring,
	FMTPSCombatMatchResult& Result) const
{
	Result = FMTPSCombatMatchResult();
	if (!Match)
	{
		return false;
	}

	AGameStateBase* GS = Cast<AGameStateBase>(Match->GetOwner());
	if (!GS)
	{
		return false;
	}

	// Count players by team.
	TMap<uint8, int32> Counts;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!MTPS_IsActivePlayerState(PS, bIgnoreSpectators))
		{
			continue;
		}

		const uint8 TeamId = Scoring ? Scoring->ResolveTeamIdForPlayerState(PS) : 0;
		if (TeamId == 0)
		{
			continue;
		}

		if (TrackedTeams.Num() > 0 && !TrackedTeams.Contains(TeamId))
		{
			continue;
		}

		Counts.FindOrAdd(TeamId) += 1;
	}

	if (Counts.Num() <= 1)
	{
		return false; // not enough info / single team game
	}

	// Find any empty team among tracked teams.
	TArray<uint8> TeamsToCheck = TrackedTeams;
	if (TeamsToCheck.Num() == 0)
	{
		Counts.GetKeys(TeamsToCheck);
	}

	for (const uint8 TeamId : TeamsToCheck)
	{
		const int32* Count = Counts.Find(TeamId);
		if (!Count || *Count <= 0)
		{
			// Winner is "the other team" with players. If multiple, pick highest score team.
			uint8 BestTeamId = 0;
			bool bTie = false;
			if (Scoring)
			{
				Scoring->GetHighestTeamScore(BestTeamId, bTie);
			}

			if (BestTeamId == 0 || bTie)
			{
				// Fallback: pick any non-empty team.
				for (const TPair<uint8, int32>& Pair : Counts)
				{
					if (Pair.Key != TeamId && Pair.Value > 0)
					{
						BestTeamId = Pair.Key;
						break;
					}
				}
			}

			if (BestTeamId == 0)
			{
				return false;
			}

			Result.bHasWinner = true;
			Result.bDraw = false;
			Result.WinnerTeamId = BestTeamId;
			Result.Reason = Reason;
			return true;
		}
	}

	return false;
}

