#include "FPSCompetitiveModeRulesComponent.h"

#include "FPSCompetitiveBombRulesComponent.h"
#include "FPSCompetitivePlayerStateRulesComponent.h"
#include "FPSCompetitiveRulesHelpers.h"
#include "FPSCompetitiveTeamRulesComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UFPSCompetitiveModeRulesComponent::UFPSCompetitiveModeRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UFPSCompetitiveModeRulesComponent::BeginPlay()
{
	Super::BeginPlay();

	ClientLastKnownMatchPhase = ModeRep.Phase;

	if (HasAuthorityOwner())
	{
		if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
		{
			Bomb->OnBombPhaseChanged.AddDynamic(this, &UFPSCompetitiveModeRulesComponent::HandleBombPhaseChanged);
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				PollTimerHandle,
				this,
				&UFPSCompetitiveModeRulesComponent::ServerPollRoundAndBombClock,
				0.25f,
				true);
		}
	}
}

void UFPSCompetitiveModeRulesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
		World->GetTimerManager().ClearTimer(PollTimerHandle);
	}

	if (HasAuthorityOwner())
	{
		if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
		{
			Bomb->OnBombPhaseChanged.RemoveDynamic(this, &UFPSCompetitiveModeRulesComponent::HandleBombPhaseChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UFPSCompetitiveModeRulesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UFPSCompetitiveModeRulesComponent, ModeRep);
}

void UFPSCompetitiveModeRulesComponent::OnRep_ModeRep()
{
	if (ClientLastKnownMatchPhase != ModeRep.Phase)
	{
		OnMatchPhaseChanged.Broadcast(ClientLastKnownMatchPhase, ModeRep.Phase);
		ClientLastKnownMatchPhase = ModeRep.Phase;
	}
}

float UFPSCompetitiveModeRulesComponent::GetRemainingPhaseSeconds() const
{
	if (ModeRep.PhaseEndTimeServerSeconds <= 0.0f)
	{
		return 0.0f;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	const float Now = FPSCompetitive_GetSyncedWorldTimeSeconds(World);
	return FMath::Max(0.0f, ModeRep.PhaseEndTimeServerSeconds - Now);
}

void UFPSCompetitiveModeRulesComponent::ServerStartMatch()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	}

	ModeRep.ScoreCounterTerrorists = 0;
	ModeRep.ScoreTerrorists = 0;
	ModeRep.CompletedRounds = 0;
	ModeRep.CurrentRoundIndex = 1;
	ModeRep.PhaseEndTimeServerSeconds = 0.0f;
	bServerHalfTimeAlreadyHandled = false;

	if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
	{
		Bomb->ServerResetBombForNewRound();
	}

	ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::FreezeTime, FreezeTimeSeconds);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PhaseTimerHandle,
			this,
			&UFPSCompetitiveModeRulesComponent::ServerBeginRoundLive,
			FreezeTimeSeconds,
			false);
	}

	OnCompetitiveRoundStarting(ModeRep.CurrentRoundIndex);
}

void UFPSCompetitiveModeRulesComponent::ServerResetMatchToWaiting()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	}

	ModeRep = FFPSCompetitiveModeRepState();
	ModeRep.Phase = EFPSCompetitiveMatchPhase::WaitingToStart;
	bServerHalfTimeAlreadyHandled = false;

	if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
	{
		Bomb->ServerResetBombForNewRound();
	}
}

