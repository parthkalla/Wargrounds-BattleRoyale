#include "FPSCompetitiveGameModeBase.h"

#include "FPSCompetitiveDeathmatchModeRulesComponent.h"
#include "FPSCompetitivePlayerStateRulesComponent.h"
#include "FPSCompetitiveTeamPlayerStart.h"
#include "FPSCompetitiveTeamRulesComponent.h"

#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

AFPSCompetitiveGameModeBase::AFPSCompetitiveGameModeBase()
{
	bAutoAssignTeamsOnLogin = true;
}

EFPSCompetitiveTeam AFPSCompetitiveGameModeBase::GetPlayerCompetitiveTeam(APlayerState* PlayerState) const
{
	if (!PlayerState)
	{
		return EFPSCompetitiveTeam::None;
	}

	if (const UFPSCompetitivePlayerStateRulesComponent* Rules = PlayerState->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>())
	{
		return Rules->GetTeam();
	}

	return EFPSCompetitiveTeam::None;
}

void AFPSCompetitiveGameModeBase::AssignPlayerToTeam(APlayerState* PlayerState, EFPSCompetitiveTeam Team)
{
	if (UFPSCompetitiveTeamRulesComponent* TeamRules = FindTeamRulesOnGameState())
	{
		TeamRules->ServerAssignPlayerToTeam(PlayerState, Team);
	}
	else if (UFPSCompetitivePlayerStateRulesComponent* Rules = PlayerState ? PlayerState->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>() : nullptr)
	{
		Rules->ServerSetTeam(Team);
	}
}

UClass* AFPSCompetitiveGameModeBase::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (!InController)
	{
		return Super::GetDefaultPawnClassForController_Implementation(InController);
	}

	APlayerState* PS = InController->GetPlayerState<APlayerState>();
	const EFPSCompetitiveTeam Team = GetPlayerCompetitiveTeam(PS);

	if (UFPSCompetitiveTeamRulesComponent* TeamRules = FindTeamRulesOnGameState())
	{
		if (const TSubclassOf<APawn> TeamPawn = TeamRules->GetPawnClassForTeam(Team))
		{
			return TeamPawn;
		}
	}

	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

AActor* AFPSCompetitiveGameModeBase::ChoosePlayerStart_Implementation(AController* Player)
{
	if (AFPSCompetitiveTeamPlayerStart* TeamStart = FindTeamPlayerStart(Player))
	{
		return TeamStart;
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}

void AFPSCompetitiveGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (!HasAuthority() || !bAutoAssignTeamsOnLogin || !NewPlayer)
	{
		return;
	}

	APlayerState* PS = NewPlayer->GetPlayerState<APlayerState>();
	if (!PS || GetPlayerCompetitiveTeam(PS) != EFPSCompetitiveTeam::None)
	{
		return;
	}

	const EFPSCompetitiveTeam Team = PickTeamForNewPlayer(PS);
	if (Team != EFPSCompetitiveTeam::None)
	{
		AssignPlayerToTeam(PS, Team);
	}
}

EFPSCompetitiveTeam AFPSCompetitiveGameModeBase::PickTeamForNewPlayer_Implementation(APlayerState* PlayerState)
{
	if (const AGameStateBase* GS = GetGameState<AGameStateBase>())
	{
		if (const UFPSCompetitiveDeathmatchModeRulesComponent* DM = GS->FindComponentByClass<UFPSCompetitiveDeathmatchModeRulesComponent>())
		{
			if (DM->bAutoAssignTeamsOnJoin)
			{
				return DM->ServerPickBalancedTeamForNewPlayer();
			}
		}
	}

	const int32 CountA = [this]()
	{
		int32 C = 0;
		if (const AGameStateBase* GS = GetGameState<AGameStateBase>())
		{
			for (APlayerState* PS : GS->PlayerArray)
			{
				if (GetPlayerCompetitiveTeam(PS) == EFPSCompetitiveTeam::Terrorists)
				{
					++C;
				}
			}
		}
		return C;
	}();

	const int32 CountB = [this]()
	{
		int32 C = 0;
		if (const AGameStateBase* GS = GetGameState<AGameStateBase>())
		{
			for (APlayerState* PS : GS->PlayerArray)
			{
				if (GetPlayerCompetitiveTeam(PS) == EFPSCompetitiveTeam::CounterTerrorists)
				{
					++C;
				}
			}
		}
		return C;
	}();

	return CountA <= CountB ? EFPSCompetitiveTeam::Terrorists : EFPSCompetitiveTeam::CounterTerrorists;
}

AFPSCompetitiveTeamPlayerStart* AFPSCompetitiveGameModeBase::FindTeamPlayerStart(AController* Player) const
{
	const APlayerState* PS = Player ? Player->GetPlayerState<APlayerState>() : nullptr;
	const EFPSCompetitiveTeam Team = GetPlayerCompetitiveTeam(const_cast<APlayerState*>(PS));

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AFPSCompetitiveTeamPlayerStart*> TeamSpecific;
	TArray<AFPSCompetitiveTeamPlayerStart*> FreeForAllOrAny;
	TArray<AFPSCompetitiveTeamPlayerStart*> Fallback;

	for (TActorIterator<AFPSCompetitiveTeamPlayerStart> It(World); It; ++It)
	{
		AFPSCompetitiveTeamPlayerStart* Start = *It;
		if (!Start || !Start->bSpawnEnabled)
		{
			continue;
		}

		if (!Start->CanSpawnPlayerTeam(Team))
		{
			continue;
		}

		switch (Start->SpawnTeam)
		{
		case EFPSCompetitiveSpawnTeam::TeamA:
		case EFPSCompetitiveSpawnTeam::TeamB:
			TeamSpecific.Add(Start);
			break;
		case EFPSCompetitiveSpawnTeam::FreeForAll:
			FreeForAllOrAny.Add(Start);
			break;
		default:
			Fallback.Add(Start);
			break;
		}
	}

	auto PickRandom = [](const TArray<AFPSCompetitiveTeamPlayerStart*>& Pool) -> AFPSCompetitiveTeamPlayerStart*
	{
		if (Pool.Num() == 0)
		{
			return nullptr;
		}
		return Pool[FMath::RandRange(0, Pool.Num() - 1)];
	};

	if (AFPSCompetitiveTeamPlayerStart* Chosen = PickRandom(TeamSpecific))
	{
		return Chosen;
	}
	if (AFPSCompetitiveTeamPlayerStart* Chosen = PickRandom(FreeForAllOrAny))
	{
		return Chosen;
	}
	return PickRandom(Fallback);
}

UFPSCompetitiveTeamRulesComponent* AFPSCompetitiveGameModeBase::FindTeamRulesOnGameState() const
{
	const AGameStateBase* GS = GetGameState<AGameStateBase>();
	return GS ? GS->FindComponentByClass<UFPSCompetitiveTeamRulesComponent>() : nullptr;
}
