#include "Game/BR_GameMode.h"
#include "Actors/BR_LootSpawnZone.h"
#include "Actors/BR_VehicleSpawner.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Data/DA_BR_MatchRules.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"
#include "Game/BR_GameState.h"
#include "Game/BR_PlayerController.h"
#include "Game/BR_PlayerState.h"
#include "Shared/BR_Types.h"

ABR_GameMode::ABR_GameMode()
{
	GameStateClass = ABR_GameState::StaticClass();
	PlayerStateClass = ABR_PlayerState::StaticClass();
	DefaultPawnClass = ABR_Character::StaticClass();
	PlayerControllerClass = ABR_PlayerController::StaticClass();
}

void ABR_GameMode::BeginPlay()
{
	Super::BeginPlay();

	if (ABR_GameState* GS = GetBRGameState())
	{
		if (const UDA_BR_MatchRules* Rules = MatchRules.LoadSynchronous())
		{
			GS->TeamSize = Rules->TeamSize;
			GS->GameModeType = Rules->GameModeType;
			if (GS->MatchFlowComponent)
			{
				GS->MatchFlowComponent->MatchRules = MatchRules;
			}
		}

		if (GS->MatchFlowComponent)
		{
			GS->MatchFlowComponent->OnMatchPhaseChanged.AddDynamic(this, &ABR_GameMode::HandleMatchPhaseChanged);
		}
	}

	UpdateAliveCount();
}

void ABR_GameMode::HandleMatchPhaseChanged(EBR_MatchPhase NewPhase)
{
	if (!HasAuthority())
	{
		return;
	}

	if (NewPhase == EBR_MatchPhase::Drop)
	{
		SpawnLootZones();
	}
	else if (NewPhase == EBR_MatchPhase::InMatch)
	{
		SpawnWarGroundsVehicles();
	}

	UpdateAliveCount();
}

void ABR_GameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (ABR_GameState* GS = GetBRGameState())
	{
		if (GS->MatchFlowComponent)
		{
			const EBR_MatchPhase Phase = GS->MatchFlowComponent->GetMatchPhase();
			const UDA_BR_MatchRules* Rules = MatchRules.LoadSynchronous();
			if (Phase >= EBR_MatchPhase::Plane && Rules && !Rules->bAllowLateJoinAfterPlane)
			{
				if (ABR_PlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<ABR_PlayerState>() : nullptr)
				{
					PS->MarkEliminated(GS->AlivePlayerCount + 1);
					PS->bIsSpectating = true;
				}
			}
		}
	}

	UpdateAliveCount();
}

void ABR_GameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	UpdateAliveCount();
	CheckWinCondition();
}

void ABR_GameMode::OnPlayerEliminated(APlayerState* EliminatedPlayer, APlayerState* Killer)
{
	if (!HasAuthority() || !EliminatedPlayer)
	{
		return;
	}

	ABR_GameState* GS = GetBRGameState();
	ABR_PlayerState* Victim = Cast<ABR_PlayerState>(EliminatedPlayer);
	if (!GS || !Victim || Victim->bIsEliminated)
	{
		return;
	}

	Victim->MarkEliminated(GS->AlivePlayerCount);

	if (ABR_PlayerState* KillerPS = Cast<ABR_PlayerState>(Killer))
	{
		KillerPS->AddKill();
	}

	FBR_KillEvent Event;
	Event.Killer = Killer;
	Event.Victim = EliminatedPlayer;
	GS->MulticastKillFeed(Event);

	UpdateAliveCount();
	CheckWinCondition();
}

void ABR_GameMode::UpdateAliveCount()
{
	if (!HasAuthority())
	{
		return;
	}

	int32 Alive = 0;
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (const ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (!BRPS->bIsEliminated)
			{
				++Alive;
			}
		}
	}

	if (ABR_GameState* GS = GetBRGameState())
	{
		GS->AlivePlayerCount = Alive;
	}
}

void ABR_GameMode::CheckWinCondition()
{
	if (!HasAuthority())
	{
		return;
	}

	ABR_GameState* GS = GetBRGameState();
	if (!GS || !GS->MatchFlowComponent || !GS->TeamManagerComponent)
	{
		return;
	}

	if (GS->MatchFlowComponent->GetMatchPhase() < EBR_MatchPhase::InMatch)
	{
		return;
	}

	if (IsTeamMode())
	{
		if (GS->TeamManagerComponent->GetAliveTeamCount() <= 1)
		{
			GS->MatchFlowComponent->EndMatch(GS->TeamManagerComponent->GetFirstAliveMemberOfLastTeam());
		}
	}
	else if (GS->AlivePlayerCount <= 1)
	{
		GS->MatchFlowComponent->EndMatch(GS->TeamManagerComponent->GetFirstAliveMemberOfLastTeam());
	}
}

void ABR_GameMode::SpawnWarGroundsVehicles()
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	for (TActorIterator<ABR_VehicleSpawner> It(GetWorld()); It; ++It)
	{
		It->SpawnVehicle();
	}
}

void ABR_GameMode::SpawnLootZones()
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	for (TActorIterator<ABR_LootSpawnZone> It(GetWorld()); It; ++It)
	{
		It->SpawnLoot();
	}
}

bool ABR_GameMode::IsTeamMode() const
{
	if (const ABR_GameState* GS = GetBRGameState())
	{
		return GS->TeamSize != EBR_TeamSize::Solo;
	}
	return false;
}

ABR_GameState* ABR_GameMode::GetBRGameState() const
{
	return GetGameState<ABR_GameState>();
}
