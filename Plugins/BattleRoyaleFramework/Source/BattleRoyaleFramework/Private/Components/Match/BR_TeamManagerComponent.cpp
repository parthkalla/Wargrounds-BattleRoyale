#include "Components/Match/BR_TeamManagerComponent.h"
#include "Game/BR_PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Math/UnrealMathUtility.h"

UBR_TeamManagerComponent::UBR_TeamManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_TeamManagerComponent::AssignTeams(EBR_TeamSize TeamSize)
{
	if (!IsServer())
	{
		return;
	}

	AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GS)
	{
		return;
	}

	TArray<ABR_PlayerState*> Players;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (!BRPS->bIsEliminated)
			{
				Players.Add(BRPS);
			}
		}
	}

	for (int32 i = Players.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Players.Swap(i, j);
	}

	const int32 RosterSize = BR_GetTeamRosterSize(TeamSize);
	int32 NextTeamId = 0;
	for (int32 Index = 0; Index < Players.Num(); ++Index)
	{
		if (Index % RosterSize == 0)
		{
			++NextTeamId;
		}
		Players[Index]->SetTeamId(NextTeamId);
	}

	OnTeamsAssigned.Broadcast();
}

int32 UBR_TeamManagerComponent::GetAliveTeamCount() const
{
	AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GS)
	{
		return 0;
	}

	TSet<int32> AliveTeams;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (const ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (!BRPS->bIsEliminated && BRPS->TeamId != INDEX_NONE)
			{
				AliveTeams.Add(BRPS->TeamId);
			}
		}
	}
	return AliveTeams.Num();
}

TArray<APlayerState*> UBR_TeamManagerComponent::GetTeammates(APlayerState* Player) const
{
	TArray<APlayerState*> Result;
	const ABR_PlayerState* Self = Cast<ABR_PlayerState>(Player);
	AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!Self || !GS || Self->TeamId == INDEX_NONE)
	{
		return Result;
	}

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (BRPS->TeamId == Self->TeamId)
			{
				Result.Add(BRPS);
			}
		}
	}
	return Result;
}

APlayerState* UBR_TeamManagerComponent::GetFirstAliveMemberOfLastTeam() const
{
	AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GS)
	{
		return nullptr;
	}

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (!BRPS->bIsEliminated)
			{
				return BRPS;
			}
		}
	}
	return nullptr;
}
