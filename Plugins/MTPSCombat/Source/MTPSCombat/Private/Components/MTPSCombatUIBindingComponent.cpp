#include "Components/MTPSCombatUIBindingComponent.h"

#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatPlayerScoreComponent.h"
#include "Components/MTPSCombatScoringComponent.h"
#include "Framework/MTPSCombatGameStateBase.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"

UMTPSCombatUIBindingComponent::UMTPSCombatUIBindingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMTPSCombatUIBindingComponent::BeginPlay()
{
	Super::BeginPlay();

	// Only useful for local UI (clients and listen server local player).
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			RefreshTimerHandle,
			this,
			&UMTPSCombatUIBindingComponent::HandleUIRefreshTick,
			FMath::Max(0.1f, UIRefreshIntervalSeconds),
			true);

		// Rebind loop: components may not exist immediately in some flows.
		World->GetTimerManager().SetTimer(
			RebindTimerHandle,
			this,
			&UMTPSCombatUIBindingComponent::TryBind,
			1.0f,
			true);
	}

	TryBind();
	RefreshNow();
}

void UMTPSCombatUIBindingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimerHandle);
		World->GetTimerManager().ClearTimer(RebindTimerHandle);
	}

	UnbindAll();

	Super::EndPlay(EndPlayReason);
}

UMTPSCombatScoringComponent* UMTPSCombatUIBindingComponent::ResolveScoring() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return nullptr;
	}

	if (AMTPSCombatGameStateBase* MGS = Cast<AMTPSCombatGameStateBase>(GS))
	{
		if (MGS->ScoringComponent)
		{
			return MGS->ScoringComponent;
		}
	}

	return GS->FindComponentByClass<UMTPSCombatScoringComponent>();
}

UMTPSCombatMatchComponent* UMTPSCombatUIBindingComponent::ResolveMatch() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return nullptr;
	}

	if (AMTPSCombatGameStateBase* MGS = Cast<AMTPSCombatGameStateBase>(GS))
	{
		if (MGS->MatchComponent)
		{
			return MGS->MatchComponent;
		}
	}

	return GS->FindComponentByClass<UMTPSCombatMatchComponent>();
}

APlayerState* UMTPSCombatUIBindingComponent::ResolveLocalPlayerState() const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	// Common case: attached to PlayerController.
	if (const APlayerController* PC = Cast<APlayerController>(OwnerActor))
	{
		return PC->PlayerState;
	}

	// Attached to Pawn.
	if (const APawn* Pawn = Cast<APawn>(OwnerActor))
	{
		return Pawn->GetPlayerState();
	}

	// Attached to something else: try first local player controller.
	if (const UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			return PC->PlayerState;
		}
	}

	return nullptr;
}

UMTPSCombatPlayerScoreComponent* UMTPSCombatUIBindingComponent::ResolveLocalPlayerScoreComponent() const
{
	APlayerState* PS = ResolveLocalPlayerState();
	if (!PS)
	{
		return nullptr;
	}

	return PS->FindComponentByClass<UMTPSCombatPlayerScoreComponent>();
}

void UMTPSCombatUIBindingComponent::UnbindAll()
{
	if (BoundScoring.IsValid())
	{
		BoundScoring->OnTeamStatsChanged.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleTeamsChanged);
		BoundScoring.Reset();
	}

	if (BoundMatch.IsValid())
	{
		BoundMatch->OnMatchPhaseChanged.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleMatchPhaseChanged);
		BoundMatch->OnMatchEnded.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleMatchEnded);
		BoundMatch.Reset();
	}

	if (BoundLocalScore.IsValid())
	{
		BoundLocalScore->OnPlayerStatsChanged.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleLocalStatsChanged);
		BoundLocalScore.Reset();
	}
}

