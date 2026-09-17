#include "Components/MTPSCombatScoringComponent.h"

#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatPlayerScoreComponent.h"
#include "Interfaces/MTPSCombatTeamInterface.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UMTPSCombatScoringComponent::UMTPSCombatScoringComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMTPSCombatScoringComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UMTPSCombatScoringComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMTPSCombatScoringComponent, ReplicatedTeams);
}

bool UMTPSCombatScoringComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}

void UMTPSCombatScoringComponent::OnRep_Teams()
{
	OnTeamStatsChanged.Broadcast(ReplicatedTeams);
}

FMTPSCombatTeamMatchStats& UMTPSCombatScoringComponent::FindOrAddTeam(uint8 TeamId)
{
	for (FMTPSCombatTeamMatchStats& Team : ReplicatedTeams)
	{
		if (Team.TeamId == TeamId)
		{
			return Team;
		}
	}

	FMTPSCombatTeamMatchStats NewTeam;
	NewTeam.TeamId = TeamId;
	ReplicatedTeams.Add(NewTeam);
	return ReplicatedTeams.Last();
}

UMTPSCombatPlayerScoreComponent* UMTPSCombatScoringComponent::FindOrCreatePlayerScoreComponent(APlayerState* PlayerState) const
{
	if (!PlayerState)
	{
		return nullptr;
	}

	UMTPSCombatPlayerScoreComponent* Existing = PlayerState->FindComponentByClass<UMTPSCombatPlayerScoreComponent>();
	if (Existing)
	{
		return Existing;
	}

	// Server-side: create component so it replicates to clients.
	if (!HasAuthorityOwner())
	{
		return nullptr;
	}

	UMTPSCombatPlayerScoreComponent* NewComp = NewObject<UMTPSCombatPlayerScoreComponent>(PlayerState, UMTPSCombatPlayerScoreComponent::StaticClass(), NAME_None, RF_Transient);
	if (!NewComp)
	{
		return nullptr;
	}

	NewComp->RegisterComponent();
	return NewComp;
}

void UMTPSCombatScoringComponent::ResetAllScores()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	ReplicatedTeams.Reset();
	OnTeamStatsChanged.Broadcast(ReplicatedTeams);

	AGameStateBase* GS = Cast<AGameStateBase>(GetOwner());
	if (GS)
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (UMTPSCombatPlayerScoreComponent* PSC = FindOrCreatePlayerScoreComponent(PS))
			{
				PSC->ResetStats();
			}
		}
	}

	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

uint8 UMTPSCombatScoringComponent::ResolveTeamIdForPlayerState(const APlayerState* PlayerState) const
{
	if (!PlayerState)
	{
		return 0;
	}

	if (PlayerState->GetClass()->ImplementsInterface(UMTPSCombatTeamInterface::StaticClass()))
	{
		return IMTPSCombatTeamInterface::Execute_GetMTPSCombatTeamId(PlayerState);
	}

	// Try the pawn (some projects store team on pawn instead of PlayerState).
	const APawn* Pawn = PlayerState->GetPawn();
	if (Pawn && Pawn->GetClass()->ImplementsInterface(UMTPSCombatTeamInterface::StaticClass()))
	{
		return IMTPSCombatTeamInterface::Execute_GetMTPSCombatTeamId(Pawn);
	}

	return 0;
}

bool UMTPSCombatScoringComponent::GetTeamScore(uint8 TeamId, int32& OutScore) const
{
	for (const FMTPSCombatTeamMatchStats& Team : ReplicatedTeams)
	{
		if (Team.TeamId == TeamId)
		{
			OutScore = Team.Score;
			return true;
		}
	}
	OutScore = 0;
	return false;
}

int32 UMTPSCombatScoringComponent::GetHighestTeamScore(uint8& OutBestTeamId, bool& OutTie) const
{
	OutBestTeamId = 0;
	OutTie = false;

	int32 BestScore = MIN_int32;
	for (const FMTPSCombatTeamMatchStats& Team : ReplicatedTeams)
	{
		if (Team.Score > BestScore)
		{
			BestScore = Team.Score;
			OutBestTeamId = Team.TeamId;
			OutTie = false;
		}
		else if (Team.Score == BestScore)
		{
			OutTie = true;
		}
	}

	if (BestScore == MIN_int32)
	{
		BestScore = 0;
	}

	return BestScore;
}

