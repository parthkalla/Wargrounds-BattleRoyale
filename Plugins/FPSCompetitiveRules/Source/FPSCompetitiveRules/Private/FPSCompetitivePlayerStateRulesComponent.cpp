#include "FPSCompetitivePlayerStateRulesComponent.h"

#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UFPSCompetitivePlayerStateRulesComponent::UFPSCompetitivePlayerStateRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UFPSCompetitivePlayerStateRulesComponent::BeginPlay()
{
	Super::BeginPlay();

	ClientPreviousRulesRep = RulesRep;

	if (APlayerState* PS = Cast<APlayerState>(GetOwner()))
	{
		PS->SetNetUpdateFrequency(20.0f);
	}
}

void UFPSCompetitivePlayerStateRulesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UFPSCompetitivePlayerStateRulesComponent, RulesRep);
}

void UFPSCompetitivePlayerStateRulesComponent::OnRep_RulesRep()
{
	if (ClientPreviousRulesRep.Money != RulesRep.Money)
	{
		OnMoneyChanged.Broadcast(ClientPreviousRulesRep.Money, RulesRep.Money);
	}

	if (ClientPreviousRulesRep.Team != RulesRep.Team)
	{
		OnTeamChanged.Broadcast(ClientPreviousRulesRep.Team, RulesRep.Team);
	}

	ClientPreviousRulesRep = RulesRep;
}

void UFPSCompetitivePlayerStateRulesComponent::ServerSetTeam(EFPSCompetitiveTeam NewTeam)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const EFPSCompetitiveTeam Old = RulesRep.Team;
	if (Old == NewTeam)
	{
		return;
	}

	RulesRep.Team = NewTeam;
	OnTeamChanged.Broadcast(Old, NewTeam);
}

void UFPSCompetitivePlayerStateRulesComponent::ServerSetMoney(int32 NewMoney)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const int32 Old = RulesRep.Money;
	RulesRep.Money = FMath::Max(0, NewMoney);
	if (Old != RulesRep.Money)
	{
		OnMoneyChanged.Broadcast(Old, RulesRep.Money);
	}
}

void UFPSCompetitivePlayerStateRulesComponent::ServerAddMoney(int32 DeltaMoney)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ServerSetMoney(RulesRep.Money + DeltaMoney);
}

bool UFPSCompetitivePlayerStateRulesComponent::ServerTrySpendMoney(int32 Amount)
{
	if (!HasAuthorityOwner() || Amount < 0)
	{
		return false;
	}

	if (Amount == 0)
	{
		return true;
	}

	if (RulesRep.Money < Amount)
	{
		return false;
	}

	ServerSetMoney(RulesRep.Money - Amount);
	return true;
}

void UFPSCompetitivePlayerStateRulesComponent::ServerSetAliveThisRound(bool bAlive)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	RulesRep.bIsAliveThisRound = bAlive;
}

void UFPSCompetitivePlayerStateRulesComponent::ServerSetConsecutiveLosses(int32 Count)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	RulesRep.ConsecutiveRoundLosses = FMath::Max(0, Count);
}

void UFPSCompetitivePlayerStateRulesComponent::ServerIncrementConsecutiveLosses()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	++RulesRep.ConsecutiveRoundLosses;
}

void UFPSCompetitivePlayerStateRulesComponent::ServerResetConsecutiveLosses()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	RulesRep.ConsecutiveRoundLosses = 0;
}

int32 UFPSCompetitivePlayerStateRulesComponent::GetLossBonusMoneyForStreak() const
{
	if (LossBonusCurve.Num() <= 0)
	{
		return 0;
	}

	const int32 Idx = FMath::Clamp(RulesRep.ConsecutiveRoundLosses, 0, LossBonusCurve.Num() - 1);
	return LossBonusCurve[Idx];
}

bool UFPSCompetitivePlayerStateRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