void UMTPSCombatUIBindingComponent::TryBind()
{
	UMTPSCombatScoringComponent* Scoring = ResolveScoring();
	if (Scoring != BoundScoring.Get())
	{
		if (BoundScoring.IsValid())
		{
			BoundScoring->OnTeamStatsChanged.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleTeamsChanged);
		}
		BoundScoring = Scoring;
		if (Scoring)
		{
			Scoring->OnTeamStatsChanged.AddDynamic(this, &UMTPSCombatUIBindingComponent::HandleTeamsChanged);
		}
	}

	UMTPSCombatMatchComponent* Match = ResolveMatch();
	if (Match != BoundMatch.Get())
	{
		if (BoundMatch.IsValid())
		{
			BoundMatch->OnMatchPhaseChanged.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleMatchPhaseChanged);
			BoundMatch->OnMatchEnded.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleMatchEnded);
		}
		BoundMatch = Match;
		if (Match)
		{
			Match->OnMatchPhaseChanged.AddDynamic(this, &UMTPSCombatUIBindingComponent::HandleMatchPhaseChanged);
			Match->OnMatchEnded.AddDynamic(this, &UMTPSCombatUIBindingComponent::HandleMatchEnded);
		}
	}

	UMTPSCombatPlayerScoreComponent* LocalScore = ResolveLocalPlayerScoreComponent();
	if (LocalScore != BoundLocalScore.Get())
	{
		if (BoundLocalScore.IsValid())
		{
			BoundLocalScore->OnPlayerStatsChanged.RemoveDynamic(this, &UMTPSCombatUIBindingComponent::HandleLocalStatsChanged);
		}
		BoundLocalScore = LocalScore;
		if (LocalScore)
		{
			LocalScore->OnPlayerStatsChanged.AddDynamic(this, &UMTPSCombatUIBindingComponent::HandleLocalStatsChanged);
		}
	}
}

void UMTPSCombatUIBindingComponent::HandleUIRefreshTick()
{
	OnUIRefresh.Broadcast();
}

void UMTPSCombatUIBindingComponent::RefreshNow()
{
	// Push current values through events so UI can bind without custom logic.
	if (UMTPSCombatScoringComponent* Scoring = ResolveScoring())
	{
		HandleTeamsChanged(Scoring->GetTeamStats());
	}

	if (UMTPSCombatMatchComponent* Match = ResolveMatch())
	{
		HandleMatchPhaseChanged(Match->GetMatchPhase());
	}

	FMTPSCombatPlayerMatchStats Stats;
	if (GetLocalPlayerStats(Stats))
	{
		HandleLocalStatsChanged(Stats);
	}

	OnUIRefresh.Broadcast();
}

float UMTPSCombatUIBindingComponent::GetRemainingPreMatchSeconds() const
{
	if (UMTPSCombatMatchComponent* Match = ResolveMatch())
	{
		return Match->GetRemainingPreMatchSeconds();
	}
	return 0.0f;
}

float UMTPSCombatUIBindingComponent::GetRemainingMatchSeconds() const
{
	if (UMTPSCombatMatchComponent* Match = ResolveMatch())
	{
		return Match->GetRemainingMatchSeconds();
	}
	return 0.0f;
}

EMTPSCombatMatchPhase UMTPSCombatUIBindingComponent::GetMatchPhase() const
{
	if (UMTPSCombatMatchComponent* Match = ResolveMatch())
	{
		return Match->GetMatchPhase();
	}
	return EMTPSCombatMatchPhase::None;
}

bool UMTPSCombatUIBindingComponent::GetLocalPlayerStats(FMTPSCombatPlayerMatchStats& OutStats) const
{
	OutStats = FMTPSCombatPlayerMatchStats();
	if (UMTPSCombatPlayerScoreComponent* Score = ResolveLocalPlayerScoreComponent())
	{
		OutStats = Score->GetStats();
		return true;
	}
	return false;
}

const TArray<FMTPSCombatTeamMatchStats>& UMTPSCombatUIBindingComponent::GetTeamStats() const
{
	static const TArray<FMTPSCombatTeamMatchStats> Empty;
	if (UMTPSCombatScoringComponent* Scoring = ResolveScoring())
	{
		return Scoring->GetTeamStats();
	}
	return Empty;
}

void UMTPSCombatUIBindingComponent::HandleTeamsChanged(const TArray<FMTPSCombatTeamMatchStats>& Teams)
{
	OnTeamStatsChanged.Broadcast(Teams);
}

void UMTPSCombatUIBindingComponent::HandleLocalStatsChanged(const FMTPSCombatPlayerMatchStats& Stats)
{
	OnLocalPlayerStatsChanged.Broadcast(Stats);
}

void UMTPSCombatUIBindingComponent::HandleMatchPhaseChanged(EMTPSCombatMatchPhase Phase)
{
	OnMatchPhaseChanged.Broadcast(Phase);
}

void UMTPSCombatUIBindingComponent::HandleMatchEnded(const FMTPSCombatMatchResult& Result)
{
	OnMatchEnded.Broadcast(Result);
}

