#include "FPSCompetitiveTeamPlayerStart.h"

#include "FPSCompetitiveRulesTeamMapping.h"

AFPSCompetitiveTeamPlayerStart::AFPSCompetitiveTeamPlayerStart(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

bool AFPSCompetitiveTeamPlayerStart::CanSpawnPlayerTeam(EFPSCompetitiveTeam PlayerTeam) const
{
	if (!bSpawnEnabled)
	{
		return false;
	}

	switch (SpawnTeam)
	{
	case EFPSCompetitiveSpawnTeam::FreeForAll:
	case EFPSCompetitiveSpawnTeam::Any:
		return true;
	case EFPSCompetitiveSpawnTeam::TeamA:
		return PlayerTeam == EFPSCompetitiveTeam::Terrorists;
	case EFPSCompetitiveSpawnTeam::TeamB:
		return PlayerTeam == EFPSCompetitiveTeam::CounterTerrorists;
	default:
		return true;
	}
}
