#include "Game/BR_PlayerState.h"
#include "Net/UnrealNetwork.h"

ABR_PlayerState::ABR_PlayerState()
{
	bReplicates = true;
}

void ABR_PlayerState::SetTeamId(int32 NewTeamId)
{
	if (HasAuthority())
	{
		TeamId = NewTeamId;
	}
}

void ABR_PlayerState::AddKill()
{
	if (HasAuthority())
	{
		++KillCount;
	}
}

void ABR_PlayerState::MarkEliminated(int32 InPlacement)
{
	if (!HasAuthority())
	{
		return;
	}
	bIsEliminated = true;
	bIsSpectating = true;
	Placement = InPlacement;
}

void ABR_PlayerState::OnRep_TeamId() {}
void ABR_PlayerState::OnRep_KillCount() {}
void ABR_PlayerState::OnRep_Placement() {}
void ABR_PlayerState::OnRep_IsEliminated() {}

void ABR_PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_PlayerState, TeamId);
	DOREPLIFETIME(ABR_PlayerState, KillCount);
	DOREPLIFETIME(ABR_PlayerState, Placement);
	DOREPLIFETIME(ABR_PlayerState, bIsEliminated);
	DOREPLIFETIME(ABR_PlayerState, bIsSpectating);
	DOREPLIFETIME(ABR_PlayerState, bHasLanded);
	DOREPLIFETIME(ABR_PlayerState, EquippedPower);
}
