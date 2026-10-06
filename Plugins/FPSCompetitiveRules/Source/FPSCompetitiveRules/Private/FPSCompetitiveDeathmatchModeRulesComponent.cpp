#include "FPSCompetitiveDeathmatchModeRulesComponent.h"

#include "FPSCompetitivePlayerStateRulesComponent.h"
#include "FPSCompetitivePlayerStatsComponent.h"
#include "FPSCompetitiveRulesHelpers.h"
#include "FPSCompetitiveRulesTeamMapping.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Internationalization/Text.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UFPSCompetitiveDeathmatchModeRulesComponent::UFPSCompetitiveDeathmatchModeRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UFPSCompetitiveDeathmatchModeRulesComponent::BeginPlay()
{
	Super::BeginPlay();

	ClientLastKnownPhase = DeathmatchRep.Phase;
	ClientLastTeamAScore = DeathmatchRep.TeamAScore;
	ClientLastTeamBScore = DeathmatchRep.TeamBScore;

	if (HasAuthorityOwner())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				PollTimerHandle,
				this,
				&UFPSCompetitiveDeathmatchModeRulesComponent::ServerPollTimers,
				0.25f,
				true);
		}
	}
}

void UFPSCompetitiveDeathmatchModeRulesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
		World->GetTimerManager().ClearTimer(PollTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UFPSCompetitiveDeathmatchModeRulesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UFPSCompetitiveDeathmatchModeRulesComponent, DeathmatchRep);
}

void UFPSCompetitiveDeathmatchModeRulesComponent::OnRep_DeathmatchRep()
{
	if (ClientLastKnownPhase != DeathmatchRep.Phase)
	{
		OnDeathmatchPhaseChanged.Broadcast(ClientLastKnownPhase, DeathmatchRep.Phase);
		ClientLastKnownPhase = DeathmatchRep.Phase;
	}

	if (ClientLastTeamAScore != DeathmatchRep.TeamAScore || ClientLastTeamBScore != DeathmatchRep.TeamBScore)
	{
		OnDeathmatchScoreChanged.Broadcast(
			ClientLastTeamAScore,
			DeathmatchRep.TeamAScore,
			ClientLastTeamBScore,
			DeathmatchRep.TeamBScore);
		ClientLastTeamAScore = DeathmatchRep.TeamAScore;
		ClientLastTeamBScore = DeathmatchRep.TeamBScore;
	}
}

