#include "FPSCompetitivePlayerStatsComponent.h"

#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UFPSCompetitivePlayerStatsComponent::UFPSCompetitivePlayerStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UFPSCompetitivePlayerStatsComponent::BeginPlay()
{
	Super::BeginPlay();
	ClientPreviousStatsRep = StatsRep;
}

void UFPSCompetitivePlayerStatsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UFPSCompetitivePlayerStatsComponent, StatsRep);
}

void UFPSCompetitivePlayerStatsComponent::OnRep_StatsRep()
{
	BroadcastStatsIfChanged();
}

void UFPSCompetitivePlayerStatsComponent::ServerResetStats()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const FFPSCompetitivePlayerStatsRepState Old = StatsRep;
	StatsRep = FFPSCompetitivePlayerStatsRepState();
	BroadcastStatsIfChanged();
}

void UFPSCompetitivePlayerStatsComponent::ServerAddKill(int32 Count)
{
	if (!HasAuthorityOwner() || Count <= 0)
	{
		return;
	}

	StatsRep.Kills += Count;
	BroadcastStatsIfChanged();
}

void UFPSCompetitivePlayerStatsComponent::ServerAddDeath(int32 Count)
{
	if (!HasAuthorityOwner() || Count <= 0)
	{
		return;
	}

	StatsRep.Deaths += Count;
	BroadcastStatsIfChanged();
}

void UFPSCompetitivePlayerStatsComponent::ServerAddAssist(int32 Count)
{
	if (!HasAuthorityOwner() || Count <= 0)
	{
		return;
	}

	StatsRep.Assists += Count;
	BroadcastStatsIfChanged();
}

void UFPSCompetitivePlayerStatsComponent::ServerRegisterKilledBy(APlayerState* KillerPlayerState)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	StatsRep.LastKilledByPlayerState = KillerPlayerState;
	ServerAddDeath();
}

void UFPSCompetitivePlayerStatsComponent::BroadcastStatsIfChanged()
{
	if (ClientPreviousStatsRep.Kills != StatsRep.Kills || ClientPreviousStatsRep.Deaths != StatsRep.Deaths)
	{
		OnStatsChanged.Broadcast(ClientPreviousStatsRep.Kills, StatsRep.Kills, ClientPreviousStatsRep.Deaths, StatsRep.Deaths);
	}

	ClientPreviousStatsRep = StatsRep;
}

bool UFPSCompetitivePlayerStatsComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
