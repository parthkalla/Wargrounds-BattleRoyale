#include "Components/Match/BR_MatchFlowComponent.h"
#include "Actors/BR_Aeroplane.h"
#include "Components/Match/BR_MatchTimerComponent.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Components/World/BR_ZoneManagerComponent.h"
#include "Data/DA_BR_MatchRules.h"
#include "EngineUtils.h"
#include "Game/BR_GameState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarBRHoldLobby(TEXT("BR.HoldLobby"), 0, TEXT("Keep the lobby countdown from finishing (testing)"));
static TAutoConsoleVariable<float> CVarBRLobbyTime(TEXT("BR.LobbyTime"), 0.f, TEXT("Overrides the lobby wait in seconds when > 0"));
static TAutoConsoleVariable<float> CVarBRPlaneTime(TEXT("BR.PlaneTime"), 0.f, TEXT("Overrides plane flight time in seconds when > 0"));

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

float UBR_MatchFlowComponent::GetServerTime() const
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

float UBR_MatchFlowComponent::GetPhaseTimeRemaining() const
{
	if (PhaseEndServerTime <= 0.0f)
	{
		return -1.0f;
	}
	return FMath::Max(0.0f, PhaseEndServerTime - GetServerTime());
}

int32 UBR_MatchFlowComponent::GetRequiredPlayerCount() const
{
	const UWorld* World = GetWorld();
	if (bSinglePlayerStartInPIE && World && World->WorldType == EWorldType::PIE)
	{
		return 1;
	}
	const UDA_BR_MatchRules* Rules = GetRules();
	return Rules ? FMath::Max(1, Rules->MinPlayersToStart) : 2;
}

void UBR_MatchFlowComponent::StartLobby()
{
	if (!IsServer())
	{
		return;
	}

	MatchWinner = nullptr;
	bWaitingForPlayers = true;
	bPlaneRouteValid = false;
	bIntroCinematicActive = false;
	PhaseEndServerTime = 0.0f;
	SetPhase(EBR_MatchPhase::Lobby);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(LobbyTickHandle, this, &UBR_MatchFlowComponent::LobbyTick, 0.5f, true, 0.5f);
	}
}