float UFPSCompetitiveDeathmatchModeRulesComponent::GetPreMatchRemainingSeconds() const
{
	if (DeathmatchRep.Phase != EFPSCompetitiveDeathmatchPhase::PreMatch || DeathmatchRep.PreMatchEndTimeServerSeconds <= 0.0f)
	{
		return 0.0f;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	const float Now = FPSCompetitive_GetSyncedWorldTimeSeconds(World);
	return FMath::Max(0.0f, DeathmatchRep.PreMatchEndTimeServerSeconds - Now);
}

float UFPSCompetitiveDeathmatchModeRulesComponent::GetMatchRemainingSeconds() const
{
	if (DeathmatchRep.Phase != EFPSCompetitiveDeathmatchPhase::MatchLive || DeathmatchRep.MatchEndTimeServerSeconds <= 0.0f)
	{
		return 0.0f;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	const float Now = FPSCompetitive_GetSyncedWorldTimeSeconds(World);
	return FMath::Max(0.0f, DeathmatchRep.MatchEndTimeServerSeconds - Now);
}

FText UFPSCompetitiveDeathmatchModeRulesComponent::BindPreMatchTimerText() const
{
	return FormatSecondsAsTimerText(GetPreMatchRemainingSeconds());
}

FText UFPSCompetitiveDeathmatchModeRulesComponent::BindMatchTimerText() const
{
	return FormatSecondsAsTimerText(GetMatchRemainingSeconds());
}

FText UFPSCompetitiveDeathmatchModeRulesComponent::FormatSecondsAsTimerText(float Seconds)
{
	const int32 Total = FMath::Max(0, FMath::CeilToInt(Seconds));
	const int32 Minutes = Total / 60;
	const int32 Secs = Total % 60;
	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Minutes, Secs));
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerStartDeathmatch()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	DeathmatchRep.TeamAScore = 0;
	DeathmatchRep.TeamBScore = 0;
	DeathmatchRep.PreMatchEndTimeServerSeconds = 0.0f;
	DeathmatchRep.MatchEndTimeServerSeconds = 0.0f;

	if (PreMatchDurationSeconds > 0.0f)
	{
		ServerEnterPhase(EFPSCompetitiveDeathmatchPhase::PreMatch, PreMatchDurationSeconds);
	}
	else
	{
		ServerBeginMatchLive();
	}
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerResetDeathmatchToWaiting()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ClearPhaseTimers();
	DeathmatchRep.TeamAScore = 0;
	DeathmatchRep.TeamBScore = 0;
	DeathmatchRep.PreMatchEndTimeServerSeconds = 0.0f;
	DeathmatchRep.MatchEndTimeServerSeconds = 0.0f;
	ServerEnterPhase(EFPSCompetitiveDeathmatchPhase::WaitingToStart, 0.0f);
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerRegisterKill(
	APlayerState* VictimPlayerState,
	APlayerState* KillerPlayerState,
	const TArray<APlayerState*>& AssistPlayerStates)
{
	if (!HasAuthorityOwner() || DeathmatchRep.Phase != EFPSCompetitiveDeathmatchPhase::MatchLive)
	{
		return;
	}

	if (!VictimPlayerState)
	{
		return;
	}

	if (UFPSCompetitivePlayerStatsComponent* VictimStats = VictimPlayerState->FindComponentByClass<UFPSCompetitivePlayerStatsComponent>())
	{
		VictimStats->ServerRegisterKilledBy(KillerPlayerState);
	}

	EFPSCompetitiveTeam KillerTeam = EFPSCompetitiveTeam::None;
	if (KillerPlayerState)
	{
		if (const UFPSCompetitivePlayerStateRulesComponent* KillerRules =
				KillerPlayerState->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>())
		{
			KillerTeam = KillerRules->GetTeam();
		}

		if (UFPSCompetitivePlayerStatsComponent* KillerStats = KillerPlayerState->FindComponentByClass<UFPSCompetitivePlayerStatsComponent>())
		{
			KillerStats->ServerAddKill();
		}

		EFPSCompetitiveTeam VictimTeam = EFPSCompetitiveTeam::None;
		if (const UFPSCompetitivePlayerStateRulesComponent* VictimRules =
				VictimPlayerState->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>())
		{
			VictimTeam = VictimRules->GetTeam();
		}

		if (KillerTeam != EFPSCompetitiveTeam::None && VictimTeam != EFPSCompetitiveTeam::None && KillerTeam != VictimTeam)
		{
			ServerAddTeamScore(KillerTeam, 1);
		}
	}

	TSet<APlayerState*> CreditedAssists;
	for (APlayerState* Assister : AssistPlayerStates)
	{
		if (!Assister || Assister == KillerPlayerState || Assister == VictimPlayerState || CreditedAssists.Contains(Assister))
		{
			continue;
		}

		if (UFPSCompetitivePlayerStatsComponent* AssistStats = Assister->FindComponentByClass<UFPSCompetitivePlayerStatsComponent>())
		{
			AssistStats->ServerAddAssist();
			CreditedAssists.Add(Assister);
		}
	}
}

EFPSCompetitiveTeam UFPSCompetitiveDeathmatchModeRulesComponent::ServerPickBalancedTeamForNewPlayer() const
{
	const int32 CountA = GetTeamPlayerCount(EFPSCompetitiveTeam::Terrorists);
	const int32 CountB = GetTeamPlayerCount(EFPSCompetitiveTeam::CounterTerrorists);

	if (CountA < PlayersPerTeam && CountB < PlayersPerTeam)
	{
		if (CountA < CountB)
		{
			return EFPSCompetitiveTeam::Terrorists;
		}
		if (CountB < CountA)
		{
			return EFPSCompetitiveTeam::CounterTerrorists;
		}
		return FMath::RandBool() ? EFPSCompetitiveTeam::Terrorists : EFPSCompetitiveTeam::CounterTerrorists;
	}

	if (CountA < PlayersPerTeam)
	{
		return EFPSCompetitiveTeam::Terrorists;
	}
	if (CountB < PlayersPerTeam)
	{
		return EFPSCompetitiveTeam::CounterTerrorists;
	}

	return EFPSCompetitiveTeam::None;
}

int32 UFPSCompetitiveDeathmatchModeRulesComponent::GetTeamPlayerCount(EFPSCompetitiveTeam Team) const
{
	const AGameStateBase* GS = Cast<AGameStateBase>(GetOwner());
	if (!GS || Team == EFPSCompetitiveTeam::None)
	{
		return 0;
	}

	int32 Count = 0;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!PS)
		{
			continue;
		}

		const UFPSCompetitivePlayerStateRulesComponent* Rules = PS->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>();
		if (Rules && Rules->GetTeam() == Team)
		{
			++Count;
		}
	}

	return Count;
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerPollTimers()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();

	if (DeathmatchRep.Phase == EFPSCompetitiveDeathmatchPhase::PreMatch
		&& DeathmatchRep.PreMatchEndTimeServerSeconds > 0.0f
		&& Now >= DeathmatchRep.PreMatchEndTimeServerSeconds)
	{
		ServerHandlePreMatchFinished();
	}
	else if (DeathmatchRep.Phase == EFPSCompetitiveDeathmatchPhase::MatchLive
		&& DeathmatchRep.MatchEndTimeServerSeconds > 0.0f
		&& Now >= DeathmatchRep.MatchEndTimeServerSeconds)
	{
		ServerHandleMatchTimeFinished();
	}
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerEnterPhase(
	EFPSCompetitiveDeathmatchPhase NewPhase,
	float OptionalTimedPhaseSeconds)
{
	const EFPSCompetitiveDeathmatchPhase OldPhase = DeathmatchRep.Phase;
	DeathmatchRep.Phase = NewPhase;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);

		if (OptionalTimedPhaseSeconds > 0.0f)
		{
			const float EndTime = World->GetTimeSeconds() + OptionalTimedPhaseSeconds;
			if (NewPhase == EFPSCompetitiveDeathmatchPhase::PreMatch)
			{
				DeathmatchRep.PreMatchEndTimeServerSeconds = EndTime;
				DeathmatchRep.MatchEndTimeServerSeconds = 0.0f;
			}
			else if (NewPhase == EFPSCompetitiveDeathmatchPhase::MatchLive)
			{
				DeathmatchRep.MatchEndTimeServerSeconds = EndTime;
				DeathmatchRep.PreMatchEndTimeServerSeconds = 0.0f;
			}
		}
		else
		{
			DeathmatchRep.PreMatchEndTimeServerSeconds = 0.0f;
			DeathmatchRep.MatchEndTimeServerSeconds = 0.0f;
		}
	}

	if (OldPhase != NewPhase)
	{
		OnDeathmatchPhaseChanged.Broadcast(OldPhase, NewPhase);
		ClientLastKnownPhase = NewPhase;
	}
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerBeginMatchLive()
{
	ClearPhaseTimers();

	if (AGameStateBase* GS = Cast<AGameStateBase>(GetOwner()))
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (UFPSCompetitivePlayerStatsComponent* Stats = PS ? PS->FindComponentByClass<UFPSCompetitivePlayerStatsComponent>() : nullptr)
			{
				Stats->ServerResetStats();
			}
		}
	}

	ServerEnterPhase(EFPSCompetitiveDeathmatchPhase::MatchLive, MatchDurationSeconds);
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerHandlePreMatchFinished()
{
	ServerBeginMatchLive();
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerHandleMatchTimeFinished()
{
	ClearPhaseTimers();
	ServerEnterPhase(EFPSCompetitiveDeathmatchPhase::MatchEnded, 0.0f);
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerAddTeamScore(EFPSCompetitiveTeam ScoringTeam, int32 Delta)
{
	if (Delta <= 0)
	{
		return;
	}

	const int32 OldA = DeathmatchRep.TeamAScore;
	const int32 OldB = DeathmatchRep.TeamBScore;

	if (FPSCompetitive_IsTeamAScore(ScoringTeam))
	{
		DeathmatchRep.TeamAScore += Delta;
	}
	else if (FPSCompetitive_IsTeamBScore(ScoringTeam))
	{
		DeathmatchRep.TeamBScore += Delta;
	}
	else
	{
		return;
	}

	OnDeathmatchScoreChanged.Broadcast(OldA, DeathmatchRep.TeamAScore, OldB, DeathmatchRep.TeamBScore);
	ClientLastTeamAScore = DeathmatchRep.TeamAScore;
	ClientLastTeamBScore = DeathmatchRep.TeamBScore;

	ServerCheckScoreLimitWin();
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ServerCheckScoreLimitWin()
{
	if (!bEndMatchOnScoreLimit || ScoreLimitToWin <= 0 || DeathmatchRep.Phase != EFPSCompetitiveDeathmatchPhase::MatchLive)
	{
		return;
	}

	if (DeathmatchRep.TeamAScore >= ScoreLimitToWin || DeathmatchRep.TeamBScore >= ScoreLimitToWin)
	{
		ClearPhaseTimers();
		ServerEnterPhase(EFPSCompetitiveDeathmatchPhase::MatchEnded, 0.0f);
	}
}

void UFPSCompetitiveDeathmatchModeRulesComponent::ClearPhaseTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	}
}

bool UFPSCompetitiveDeathmatchModeRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
