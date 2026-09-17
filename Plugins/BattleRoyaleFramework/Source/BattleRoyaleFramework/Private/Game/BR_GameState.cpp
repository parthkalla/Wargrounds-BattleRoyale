#include "Game/BR_GameState.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Components/Match/BR_MatchTimerComponent.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Components/World/BR_ZoneManagerComponent.h"
#include "Net/UnrealNetwork.h"

ABR_GameState::ABR_GameState()
{
	MatchFlowComponent = CreateDefaultSubobject<UBR_MatchFlowComponent>(TEXT("MatchFlowComponent"));
	MatchTimerComponent = CreateDefaultSubobject<UBR_MatchTimerComponent>(TEXT("MatchTimerComponent"));
	TeamManagerComponent = CreateDefaultSubobject<UBR_TeamManagerComponent>(TEXT("TeamManagerComponent"));
	ZoneManagerComponent = CreateDefaultSubobject<UBR_ZoneManagerComponent>(TEXT("ZoneManagerComponent"));
}

void ABR_GameState::MulticastKillFeed_Implementation(FBR_KillEvent KillEvent)
{
	OnKillFeed.Broadcast(KillEvent);
}

void ABR_GameState::OnRep_AlivePlayerCount()
{
}

void ABR_GameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_GameState, AlivePlayerCount);
	DOREPLIFETIME(ABR_GameState, TeamSize);
	DOREPLIFETIME(ABR_GameState, GameModeType);
}