void UBR_MatchFlowComponent::LobbyTick()
{
	UWorld* World = GetWorld();
	if (!IsServer() || !World || MatchPhase != EBR_MatchPhase::Lobby)
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(LobbyTickHandle);
		}
		return;
	}

	const UDA_BR_MatchRules* Rules = GetRules();
	const AGameStateBase* GS = World->GetGameState();
	ConnectedPlayers = 0;
	if (GS)
	{
		for (const APlayerState* PS : GS->PlayerArray)
		{
			if (PS && !PS->IsInactive() && !PS->IsOnlyASpectator())
			{
				++ConnectedPlayers;
			}
		}
	}
	RequiredPlayers = GetRequiredPlayerCount();
	MaxPlayers = Rules ? Rules->MaxPlayers : 100;
	const float Now = GetServerTime();

	if (!Rules || Rules->bLobbyCountdownStartsImmediately)
	{
		// Max-wait lobby: the countdown always runs, the match starts at zero with whoever is in.
		const float Wait = CVarBRLobbyTime.GetValueOnGameThread() > 0.f ? CVarBRLobbyTime.GetValueOnGameThread() : (Rules ? Rules->LobbyWaitTime : 45.0f);
		bWaitingForPlayers = ConnectedPlayers < MaxPlayers;
		if (PhaseEndServerTime <= 0.0f)
		{
			PhaseEndServerTime = Now + Wait;
			PhaseDuration = Wait;
			if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
			{
				Timers->StartLobbyTimer(Wait);
			}
		}
		if (ConnectedPlayers >= MaxPlayers && (!Rules || Rules->bAutoStartWhenFull) && PhaseEndServerTime - Now > FullLobbyCountdown)
		{
			PhaseEndServerTime = Now + FullLobbyCountdown;
		}
		if (CVarBRHoldLobby.GetValueOnGameThread() != 0)
		{
			PhaseEndServerTime = FMath::Max(PhaseEndServerTime, Now + 10.f);
		}
		if (Now >= PhaseEndServerTime)
		{
			if (ConnectedPlayers < 1)
			{
				PhaseEndServerTime = Now + Wait;
				return;
			}
			World->GetTimerManager().ClearTimer(LobbyTickHandle);
			AdvancePhase();
		}
		return;
	}

	if (ConnectedPlayers < RequiredPlayers)
	{
		bWaitingForPlayers = true;
		PhaseEndServerTime = 0.0f;
		if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
		{
			Timers->ClearTimers();
		}
		return;
	}

	if (bWaitingForPlayers)
	{
		bWaitingForPlayers = false;
		const float Wait = CVarBRLobbyTime.GetValueOnGameThread() > 0.f ? CVarBRLobbyTime.GetValueOnGameThread() : (Rules ? Rules->LobbyWaitTime : 60.0f);
		PhaseEndServerTime = Now + Wait;
		if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
		{
			Timers->StartLobbyTimer(Wait);
		}
	}

	const bool bFull = ConnectedPlayers >= MaxPlayers;
	if (bFull && (!Rules || Rules->bAutoStartWhenFull) && PhaseEndServerTime - Now > FullLobbyCountdown)
	{
		PhaseEndServerTime = Now + FullLobbyCountdown;
		if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
		{
			Timers->StartLobbyTimer(FullLobbyCountdown);
		}
	}

	if (Now >= PhaseEndServerTime)
	{
		World->GetTimerManager().ClearTimer(LobbyTickHandle);
		AdvancePhase();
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
	case EBR_MatchPhase::PostMatch: RestartMatch(); break;
	default: break;
	}
}

void UBR_MatchFlowComponent::EndMatch(APlayerState* Winner)
{
	if (!IsServer() || MatchPhase == EBR_MatchPhase::PostMatch)
	{
		return;
	}
	MatchWinner = Winner;
	SetPhase(EBR_MatchPhase::PostMatch);
	OnMatchEnded.Broadcast(Winner);
}

void UBR_MatchFlowComponent::HandlePawnJoined(APawn* Pawn)
{
	if (IsServer() && Pawn && MatchPhase == EBR_MatchPhase::Plane && ActivePlane.IsValid())
	{
		ActivePlane->SeatPlayer(Pawn);
	}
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

void UBR_MatchFlowComponent::StartPhaseCountdown(float Duration)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	World->GetTimerManager().ClearTimer(PhaseTimerHandle);
	PhaseDuration = FMath::Max(0.0f, Duration);
	if (Duration > 0.0f)
	{
		PhaseEndServerTime = GetServerTime() + Duration;
		World->GetTimerManager().SetTimer(PhaseTimerHandle, this, &UBR_MatchFlowComponent::OnPhaseTimerExpired, Duration, false);
	}
	else
	{
		PhaseEndServerTime = 0.0f;
	}
}

