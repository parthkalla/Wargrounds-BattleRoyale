#include "Components/Match/BR_TeamManagerComponent.h"
#include "Game/BR_PlayerState.h"
#include "Online/BR_PartySubsystem.h"
#include "GameFramework/GameStateBase.h"
#include "Math/UnrealMathUtility.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarBRTeamMode(TEXT("BR.TeamMode"), -1,
	TEXT("Team mode for the next match: -1 = match rules, 0 = solo, 1 = duo, 2 = trio, 3 = squad (4), 4 = strike team (5)."));

EBR_TeamSize UBR_TeamManagerComponent::ResolveTeamSize(EBR_TeamSize RulesSize)
{
	const int32 Mode = CVarBRTeamMode.GetValueOnGameThread();
	return Mode >= 0 && Mode < UE_ARRAY_COUNT(BR_TeamSizeOrder) ? BR_TeamSizeOrder[Mode] : RulesSize;
}

void UBR_TeamManagerComponent::SetTeamModeOverride(EBR_TeamSize TeamSize)
{
	for (int32 i = 0; i < UE_ARRAY_COUNT(BR_TeamSizeOrder); ++i)
	{
		if (BR_TeamSizeOrder[i] == TeamSize)
		{
			CVarBRTeamMode->Set(i, ECVF_SetByConsole);
		}
	}
}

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
	// Everyone on this server who is human came in through the same party: keep them together.
	Players.StableSort([](const ABR_PlayerState& A, const ABR_PlayerState& B) { return !A.IsABot() && B.IsABot(); });

	const int32 RosterSize = BR_GetTeamRosterSize(TeamSize);
	const bool bAutoFill = UBR_PartySubsystem::IsAutoFillEnabled(this);
	int32 NextTeamId = 0;
	int32 InTeam = RosterSize;
	for (int32 Index = 0; Index < Players.Num(); ++Index)
	{
		const bool bFirstBot = Index > 0 && Players[Index]->IsABot() && !Players[Index - 1]->IsABot();
		if (InTeam >= RosterSize || (bFirstBot && !bAutoFill))
		{
			++NextTeamId;
			InTeam = 0;
		}
		Players[Index]->SetTeamId(NextTeamId);
		++InTeam;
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
