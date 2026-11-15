#include "FPSCompetitiveTeamDeathmatchGameMode.h"

#include "FPSCompetitiveDeathmatchModeRulesComponent.h"
#include "FPSCompetitivePlayerStateRulesComponent.h"

#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

AFPSCompetitiveTeamDeathmatchGameMode::AFPSCompetitiveTeamDeathmatchGameMode()
{
	bAutoAssignTeamsOnLogin = true;
}

void AFPSCompetitiveTeamDeathmatchGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && ShouldAutoStartDeathmatchOnBeginPlay())
	{
		StartTeamDeathmatch();
	}
}

void AFPSCompetitiveTeamDeathmatchGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
}

void AFPSCompetitiveTeamDeathmatchGameMode::StartTeamDeathmatch()
{
	if (!HasAuthority())
	{
		return;
	}

	if (AGameStateBase* GS = GetGameState<AGameStateBase>())
	{
		if (UFPSCompetitiveDeathmatchModeRulesComponent* DM = GS->FindComponentByClass<UFPSCompetitiveDeathmatchModeRulesComponent>())
		{
			DM->ServerStartDeathmatch();
		}
	}
}

bool AFPSCompetitiveTeamDeathmatchGameMode::ShouldAutoStartDeathmatchOnBeginPlay_Implementation()
{
	return false;
}

EFPSCompetitiveTeam AFPSCompetitiveTeamDeathmatchGameMode::PickTeamForNewPlayer_Implementation(APlayerState* PlayerState)
{
	if (AGameStateBase* GS = GetGameState<AGameStateBase>())
	{
		if (UFPSCompetitiveDeathmatchModeRulesComponent* DM = GS->FindComponentByClass<UFPSCompetitiveDeathmatchModeRulesComponent>())
		{
			if (DM->bAutoAssignTeamsOnJoin)
			{
				return DM->ServerPickBalancedTeamForNewPlayer();
			}
		}
	}

	return Super::PickTeamForNewPlayer_Implementation(PlayerState);
}