bool UMTPSCombatScoringComponent::AddTeamScore(uint8 TeamId, int32 ScoreDelta)
{
	if (!HasAuthorityOwner())
	{
		return false;
	}

	FMTPSCombatTeamMatchStats& Team = FindOrAddTeam(TeamId);
	Team.Score += ScoreDelta;

	OnTeamStatsChanged.Broadcast(ReplicatedTeams);

	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}

	// Notify match component so score-cap conditions can end match.
	if (UMTPSCombatMatchComponent* Match = GetOwner() ? GetOwner()->FindComponentByClass<UMTPSCombatMatchComponent>() : nullptr)
	{
		Match->NotifyScoreChanged();
	}

	return true;
}

bool UMTPSCombatScoringComponent::RegisterKill(const FMTPSCombatKillEvent& KillEvent)
{
	if (!HasAuthorityOwner())
	{
		return false;
	}

	APlayerState* KillerPS = KillEvent.Killer;
	APlayerState* VictimPS = KillEvent.Victim;
	if (!VictimPS)
	{
		return false;
	}

	const uint8 KillerTeam = ResolveTeamIdForPlayerState(KillerPS);
	const uint8 VictimTeam = ResolveTeamIdForPlayerState(VictimPS);

	// Update victim stats.
	if (UMTPSCombatPlayerScoreComponent* VictimScore = FindOrCreatePlayerScoreComponent(VictimPS))
	{
		VictimScore->ServerAddDeath();
	}

	// Award killer (ignore suicides for team score by default).
	if (KillerPS && KillerPS != VictimPS)
	{
		if (UMTPSCombatPlayerScoreComponent* KillerScoreComp = FindOrCreatePlayerScoreComponent(KillerPS))
		{
			KillerScoreComp->ServerAddKill(KillScore);
		}

		if (TeamKillScore != 0)
		{
			FMTPSCombatTeamMatchStats& KillerTeamStats = FindOrAddTeam(KillerTeam);
			KillerTeamStats.Score += TeamKillScore;
			KillerTeamStats.Kills += 1;

			FMTPSCombatTeamMatchStats& VictimTeamStats = FindOrAddTeam(VictimTeam);
			VictimTeamStats.Deaths += 1;
		}
	}
	else
	{
		// Still count a death for the victim team.
		FMTPSCombatTeamMatchStats& VictimTeamStats = FindOrAddTeam(VictimTeam);
		VictimTeamStats.Deaths += 1;
	}

	// Assists (de-dup assistants; ignore killer/victim as assistants).
	TSet<TObjectPtr<APlayerState>> AwardedAssistants;
	for (const FMTPSCombatAssistCredit& Assist : KillEvent.Assists)
	{
		APlayerState* AssistantPS = Assist.Assistant;
		if (!AssistantPS || AssistantPS == VictimPS || AssistantPS == KillerPS)
		{
			continue;
		}
		if (AwardedAssistants.Contains(AssistantPS))
		{
			continue;
		}
		AwardedAssistants.Add(AssistantPS);

		const int32 WeightedScore = FMath::RoundToInt(float(AssistScore) * FMath::Clamp(Assist.Weight, 0.0f, 1.0f));
		if (UMTPSCombatPlayerScoreComponent* AssistScoreComp = FindOrCreatePlayerScoreComponent(AssistantPS))
		{
			AssistScoreComp->ServerAddAssist(WeightedScore);
		}
	}

	OnTeamStatsChanged.Broadcast(ReplicatedTeams);
	OnKillRegistered.Broadcast(KillEvent, KillerTeam);

	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}

	// Let match component evaluate score-cap / other conditions.
	if (UMTPSCombatMatchComponent* Match = GetOwner() ? GetOwner()->FindComponentByClass<UMTPSCombatMatchComponent>() : nullptr)
	{
		Match->NotifyScoreChanged();
	}

	return true;
}

