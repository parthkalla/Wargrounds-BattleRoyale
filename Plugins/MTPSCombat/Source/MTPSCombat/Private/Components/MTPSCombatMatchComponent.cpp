#include "Components/MTPSCombatMatchComponent.h"

#include "Components/MTPSCombatScoringComponent.h"
#include "WinConditions/MTPSCombatWinConditionBase.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

static float MTPS_GetNowSecondsForMatch(const UActorComponent* Component)
{
	if (!Component)
	{
		return 0.0f;
	}

	const UWorld* World = Component->GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	// Server / standalone: store and sample the same world clock as MatchEndTimeSeconds / PreMatchEndTimeSeconds.
	if (World->GetNetMode() != NM_Client)
	{
		return World->GetTimeSeconds();
	}

	// Clients: approximate server world time so remaining = replicated end time - now stays correct.
	if (const AGameStateBase* GS = World->GetGameState())
	{
		return static_cast<float>(GS->GetServerWorldTimeSeconds());
	}

	return World->GetTimeSeconds();
}

UMTPSCombatMatchComponent::UMTPSCombatMatchComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMTPSCombatMatchComponent::BeginPlay()
{
	Super::BeginPlay();

	EnsureHUDCountdownReplicationTimer();

	// Polling roster checks only on the server while a match is active.
	if (HasAuthorityOwner() && RosterCheckIntervalSeconds > KINDA_SMALL_NUMBER)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				RosterCheckTimerHandle,
				this,
				&UMTPSCombatMatchComponent::HandleRosterCheckTick,
				RosterCheckIntervalSeconds,
				true);
		}
	}
}

void UMTPSCombatMatchComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PreMatchTimerHandle);
		World->GetTimerManager().ClearTimer(MatchTimerHandle);
		World->GetTimerManager().ClearTimer(RosterCheckTimerHandle);
		ClearHUDCountdownReplicationTimer();
	}

	Super::EndPlay(EndPlayReason);
}

void UMTPSCombatMatchComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UMTPSCombatMatchComponent, ReplicatedMatchState);
}

bool UMTPSCombatMatchComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}

void UMTPSCombatMatchComponent::EnsureHUDCountdownReplicationTimer()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (World->GetTimerManager().IsTimerActive(HUDCountdownReplicationTimerHandle))
	{
		return;
	}

	World->GetTimerManager().SetTimer(
		HUDCountdownReplicationTimerHandle,
		this,
		&UMTPSCombatMatchComponent::RefreshServerHUDCountdownInState,
		0.2f,
		true,
		0.05f);
}

void UMTPSCombatMatchComponent::ClearHUDCountdownReplicationTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HUDCountdownReplicationTimerHandle);
	}
	HUDCountdownReplicationTimerHandle.Invalidate();
}

void UMTPSCombatMatchComponent::RefreshServerHUDCountdownInState()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	float Sync = 0.0f;

	switch (ReplicatedMatchState.Phase)
	{
	case EMTPSCombatMatchPhase::PreMatch:
		if (ReplicatedMatchState.PreMatchEndTimeSeconds > KINDA_SMALL_NUMBER)
		{
			Sync = FMath::Max(0.0f, ReplicatedMatchState.PreMatchEndTimeSeconds - Now);
		}
		break;
	case EMTPSCombatMatchPhase::InMatch:
		if (ReplicatedMatchState.MatchEndTimeSeconds > KINDA_SMALL_NUMBER)
		{
			Sync = FMath::Max(0.0f, ReplicatedMatchState.MatchEndTimeSeconds - Now);
		}
		break;
	default:
		Sync = 0.0f;
		break;
	}

	if (!FMath::IsNearlyEqual(Sync, ReplicatedMatchState.SyncHUDCountdownSeconds, 0.02f))
	{
		ReplicatedMatchState.SyncHUDCountdownSeconds = Sync;
		if (AActor* OwnerActor = GetOwner())
		{
			OwnerActor->ForceNetUpdate();
		}
	}
}

UMTPSCombatScoringComponent* UMTPSCombatMatchComponent::GetScoringComponent() const
{
	if (AActor* OwnerActor = GetOwner())
	{
		return OwnerActor->FindComponentByClass<UMTPSCombatScoringComponent>();
	}
	return nullptr;
}

