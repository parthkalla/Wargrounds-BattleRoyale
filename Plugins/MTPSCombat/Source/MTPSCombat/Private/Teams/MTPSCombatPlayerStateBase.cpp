#include "Teams/MTPSCombatPlayerStateBase.h"

#include "Components/MTPSCombatPlayerScoreComponent.h"
#include "Net/UnrealNetwork.h"

AMTPSCombatPlayerStateBase::AMTPSCombatPlayerStateBase()
{
	bReplicates = true;

	PlayerScoreComponent = CreateDefaultSubobject<UMTPSCombatPlayerScoreComponent>(TEXT("MTPSCombatPlayerScore"));
}

void AMTPSCombatPlayerStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMTPSCombatPlayerStateBase, TeamId);
}

void AMTPSCombatPlayerStateBase::OnRep_TeamId(uint8 OldTeamId)
{
	OnTeamChanged.Broadcast(TeamId);
}

void AMTPSCombatPlayerStateBase::ServerSetTeamId(uint8 NewTeamId)
{
	if (!HasAuthority())
	{
		return;
	}

	if (TeamId == NewTeamId)
	{
		return;
	}

	TeamId = NewTeamId;
	OnTeamChanged.Broadcast(TeamId);
	ForceNetUpdate();
}