void UBR_MatchFlowComponent::BuildPlaneRoute(FVector& OutStart, FVector& OutEnd)
{
	OutStart = PlaneFlightStart;
	OutEnd = PlaneFlightEnd;
	if (!bRandomPlaneRoute)
	{
		return;
	}

	FBox Area = PlayArea;
	if (!Area.IsValid)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->GetClass()->GetName().Contains(TEXT("Landscape")))
			{
				Area += It->GetComponentsBoundingBox();
			}
		}
	}
	if (!Area.IsValid)
	{
		return;
	}

	const FVector Center = Area.GetCenter();
	const FVector Extent = Area.GetExtent();
	const float Angle = FMath::FRandRange(0.0f, 2.0f * PI);
	const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
	const FVector Side(-Dir.Y, Dir.X, 0.0f);
	const FVector Mid = FVector(Center.X, Center.Y, 0.0f) + Side * FMath::FRandRange(-RouteMaxOffset, RouteMaxOffset) * FMath::Min(Extent.X, Extent.Y);
	const float Z = FMath::Max(PlaneAltitude, Area.Max.Z + 20000.0f);

	// The route always runs edge to edge: clip the infinite line through Mid to the play area rectangle.
	double TMin = -UE_BIG_NUMBER;
	double TMax = UE_BIG_NUMBER;
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		const double D = Dir[Axis];
		if (FMath::Abs(D) < KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const double T0 = (Area.Min[Axis] - Mid[Axis]) / D;
		const double T1 = (Area.Max[Axis] - Mid[Axis]) / D;
		TMin = FMath::Max(TMin, FMath::Min(T0, T1));
		TMax = FMath::Min(TMax, FMath::Max(T0, T1));
	}
	if (TMin >= TMax)
	{
		const float Radius = FMath::Max(Extent.X, Extent.Y);
		TMin = -Radius;
		TMax = Radius;
	}
	OutStart = Mid + Dir * TMin + FVector(0.f, 0.f, Z);
	OutEnd = Mid + Dir * TMax + FVector(0.f, 0.f, Z);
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

	switch (Phase)
	{
	case EBR_MatchPhase::Lobby:
		PhaseEndServerTime = 0.0f;
		UE_LOG(LogTemp, Display, TEXT("BR MatchFlow: lobby waiting for match"));
		break;
	case EBR_MatchPhase::PreMatch:
		if (UBR_TeamManagerComponent* Teams = GetTeamManager())
		{
			// A missing rules asset must still boot the normal squad match; using
			// Solo here made every fallback bot become its own team.
			Teams->AssignTeams(UBR_TeamManagerComponent::ResolveTeamSize(Rules ? Rules->TeamSize : EBR_TeamSize::Squad));
		}
		if (ABR_GameState* GS = Cast<ABR_GameState>(GetOwner()))
		{
			GS->TeamSize = UBR_TeamManagerComponent::ResolveTeamSize(Rules ? Rules->TeamSize : EBR_TeamSize::Squad);
			if (Rules)
			{
				GS->GameModeType = Rules->GameModeType;
			}
		}
		BuildPlaneRoute(PlaneRouteStart, PlaneRouteEnd);
		bPlaneRouteValid = true;
		UE_LOG(LogTemp, Display, TEXT("BR MatchFlow: prematch route start=%s end=%s"), *PlaneRouteStart.ToString(), *PlaneRouteEnd.ToString());
		bIntroCinematicActive = !Rules || Rules->bPlayIntroCinematic;
		StartPhaseCountdown(bIntroCinematicActive ? (Rules ? Rules->IntroCinematicDuration : 16.0f) : (Rules ? Rules->PreMatchDuration : 10.0f));
		break;
	case EBR_MatchPhase::Plane:
	{
		bIntroCinematicActive = false;
		if (!bPlaneRouteValid)
		{
			BuildPlaneRoute(PlaneRouteStart, PlaneRouteEnd);
			bPlaneRouteValid = true;
		}
		const FVector Start = PlaneRouteStart;
		const FVector End = PlaneRouteEnd;
		UClass* PlaneClass = AeroplaneClass ? AeroplaneClass.Get() : ABR_Aeroplane::StaticClass();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ABR_Aeroplane* Plane = World->SpawnActor<ABR_Aeroplane>(PlaneClass, Start, (End - Start).Rotation(), Params);
		ActivePlane = Plane;
		ReplicatedPlane = Plane;
		float Duration = Rules ? Rules->PlaneDuration : 60.0f;
		if (CVarBRPlaneTime.GetValueOnGameThread() > 0.0f)
		{
			Duration = CVarBRPlaneTime.GetValueOnGameThread();
		}
		if (Plane)
		{
			Plane->StartFlight(Start, End);
			Duration = Plane->GetFlightDuration();
			if (CVarBRPlaneTime.GetValueOnGameThread() > 0.0f)
			{
				Duration = CVarBRPlaneTime.GetValueOnGameThread();
			}
			// Players and bots alike.
			for (TActorIterator<APawn> It(World); It; ++It)
			{
				APawn* Pawn = *It;
				if (Pawn && Pawn->GetController() && Pawn->GetPlayerState())
				{
					Plane->SeatPlayer(Pawn);
				}
			}
			UE_LOG(LogTemp, Display, TEXT("BR MatchFlow: plane flight started, players seated, duration=%.1fs"), Duration);
		}
		StartPhaseCountdown(Duration);
		break;
	}
	case EBR_MatchPhase::Drop:
		UE_LOG(LogTemp, Display, TEXT("BR MatchFlow: drop phase, forcing jump and opening safe zone"));
		if (ActivePlane.IsValid())
		{
			ActivePlane->ForceJumpAll();
			ActivePlane->SetLifeSpan(5.0f);
		}
		// The first white circle shows up while everyone is still in the air.
		if (ABR_GameState* GS = Cast<ABR_GameState>(GetOwner()))
		{
			if (GS->ZoneManagerComponent && !GS->ZoneManagerComponent->bZoneActive)
			{
				GS->ZoneManagerComponent->StartZones(nullptr, FVector::ZeroVector);
			}
		}
		StartPhaseCountdown(Rules ? Rules->DropGraceDuration : 90.0f);
		break;
	case EBR_MatchPhase::InMatch:
	{
		UE_LOG(LogTemp, Display, TEXT("BR MatchFlow: in-match phase, safe zone active"));
		const float Duration = Rules ? Rules->MatchDuration : 1800.0f;
		if (UBR_MatchTimerComponent* Timers = GetTimerComponent())
		{
			Timers->StartMatchTimer(Duration);
		}
		if (ABR_GameState* GS = Cast<ABR_GameState>(GetOwner()))
		{
			if (GS->ZoneManagerComponent && !GS->ZoneManagerComponent->bZoneActive)
			{
				GS->ZoneManagerComponent->StartZones(nullptr, FVector::ZeroVector);
			}
		}
		StartPhaseCountdown(Duration);
		break;
	}
	case EBR_MatchPhase::PostMatch:
		StartPhaseCountdown(Rules ? Rules->PostMatchDuration : 20.0f);
		break;
	default:
		PhaseEndServerTime = 0.0f;
		break;
	}
}