void UFPSCompetitiveModeRulesComponent::ServerNotifyRoundWinner(EFPSCompetitiveTeam WinningTeam, EFPSCompetitiveRoundEndReason Reason)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (ModeRep.Phase != EFPSCompetitiveMatchPhase::RoundLive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	}

	if (WinningTeam == EFPSCompetitiveTeam::CounterTerrorists)
	{
		ModeRep.ScoreCounterTerrorists++;
	}
	else if (WinningTeam == EFPSCompetitiveTeam::Terrorists)
	{
		ModeRep.ScoreTerrorists++;
	}

	ModeRep.CompletedRounds++;

	const bool bSwapHint = (!bServerHalfTimeAlreadyHandled && ModeRep.CompletedRounds == FirstHalfRoundCount);

	if (bApplyDefaultEconomyOnRoundEnd && WinningTeam != EFPSCompetitiveTeam::None)
	{
		ServerApplyDefaultRoundEndEconomy(WinningTeam);
	}

	OnCompetitiveRoundEnded(ModeRep.CompletedRounds, WinningTeam, Reason);
	OnRoundEnded.Broadcast(ModeRep.CompletedRounds, WinningTeam, Reason, bSwapHint);

	if (ModeRep.ScoreCounterTerrorists >= RoundsToWinMatch || ModeRep.ScoreTerrorists >= RoundsToWinMatch)
	{
		ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::MatchEnded, 0.0f);
		return;
	}

	if (!bServerHalfTimeAlreadyHandled && ModeRep.CompletedRounds == FirstHalfRoundCount)
	{
		bServerHalfTimeAlreadyHandled = true;
		ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::HalfTime, HalfTimePauseSeconds);

		if (UWorld* W = GetWorld())
		{
			W->GetTimerManager().SetTimer(
				PhaseTimerHandle,
				this,
				&UFPSCompetitiveModeRulesComponent::ServerHandleHalfTimeFinished,
				HalfTimePauseSeconds,
				false);
		}

		return;
	}

	ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::RoundDecided, RoundDecidedPauseSeconds);

	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().SetTimer(
			PhaseTimerHandle,
			this,
			&UFPSCompetitiveModeRulesComponent::ServerHandleRoundDecidedPauseFinished,
			RoundDecidedPauseSeconds,
			false);
	}
}

void UFPSCompetitiveModeRulesComponent::ServerRunHalfTimeSideSwap()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (AGameStateBase* GS = Cast<AGameStateBase>(GetOwner()))
	{
		if (UFPSCompetitiveTeamRulesComponent* Team = GS->FindComponentByClass<UFPSCompetitiveTeamRulesComponent>())
		{
			Team->ServerSwapAllPlayerTeams();
		}
	}
}

void UFPSCompetitiveModeRulesComponent::ServerApplyDefaultRoundEndEconomy(EFPSCompetitiveTeam WinningTeam)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	AGameStateBase* GS = Cast<AGameStateBase>(GetOwner());
	if (!GS)
	{
		return;
	}

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!PS)
		{
			continue;
		}

		UFPSCompetitivePlayerStateRulesComponent* Rules = PS->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>();
		if (!Rules)
		{
			continue;
		}

		const EFPSCompetitiveTeam T = Rules->GetTeam();
		if (T == EFPSCompetitiveTeam::None)
		{
			continue;
		}

		if (T == WinningTeam)
		{
			Rules->ServerResetConsecutiveLosses();
			Rules->ServerAddMoney(RoundWinMoney);
		}
		else
		{
			Rules->ServerIncrementConsecutiveLosses();
			int32 LossPay = Rules->GetLossBonusMoneyForStreak();
			if (LossPay <= 0)
			{
				LossPay = RoundLossMoneyFlat;
			}

			Rules->ServerAddMoney(LossPay);
		}
	}
}

UFPSCompetitiveBombRulesComponent* UFPSCompetitiveModeRulesComponent::FindBombRulesComponent() const
{
	if (AGameStateBase* GS = Cast<AGameStateBase>(GetOwner()))
	{
		return GS->FindComponentByClass<UFPSCompetitiveBombRulesComponent>();
	}

	return nullptr;
}

void UFPSCompetitiveModeRulesComponent::HandleBombPhaseChanged(EFPSCompetitiveBombPhase OldPhase, EFPSCompetitiveBombPhase NewPhase)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (ModeRep.Phase != EFPSCompetitiveMatchPhase::RoundLive)
	{
		return;
	}

	if (NewPhase == EFPSCompetitiveBombPhase::Detonated)
	{
		ServerNotifyRoundWinner(EFPSCompetitiveTeam::Terrorists, EFPSCompetitiveRoundEndReason::BombDetonated);
	}
	else if (NewPhase == EFPSCompetitiveBombPhase::Defused)
	{
		ServerNotifyRoundWinner(EFPSCompetitiveTeam::CounterTerrorists, EFPSCompetitiveRoundEndReason::BombDefused);
	}
}

