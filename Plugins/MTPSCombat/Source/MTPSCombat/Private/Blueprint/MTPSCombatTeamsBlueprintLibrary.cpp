#include "Blueprint/MTPSCombatTeamsBlueprintLibrary.h"

#include "Interfaces/MTPSCombatTeamInterface.h"
#include "Teams/MTPSCombatPlayerStart.h"
#include "Teams/MTPSCombatPlayerStateBase.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

void UMTPSCombatTeamsBlueprintLibrary::GetTeamPlayerStarts(
	const UObject* WorldContextObject,
	uint8 TeamId,
	TArray<AMTPSCombatPlayerStart*>& OutStarts)
{
	OutStarts.Reset();

	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AMTPSCombatPlayerStart> It(World); It; ++It)
	{
		AMTPSCombatPlayerStart* Start = *It;
		if (!Start || !Start->bEnabled)
		{
			continue;
		}

		// TeamId==0: return all enabled team starts
		if (TeamId == 0 || Start->TeamId == TeamId)
		{
			OutStarts.Add(Start);
		}
	}
}

APlayerStart* UMTPSCombatTeamsBlueprintLibrary::PickPlayerStartForTeam(const UObject* WorldContextObject, uint8 TeamId)
{
	TArray<AMTPSCombatPlayerStart*> Starts;
	GetTeamPlayerStarts(WorldContextObject, TeamId, Starts);

	// Fallback to "any team" starts
	if (Starts.Num() == 0 && TeamId != 0)
	{
		GetTeamPlayerStarts(WorldContextObject, 0, Starts);
	}

	if (Starts.Num() == 0)
	{
		return nullptr;
	}

	const int32 Index = FMath::RandRange(0, Starts.Num() - 1);
	return Starts[Index];
}

uint8 UMTPSCombatTeamsBlueprintLibrary::GetTeamIdFromPlayerState(const APlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return 0;
	}

	if (const AMTPSCombatPlayerStateBase* PSBase = Cast<AMTPSCombatPlayerStateBase>(PlayerState))
	{
		return PSBase->GetTeamId();
	}

	if (PlayerState->GetClass()->ImplementsInterface(UMTPSCombatTeamInterface::StaticClass()))
	{
		return IMTPSCombatTeamInterface::Execute_GetMTPSCombatTeamId(PlayerState);
	}

	return 0;
}

uint8 UMTPSCombatTeamsBlueprintLibrary::AssignBalancedTeam_Server(
	const UObject* WorldContextObject,
	AMTPSCombatPlayerStateBase* PlayerState,
	uint8 NumTeams)
{
	if (!WorldContextObject || !PlayerState || NumTeams <= 0)
	{
		return 0;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return 0;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return 0;
	}

	// Must be server
	if (!PlayerState->HasAuthority())
	{
		return PlayerState->GetTeamId();
	}

	TArray<int32> TeamCounts;
	TeamCounts.SetNumZeroed(int32(NumTeams) + 1);

	for (APlayerState* PS : GS->PlayerArray)
	{
		const uint8 TeamId = GetTeamIdFromPlayerState(PS);
		if (TeamId >= 1 && TeamId <= NumTeams)
		{
			TeamCounts[TeamId] += 1;
		}
	}

	uint8 BestTeam = 1;
	int32 BestCount = TeamCounts[1];
	for (uint8 TeamId = 2; TeamId <= NumTeams; ++TeamId)
	{
		if (TeamCounts[TeamId] < BestCount)
		{
			BestCount = TeamCounts[TeamId];
			BestTeam = TeamId;
		}
	}

	PlayerState->ServerSetTeamId(BestTeam);
	return BestTeam;
}

