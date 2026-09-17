#include "Components/MTPSCombatRespawnFeedbackComponent.h"

#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"

UMTPSCombatRespawnFeedbackComponent::UMTPSCombatRespawnFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UMTPSCombatRespawnFeedbackComponent::NotifyRespawnCountdownFromServer(const float TotalSeconds)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	Client_BeginRespawnCountdown(TotalSeconds);
}

void UMTPSCombatRespawnFeedbackComponent::Client_BeginRespawnCountdown_Implementation(const float TotalSeconds)
{
	ClearCountdownTimers();

	ActiveTotalSeconds = FMath::Max(0.0f, TotalSeconds);
	ActiveRemainingSeconds = ActiveTotalSeconds;

	OnRespawnCountdown.Broadcast(ActiveRemainingSeconds, ActiveTotalSeconds);

	if (ActiveTotalSeconds <= KINDA_SMALL_NUMBER)
	{
		OnRespawnCountdownFinished.Broadcast();
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			CountdownSecondTimerHandle,
			this,
			&UMTPSCombatRespawnFeedbackComponent::HandleCountdownSecondTick,
			1.0f,
			true,
			1.0f);
	}
}

void UMTPSCombatRespawnFeedbackComponent::HandleCountdownSecondTick()
{
	ActiveRemainingSeconds = FMath::Max(0.0f, ActiveRemainingSeconds - 1.0f);
	OnRespawnCountdown.Broadcast(ActiveRemainingSeconds, ActiveTotalSeconds);

	if (ActiveRemainingSeconds <= KINDA_SMALL_NUMBER)
	{
		ClearCountdownTimers();
		OnRespawnCountdownFinished.Broadcast();
	}
}

void UMTPSCombatRespawnFeedbackComponent::ClearCountdownTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CountdownSecondTimerHandle);
	}
	CountdownSecondTimerHandle.Invalidate();
}

void UMTPSCombatRespawnFeedbackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearCountdownTimers();
	Super::EndPlay(EndPlayReason);
}
