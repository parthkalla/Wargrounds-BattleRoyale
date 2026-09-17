#include "Components/Match/BR_MatchFlowComponent.h"
#include "Actors/BR_Aeroplane.h"
#include "Components/Match/BR_MatchTimerComponent.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Components/World/BR_ZoneManagerComponent.h"
#include "Data/DA_BR_MatchRules.h"
#include "Game/BR_GameState.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UBR_MatchFlowComponent::UBR_MatchFlowComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_MatchFlowComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IsServer())
	{
		StartLobby();
	}
}

void UBR_MatchFlowComponent::StartLobby()
{
	if (!IsServer())
	{
		return;
	}

	MatchWinner = nullptr;
	SetPhase(EBR_MatchPhase::Lobby);

	if (const UDA_BR_MatchRules* Rules = GetRules())
	{
		if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
		{
			Timers->StartLobbyTimer(Rules->LobbyWaitTime);
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(PhaseTimerHandle, this, &UBR_MatchFlowComponent::OnPhaseTimerExpired, Rules->LobbyWaitTime, false);
		}
	}
}

void UBR_MatchFlowComponent::AdvancePhase()
{
	if (!IsServer())
	{
		return;
	}

	switch (MatchPhase)
	{
	case EBR_MatchPhase::Lobby: SetPhase(EBR_MatchPhase::PreMatch); break;
	case EBR_MatchPhase::PreMatch: SetPhase(EBR_MatchPhase::Plane); break;
	case EBR_MatchPhase::Plane: SetPhase(EBR_MatchPhase::Drop); break;
	case EBR_MatchPhase::Drop: SetPhase(EBR_MatchPhase::InMatch); break;
	case EBR_MatchPhase::InMatch: SetPhase(EBR_MatchPhase::PostMatch); break;
	default: break;
	}
}

void UBR_MatchFlowComponent::EndMatch(APlayerState* Winner)
{
	if (!IsServer())
	{
		return;
	}
	MatchWinner = Winner;
	SetPhase(EBR_MatchPhase::PostMatch);
	OnMatchEnded.Broadcast(Winner);
}

void UBR_MatchFlowComponent::SetPhase(EBR_MatchPhase NewPhase)
{
	if (!IsServer())
	{
		return;
	}

	MatchPhase = NewPhase;
	OnMatchPhaseChanged.Broadcast(MatchPhase);
	HandlePhaseEntered(MatchPhase);
}

void UBR_MatchFlowComponent::HandlePhaseEntered(EBR_MatchPhase Phase)
{
	const UDA_BR_MatchRules* Rules = GetRules();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(PhaseTimerHandle);

	float Duration = 0.0f;
	switch (Phase)
	{
	case EBR_MatchPhase::PreMatch:
		if (UBR_TeamManagerComponent* Teams = GetTeamManager())
		{
			Teams->AssignTeams(Rules ? Rules->TeamSize : EBR_TeamSize::Solo);
		}
		if (ABR_GameState* GS = Cast<ABR_GameState>(GetOwner()))
		{
			if (Rules)
			{
				GS->TeamSize = Rules->TeamSize;
				GS->GameModeType = Rules->GameModeType;
			}
		}
		Duration = Rules ? Rules->PreMatchDuration : 10.0f;
		break;
	case EBR_MatchPhase::Plane:
	{
		Duration = Rules ? Rules->PlaneDuration : 60.0f;
		UClass* PlaneClass = AeroplaneClass ? AeroplaneClass.Get() : ABR_Aeroplane::StaticClass();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ABR_Aeroplane* Plane = World->SpawnActor<ABR_Aeroplane>(PlaneClass, FVector(-50000.f, 0.f, 15000.f), FRotator::ZeroRotator, Params);
		ActivePlane = Plane;
		if (Plane)
		{
			Plane->StartFlight(FVector(-50000.f, 0.f, 15000.f), FVector(50000.f, 0.f, 15000.f));
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				if (APlayerController* PC = It->Get())
				{
					if (APawn* Pawn = PC->GetPawn())
					{
						Plane->SeatPlayer(Pawn);
					}
				}
			}
		}
		break;
	}
	case EBR_MatchPhase::Drop:
		Duration = Rules ? Rules->DropGraceDuration : 90.0f;
		if (ActivePlane.IsValid())
		{
			ActivePlane->ForceJumpAll();
		}
		break;
	case EBR_MatchPhase::InMatch:
		Duration = Rules ? Rules->MatchDuration : 1800.0f;
		if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
		{
			Timers->StartMatchTimer(Duration);
		}
		if (ABR_GameState* GS = Cast<ABR_GameState>(GetOwner()))
		{
			if (GS->ZoneManagerComponent)
			{
				const float ZoneDelay = Rules ? Rules->ZoneStartDelay : 120.0f;
				FTimerHandle ZoneHandle;
				World->GetTimerManager().SetTimer(ZoneHandle, FTimerDelegate::CreateLambda([GS]()
				{
					if (GS && GS->ZoneManagerComponent)
					{
						GS->ZoneManagerComponent->StartZones(nullptr, FVector::ZeroVector);
					}
				}), ZoneDelay, false);
			}
		}
		break;
	case EBR_MatchPhase::PostMatch:
		Duration = Rules ? Rules->PostMatchDuration : 20.0f;
		break;
	default:
		break;
	}

	if (Duration > 0.0f && Phase != EBR_MatchPhase::PostMatch)
	{
		World->GetTimerManager().SetTimer(PhaseTimerHandle, this, &UBR_MatchFlowComponent::OnPhaseTimerExpired, Duration, false);
	}
}

void UBR_MatchFlowComponent::OnPhaseTimerExpired()
{
	if (MatchPhase == EBR_MatchPhase::PostMatch)
	{
		return;
	}
	AdvancePhase();
}

void UBR_MatchFlowComponent::OnRep_MatchPhase()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

UBR_MatchTimerComponent* UBR_MatchFlowComponent::GetTimerComponent() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UBR_MatchTimerComponent>() : nullptr;
}

UBR_TeamManagerComponent* UBR_MatchFlowComponent::GetTeamManager() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UBR_TeamManagerComponent>() : nullptr;
}

const UDA_BR_MatchRules* UBR_MatchFlowComponent::GetRules() const
{
	return MatchRules.LoadSynchronous();
}

void UBR_MatchFlowComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_MatchFlowComponent, MatchPhase);
	DOREPLIFETIME(UBR_MatchFlowComponent, MatchWinner);
}
