#include "Components/Match/BR_MatchTimerComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

UBR_MatchTimerComponent::UBR_MatchTimerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_MatchTimerComponent::StartLobbyTimer(float DurationSeconds)
{
	if (!IsServer())
	{
		return;
	}
	LobbyEndServerTime = GetServerTime() + FMath::Max(0.0f, DurationSeconds);
	OnTimersUpdated.Broadcast(GetLobbyTimeRemaining(), GetMatchTimeRemaining());
}

void UBR_MatchTimerComponent::StartMatchTimer(float DurationSeconds)
{
	if (!IsServer())
	{
		return;
	}
	MatchEndServerTime = GetServerTime() + FMath::Max(0.0f, DurationSeconds);
	OnTimersUpdated.Broadcast(GetLobbyTimeRemaining(), GetMatchTimeRemaining());
}

void UBR_MatchTimerComponent::ClearTimers()
{
	if (!IsServer())
	{
		return;
	}
	LobbyEndServerTime = 0.0f;
	MatchEndServerTime = 0.0f;
	OnTimersUpdated.Broadcast(0.0f, 0.0f);
}

float UBR_MatchTimerComponent::GetLobbyTimeRemaining() const
{
	if (LobbyEndServerTime <= 0.0f)
	{
		return 0.0f;
	}
	return FMath::Max(0.0f, LobbyEndServerTime - GetServerTime());
}

float UBR_MatchTimerComponent::GetMatchTimeRemaining() const
{
	if (MatchEndServerTime <= 0.0f)
	{
		return 0.0f;
	}
	return FMath::Max(0.0f, MatchEndServerTime - GetServerTime());
}

void UBR_MatchTimerComponent::OnRep_LobbyEndTime()
{
	OnTimersUpdated.Broadcast(GetLobbyTimeRemaining(), GetMatchTimeRemaining());
}

void UBR_MatchTimerComponent::OnRep_MatchEndTime()
{
	OnTimersUpdated.Broadcast(GetLobbyTimeRemaining(), GetMatchTimeRemaining());
}

float UBR_MatchTimerComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}
	if (const AGameStateBase* GS = World->GetGameState())
	{
		return static_cast<float>(GS->GetServerWorldTimeSeconds());
	}
	return World->GetTimeSeconds();
}

void UBR_MatchTimerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_MatchTimerComponent, LobbyEndServerTime);
	DOREPLIFETIME(UBR_MatchTimerComponent, MatchEndServerTime);
}

// Note: parameter name OutLifetimeProps is fine; DOREPLIFETIME uses OutLifetimeProps from signature.