void UMTPSCombatMatchComponent::OnRep_ReplicatedMatchState()
{
	OnMatchPhaseChanged.Broadcast(ReplicatedMatchState.Phase);
}

void UMTPSCombatMatchComponent::SetMatchPhase(EMTPSCombatMatchPhase NewPhase)
{
	if (ReplicatedMatchState.Phase == NewPhase)
	{
		return;
	}

	ReplicatedMatchState.Phase = NewPhase;
	RefreshServerHUDCountdownInState();

	// OnRep won't run on authority; broadcast there too.
	OnMatchPhaseChanged.Broadcast(ReplicatedMatchState.Phase);
	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

float UMTPSCombatMatchComponent::GetRemainingPreMatchSeconds() const
{
	// Clients: use server-refreshed countdown (avoids GameState server clock skew / ordering issues).
	if (!HasAuthorityOwner())
	{
		if (ReplicatedMatchState.Phase == EMTPSCombatMatchPhase::PreMatch)
		{
			return FMath::Max(0.0f, ReplicatedMatchState.SyncHUDCountdownSeconds);
		}
		return 0.0f;
	}

	if (ReplicatedMatchState.PreMatchEndTimeSeconds <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}

	const float Now = MTPS_GetNowSecondsForMatch(this);
	return FMath::Max(0.0f, ReplicatedMatchState.PreMatchEndTimeSeconds - Now);
}

float UMTPSCombatMatchComponent::GetRemainingMatchSeconds() const
{
	if (!HasAuthorityOwner())
	{
		if (ReplicatedMatchState.Phase == EMTPSCombatMatchPhase::PreMatch || ReplicatedMatchState.Phase == EMTPSCombatMatchPhase::InMatch)
		{
			return FMath::Max(0.0f, ReplicatedMatchState.SyncHUDCountdownSeconds);
		}
		return 0.0f;
	}

	// Pre-match uses PreMatchEndTimeSeconds; MatchEndTimeSeconds stays 0, so without this branch HUD timers read 0 the whole countdown.
	if (ReplicatedMatchState.Phase == EMTPSCombatMatchPhase::PreMatch)
	{
		return GetRemainingPreMatchSeconds();
	}

	if (ReplicatedMatchState.Phase != EMTPSCombatMatchPhase::InMatch)
	{
		return 0.0f;
	}

	if (ReplicatedMatchState.MatchEndTimeSeconds <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}

	const float Now = MTPS_GetNowSecondsForMatch(this);
	return FMath::Max(0.0f, ReplicatedMatchState.MatchEndTimeSeconds - Now);
}

void UMTPSCombatMatchComponent::StartPreMatch(float PreMatchDurationSeconds)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ReplicatedMatchState.bMatchEnded = false;
	ReplicatedMatchState.MatchResult = FMTPSCombatMatchResult();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PreMatchTimerHandle);
		World->GetTimerManager().ClearTimer(MatchTimerHandle);

		const float Now = MTPS_GetNowSecondsForMatch(this);
		ReplicatedMatchState.PreMatchEndTimeSeconds = Now + FMath::Max(0.0f, PreMatchDurationSeconds);
		ReplicatedMatchState.MatchEndTimeSeconds = 0.0f;

		SetMatchPhase(EMTPSCombatMatchPhase::PreMatch);
		RefreshServerHUDCountdownInState();

		if (PreMatchDurationSeconds > KINDA_SMALL_NUMBER)
		{
			World->GetTimerManager().SetTimer(
				PreMatchTimerHandle,
				this,
				&UMTPSCombatMatchComponent::HandlePreMatchExpired,
				PreMatchDurationSeconds,
				false);
		}
		else
		{
			HandlePreMatchExpired();
		}
	}
}

