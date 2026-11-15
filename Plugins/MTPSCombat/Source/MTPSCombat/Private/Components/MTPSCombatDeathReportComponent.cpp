#include "Components/MTPSCombatDeathReportComponent.h"

#include "Components/MTPSCombatRespawnFeedbackComponent.h"
#include "Components/MTPSCombatScoringComponent.h"

#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"

UMTPSCombatDeathReportComponent::UMTPSCombatDeathReportComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMTPSCombatDeathReportComponent::ReportDeath(
	AActor* KillerActor,
	AController* KillInstigator,
	FName WeaponId,
	FName DamageTypeId,
	bool bHeadshot,
	const TArray<AActor*>& Assistants)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	Server_ReportDeath(KillerActor, KillInstigator, WeaponId, DamageTypeId, bHeadshot, Assistants);
}

void UMTPSCombatDeathReportComponent::Server_ReportDeath_Implementation(
	AActor* KillerActor,
	AController* KillInstigator,
	FName WeaponId,
	FName DamageTypeId,
	bool bHeadshot,
	const TArray<AActor*>& Assistants)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return;
	}

	UMTPSCombatScoringComponent* Scoring = GS->FindComponentByClass<UMTPSCombatScoringComponent>();
	if (Scoring)
	{
		FMTPSCombatKillEvent Event;
		BuildKillEvent(Event, KillerActor, KillInstigator, WeaponId, DamageTypeId, bHeadshot, Assistants);
		Scoring->RegisterKill(Event);
	}

	if (!bEnableAutoRespawn)
	{
		return;
	}

	APawn* VictimPawn = Cast<APawn>(GetOwner());
	if (!VictimPawn)
	{
		return;
	}

	// Death BPs often unpossess before ReportDeath; PlayerState still resolves the owning PC.
	APlayerController* PC = Cast<APlayerController>(VictimPawn->GetController());
	if (!PC)
	{
		if (APlayerState* VictimPS = VictimPawn->GetPlayerState())
		{
			PC = VictimPS->GetPlayerController();
		}
	}
	if (!PC)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(PendingRespawnTimerHandle);

	const float Delay = FMath::Max(0.0f, RespawnDelaySeconds);

	if (UMTPSCombatRespawnFeedbackComponent* Feedback = PC->FindComponentByClass<UMTPSCombatRespawnFeedbackComponent>())
	{
		Feedback->NotifyRespawnCountdownFromServer(Delay);
	}

	AGameModeBase* GameMode = World->GetAuthGameMode();
	if (!GameMode)
	{
		return;
	}

	TWeakObjectPtr<APlayerController> WeakPC(PC);
	TWeakObjectPtr<AGameModeBase> WeakGM(GameMode);

	World->GetTimerManager().SetTimer(
		PendingRespawnTimerHandle,
		FTimerDelegate::CreateWeakLambda(
			GameMode,
			[WeakPC, WeakGM]()
			{
				if (!WeakPC.IsValid() || !WeakGM.IsValid())
				{
					return;
				}
				WeakGM->RestartPlayer(WeakPC.Get());
			}),
		Delay,
		false);
}

void UMTPSCombatDeathReportComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PendingRespawnTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

APlayerState* UMTPSCombatDeathReportComponent::ResolvePlayerStateFromActor(const AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}

	if (const APlayerState* AsPS = Cast<APlayerState>(Actor))
	{
		return const_cast<APlayerState*>(AsPS);
	}

	if (const AController* AsController = Cast<AController>(Actor))
	{
		return AsController->PlayerState;
	}

	if (const APawn* AsPawn = Cast<APawn>(Actor))
	{
		return AsPawn->GetPlayerState();
	}

	return nullptr;
}

void UMTPSCombatDeathReportComponent::BuildKillEvent(
	FMTPSCombatKillEvent& OutEvent,
	AActor* KillerActor,
	AController* KillInstigator,
	FName WeaponId,
	FName DamageTypeId,
	bool bHeadshot,
	const TArray<AActor*>& Assistants) const
{
	OutEvent = FMTPSCombatKillEvent();

	AActor* OwnerActor = GetOwner();
	OutEvent.Victim = OwnerActor ? ResolvePlayerStateFromActor(OwnerActor) : nullptr;

	OutEvent.Killer = ResolvePlayerStateFromActor(KillerActor);
	OutEvent.KillInstigator = KillInstigator;

	if (!OutEvent.KillInstigator && KillerActor)
	{
		if (const APawn* KillerPawn = Cast<APawn>(KillerActor))
		{
			OutEvent.KillInstigator = KillerPawn->GetController();
		}
		else
		{
			OutEvent.KillInstigator = KillerActor->GetInstigatorController();
		}
	}

	OutEvent.WeaponId = WeaponId;
	OutEvent.DamageTypeId = DamageTypeId;
	OutEvent.bHeadshot = bHeadshot;

	for (AActor* AssistActor : Assistants)
	{
		APlayerState* AssistPS = ResolvePlayerStateFromActor(AssistActor);
		if (!AssistPS)
		{
			continue;
		}

		FMTPSCombatAssistCredit Credit;
		Credit.Assistant = AssistPS;
		Credit.Weight = 1.0f;
		OutEvent.Assists.Add(Credit);
	}
}