void UBR_MatchFlowComponent::OnPhaseTimerExpired()
{
	AdvancePhase();
}

void UBR_MatchFlowComponent::RestartMatch()
{
	UWorld* World = GetWorld();
	if (!IsServer() || !World)
	{
		return;
	}
	World->ServerTravel(TEXT("?Restart"), false);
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
	DOREPLIFETIME(UBR_MatchFlowComponent, PhaseEndServerTime);
	DOREPLIFETIME(UBR_MatchFlowComponent, bWaitingForPlayers);
	DOREPLIFETIME(UBR_MatchFlowComponent, ConnectedPlayers);
	DOREPLIFETIME(UBR_MatchFlowComponent, RequiredPlayers);
	DOREPLIFETIME(UBR_MatchFlowComponent, MaxPlayers);
	DOREPLIFETIME(UBR_MatchFlowComponent, ReplicatedPlane);
	DOREPLIFETIME(UBR_MatchFlowComponent, PlaneRouteStart);
	DOREPLIFETIME(UBR_MatchFlowComponent, PlaneRouteEnd);
	DOREPLIFETIME(UBR_MatchFlowComponent, bPlaneRouteValid);
	DOREPLIFETIME(UBR_MatchFlowComponent, bIntroCinematicActive);
	DOREPLIFETIME(UBR_MatchFlowComponent, PhaseDuration);
}
