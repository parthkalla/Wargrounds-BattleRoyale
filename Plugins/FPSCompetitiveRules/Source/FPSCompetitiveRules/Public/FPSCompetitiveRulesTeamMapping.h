#pragma once

#include "FPSCompetitiveRulesTypes.h"

/** Team A = Terrorists, Team B = Counter-Terrorists (shared with bomb-defuse team rules). */
inline EFPSCompetitiveTeam FPSCompetitive_SpawnTeamToCompetitiveTeam(EFPSCompetitiveSpawnTeam SpawnTeam)
{
	switch (SpawnTeam)
	{
	case EFPSCompetitiveSpawnTeam::TeamA:
		return EFPSCompetitiveTeam::Terrorists;
	case EFPSCompetitiveSpawnTeam::TeamB:
		return EFPSCompetitiveTeam::CounterTerrorists;
	default:
		return EFPSCompetitiveTeam::None;
	}
}

inline EFPSCompetitiveSpawnTeam FPSCompetitive_CompetitiveTeamToSpawnTeam(EFPSCompetitiveTeam Team)
{
	switch (Team)
	{
	case EFPSCompetitiveTeam::Terrorists:
		return EFPSCompetitiveSpawnTeam::TeamA;
	case EFPSCompetitiveTeam::CounterTerrorists:
		return EFPSCompetitiveSpawnTeam::TeamB;
	default:
		return EFPSCompetitiveSpawnTeam::Any;
	}
}

inline bool FPSCompetitive_IsTeamAScore(EFPSCompetitiveTeam Team)
{
	return Team == EFPSCompetitiveTeam::Terrorists;
}

inline bool FPSCompetitive_IsTeamBScore(EFPSCompetitiveTeam Team)
{
	return Team == EFPSCompetitiveTeam::CounterTerrorists;
}