void UMTPSCombatMatchComponent::StartMatch(float MatchDurationSeconds)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	EnsureWinConditionsLoaded();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PreMatchTimerHandle);
		World->GetTimerManager().ClearTimer(MatchTimerHandle);

		ReplicatedMatchState.PreMatchEndTimeSeconds = 0.0f;
		const float Now = MTPS_GetNowSecondsForMatch(this);
		ReplicatedMatchState.MatchEndTimeSeconds = Now + FMath::Max(0.0f, MatchDurationSeconds);

		SetMatchPhase(EMTPSCombatMatchPhase::InMatch);
		RefreshServerHUDCountdownInState();

		if (MatchDurationSeconds > KINDA_SMALL_NUMBER)
		{
			World->GetTimerManager().SetTimer(
				MatchTimerHandle,
				this,
				&UMTPSCombatMatchComponent::HandleMatchExpired,
				MatchDurationSeconds,
				false);
		}

		EvaluateWinConditions();
	}
}

void UMTPSCombatMatchComponent::HandlePreMatchExpired()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ReplicatedMatchState.PreMatchEndTimeSeconds = 0.0f;
	RefreshServerHUDCountdownInState();
	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

void UMTPSCombatMatchComponent::HandleMatchExpired()
{
	if (!HasAuthorityOwner() || ReplicatedMatchState.bMatchEnded)
	{
		return;
	}

	EnsureWinConditionsLoaded();

	// Let win conditions decide; if none decide, end as draw.
	EvaluateWinConditions();
	if (!ReplicatedMatchState.bMatchEnded)
	{
		FMTPSCombatMatchResult Result;
		Result.bHasWinner = false;
		Result.bDraw = true;
		Result.WinnerTeamId = 0;
		Result.Reason = FName(TEXT("Timeout_Draw"));
		EndMatch(Result);
	}
}

void UMTPSCombatMatchComponent::HandleRosterCheckTick()
{
	if (!HasAuthorityOwner() || ReplicatedMatchState.bMatchEnded)
	{
		return;
	}

	if (ReplicatedMatchState.Phase != EMTPSCombatMatchPhase::InMatch)
	{
		return;
	}

	EvaluateWinConditions();
}

void UMTPSCombatMatchComponent::EnsureWinConditionsLoaded()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (WinConditions.Num() > 0)
	{
		return;
	}

	for (const TSoftClassPtr<UMTPSCombatWinConditionBase>& SoftClass : WinConditionClassRefs)
	{
		if (SoftClass.IsNull())
		{
			continue;
		}

		UClass* Loaded = SoftClass.LoadSynchronous();
		if (!Loaded || !Loaded->IsChildOf(UMTPSCombatWinConditionBase::StaticClass()))
		{
			continue;
		}

		UMTPSCombatWinConditionBase* Condition = NewObject<UMTPSCombatWinConditionBase>(this, Loaded);
		if (Condition)
		{
			WinConditions.Add(Condition);
		}
	}
}

void UMTPSCombatMatchComponent::EvaluateWinConditions()
{
	if (!HasAuthorityOwner() || ReplicatedMatchState.bMatchEnded)
	{
		return;
	}

	if (ReplicatedMatchState.Phase != EMTPSCombatMatchPhase::InMatch)
	{
		return;
	}

	EnsureWinConditionsLoaded();
	UMTPSCombatScoringComponent* Scoring = GetScoringComponent();

	for (UMTPSCombatWinConditionBase* Condition : WinConditions)
	{
		if (!Condition || !Condition->bEnabled)
		{
			continue;
		}

		FMTPSCombatMatchResult OutResult;
		if (Condition->EvaluateCondition(this, Scoring, OutResult))
		{
			EndMatch(OutResult);
			return;
		}
	}
}

void UMTPSCombatMatchComponent::NotifyScoreChanged()
{
	EvaluateWinConditions();
}

void UMTPSCombatMatchComponent::EndMatch(const FMTPSCombatMatchResult& Result)
{
	if (!HasAuthorityOwner() || ReplicatedMatchState.bMatchEnded)
	{
		return;
	}

	ReplicatedMatchState.bMatchEnded = true;
	ReplicatedMatchState.MatchResult = Result;
	SetMatchPhase(EMTPSCombatMatchPhase::PostMatch);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PreMatchTimerHandle);
		World->GetTimerManager().ClearTimer(MatchTimerHandle);
	}

	OnMatchEnded.Broadcast(ReplicatedMatchState.MatchResult);

	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

