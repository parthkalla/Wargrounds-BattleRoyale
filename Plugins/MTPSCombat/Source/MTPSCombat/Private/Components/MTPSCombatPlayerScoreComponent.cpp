#include "Components/MTPSCombatPlayerScoreComponent.h"

#include "Net/UnrealNetwork.h"

UMTPSCombatPlayerScoreComponent::UMTPSCombatPlayerScoreComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMTPSCombatPlayerScoreComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMTPSCombatPlayerScoreComponent, Stats);
}

void UMTPSCombatPlayerScoreComponent::OnRep_Stats()
{
	OnPlayerStatsChanged.Broadcast(Stats);
}

void UMTPSCombatPlayerScoreComponent::ResetStats()
{
	if (AActor* OwnerActor = GetOwner())
	{
		if (!OwnerActor->HasAuthority())
		{
			return;
		}
	}

	Stats = FMTPSCombatPlayerMatchStats();
	OnPlayerStatsChanged.Broadcast(Stats);

	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

void UMTPSCombatPlayerScoreComponent::ServerAddKill(int32 ScoreDelta)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	Stats.Kills += 1;
	Stats.Score += ScoreDelta;
	OnPlayerStatsChanged.Broadcast(Stats);
	OwnerActor->ForceNetUpdate();
}

void UMTPSCombatPlayerScoreComponent::ServerAddDeath()
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	Stats.Deaths += 1;
	OnPlayerStatsChanged.Broadcast(Stats);
	OwnerActor->ForceNetUpdate();
}

void UMTPSCombatPlayerScoreComponent::ServerAddAssist(int32 ScoreDelta)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	Stats.Assists += 1;
	Stats.Score += ScoreDelta;
	OnPlayerStatsChanged.Broadcast(Stats);
	OwnerActor->ForceNetUpdate();
}

void UMTPSCombatPlayerScoreComponent::ServerAddScore(int32 ScoreDelta)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	Stats.Score += ScoreDelta;
	OnPlayerStatsChanged.Broadcast(Stats);
	OwnerActor->ForceNetUpdate();
}