void UFPSCompetitiveModeRulesComponent::ServerPollRoundAndBombClock()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (ModeRep.Phase != EFPSCompetitiveMatchPhase::RoundLive)
	{
		return;
	}

	UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent();
	if (!Bomb)
	{
		return;
	}

	if (Bomb->GetBombPhase() == EFPSCompetitiveBombPhase::Planted)
	{
		if (Bomb->GetRemainingFuseSeconds() <= 0.0f)
		{
			Bomb->ServerMarkDetonated();
		}
		else if (Bomb->HasActiveDefuseTimer() && Bomb->GetRemainingDefuseSeconds() <= KINDA_SMALL_NUMBER)
		{
			Bomb->ServerMarkDefused(nullptr);
		}
	}
}

void UFPSCompetitiveModeRulesComponent::ClearPhaseTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	}
}

bool UFPSCompetitiveModeRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}

void UFPSCompetitiveModeRulesComponent::ServerEnterMatchPhase(EFPSCompetitiveMatchPhase NewPhase, float OptionalTimedPhaseSeconds)
{
	const EFPSCompetitiveMatchPhase Old = ModeRep.Phase;
	ModeRep.Phase = NewPhase;

	if (UWorld* World = GetWorld())
	{
		if (OptionalTimedPhaseSeconds > KINDA_SMALL_NUMBER)
		{
			ModeRep.PhaseEndTimeServerSeconds = World->GetTimeSeconds() + OptionalTimedPhaseSeconds;
		}
		else
		{
			ModeRep.PhaseEndTimeServerSeconds = 0.0f;
		}
	}

	if (Old != NewPhase)
	{
		OnMatchPhaseChanged.Broadcast(Old, NewPhase);
		ClientLastKnownMatchPhase = NewPhase;
	}
}

void UFPSCompetitiveModeRulesComponent::ServerBeginRoundLive()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::RoundLive, RoundTimeSeconds);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PhaseTimerHandle,
			this,
			&UFPSCompetitiveModeRulesComponent::ServerHandleRoundTimerExpired,
			RoundTimeSeconds,
			false);
	}
}

void UFPSCompetitiveModeRulesComponent::ServerHandleRoundTimerExpired()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (ModeRep.Phase != EFPSCompetitiveMatchPhase::RoundLive)
	{
		return;
	}

	if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
	{
		if (Bomb->GetBombPhase() == EFPSCompetitiveBombPhase::Planted)
		{
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					PhaseTimerHandle,
					this,
					&UFPSCompetitiveModeRulesComponent::ServerHandleRoundTimerExpired,
					1.0f,
					false);
			}

			return;
		}
	}

	ServerNotifyRoundWinner(EFPSCompetitiveTeam::CounterTerrorists, EFPSCompetitiveRoundEndReason::TimeExpired);
}

void UFPSCompetitiveModeRulesComponent::ServerHandleRoundDecidedPauseFinished()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ModeRep.CurrentRoundIndex = ModeRep.CompletedRounds + 1;

	if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
	{
		Bomb->ServerResetBombForNewRound();
	}

	ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::FreezeTime, FreezeTimeSeconds);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PhaseTimerHandle,
			this,
			&UFPSCompetitiveModeRulesComponent::ServerBeginRoundLive,
			FreezeTimeSeconds,
			false);
	}

	OnCompetitiveRoundStarting(ModeRep.CurrentRoundIndex);
}

void UFPSCompetitiveModeRulesComponent::ServerHandleHalfTimeFinished()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	if (bAutoSwapTeamsOnHalfTime)
	{
		ServerRunHalfTimeSideSwap();
	}

	ModeRep.CurrentRoundIndex = ModeRep.CompletedRounds + 1;

	if (UFPSCompetitiveBombRulesComponent* Bomb = FindBombRulesComponent())
	{
		Bomb->ServerResetBombForNewRound();
	}

	ServerEnterMatchPhase(EFPSCompetitiveMatchPhase::FreezeTime, FreezeTimeSeconds);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PhaseTimerHandle,
			this,
			&UFPSCompetitiveModeRulesComponent::ServerBeginRoundLive,
			FreezeTimeSeconds,
			false);
	}

	OnCompetitiveRoundStarting(ModeRep.CurrentRoundIndex);
}

void UFPSCompetitiveModeRulesComponent::OnCompetitiveRoundStarting_Implementation(int32 ActiveRoundNumber)
{
}

void UFPSCompetitiveModeRulesComponent::OnCompetitiveRoundEnded_Implementation(int32 CompletedRoundsAfterThis, EFPSCompetitiveTeam WinningTeam, EFPSCompetitiveRoundEndReason Reason)
{
}
