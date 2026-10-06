#include "Game/BR_GameMode.h"
#include "AI/BR_BotController.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "Actors/BR_LootSpawnZone.h"
#include "Actors/BR_VehicleSpawner.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Data/DA_BR_MatchRules.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"
#include "Game/BR_GameState.h"
#include "Game/BR_PlayerController.h"
#include "Game/BR_PlayerState.h"
#include "Shared/BR_Types.h"
#include "UI/BR_HUD.h"

namespace BRTrees { void FixWorld(UWorld* World); }

static TAutoConsoleVariable<int32> CVarBRBots(TEXT("BR.Bots"), 1, TEXT("Fill empty player slots with bots (0 = off)."));
static TAutoConsoleVariable<int32> CVarBRMaxBots(TEXT("BR.MaxBots"), 99, TEXT("Upper limit on the number of bots."));

ABR_GameMode::ABR_GameMode()
{
	GameStateClass = ABR_GameState::StaticClass();
	PlayerStateClass = ABR_PlayerState::StaticClass();
	DefaultPawnClass = ABR_Character::StaticClass();
	PlayerControllerClass = ABR_PlayerController::StaticClass();
	HUDClass = ABR_HUD::StaticClass();
}

void ABR_GameMode::BeginPlay()
{
	Super::BeginPlay();
	BRTrees::FixWorld(GetWorld());

	if (ABR_GameState* GS = GetBRGameState())
	{
		if (const UDA_BR_MatchRules* Rules = MatchRules.LoadSynchronous())
		{
			GS->TeamSize = UBR_TeamManagerComponent::ResolveTeamSize(Rules->TeamSize);
			GS->GameModeType = Rules->GameModeType;
			if (GS->MatchFlowComponent)
			{
				GS->MatchFlowComponent->MatchRules = MatchRules;
			}
		}

		if (GS->MatchFlowComponent)
		{
			GS->MatchFlowComponent->OnMatchPhaseChanged.AddDynamic(this, &ABR_GameMode::HandleMatchPhaseChanged);
		}
	}

	GetWorldTimerManager().SetTimer(BotTimerHandle, this, &ABR_GameMode::TickBots, 0.5f, true, 1.0f);
	UpdateAliveCount();
}

void ABR_GameMode::HandleMatchPhaseChanged(EBR_MatchPhase NewPhase)
{
	if (!HasAuthority())
	{
		return;
	}

	if (NewPhase == EBR_MatchPhase::Drop)
	{
		SpawnLootZones();
	}
	else if (NewPhase == EBR_MatchPhase::InMatch)
	{
		SpawnWarGroundsVehicles();
	}

	UpdateAliveCount();
}

void ABR_GameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (ABR_GameState* GS = GetBRGameState())
	{
		if (GS->MatchFlowComponent)
		{
			const EBR_MatchPhase Phase = GS->MatchFlowComponent->GetMatchPhase();
			const UDA_BR_MatchRules* Rules = MatchRules.LoadSynchronous();
			if (Phase >= EBR_MatchPhase::Plane && Rules && !Rules->bAllowLateJoinAfterPlane)
			{
				if (ABR_PlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<ABR_PlayerState>() : nullptr)
				{
					PS->MarkEliminated(GS->AlivePlayerCount + 1);
					PS->bIsSpectating = true;
				}
			}
			else if (NewPlayer)
			{
				GS->MatchFlowComponent->HandlePawnJoined(NewPlayer->GetPawn());
			}
		}
	}

	UpdateAliveCount();
}

void ABR_GameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	UpdateAliveCount();
	CheckWinCondition();
}

void ABR_GameMode::OnPlayerEliminated(APlayerState* EliminatedPlayer, APlayerState* Killer)
{
	if (!HasAuthority() || !EliminatedPlayer)
	{
		return;
	}

	ABR_GameState* GS = GetBRGameState();
	ABR_PlayerState* Victim = Cast<ABR_PlayerState>(EliminatedPlayer);
	if (!GS || !Victim || Victim->bIsEliminated)
	{
		return;
	}

	Victim->MarkEliminated(GS->AlivePlayerCount);

	if (ABR_PlayerState* KillerPS = Cast<ABR_PlayerState>(Killer))
	{
		KillerPS->AddKill();
	}

	FBR_KillEvent Event;
	Event.Killer = Killer;
	Event.Victim = EliminatedPlayer;
	GS->MulticastKillFeed(Event);

	UpdateAliveCount();
	CheckWinCondition();
}

void ABR_GameMode::UpdateAliveCount()
{
	if (!HasAuthority())
	{
		return;
	}

	int32 Alive = 0;
	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (const ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (!BRPS->bIsEliminated)
			{
				++Alive;
			}
		}
	}

	if (ABR_GameState* GS = GetBRGameState())
	{
		GS->AlivePlayerCount = Alive;
	}
}

void ABR_GameMode::CheckWinCondition()
{
	if (!HasAuthority())
	{
		return;
	}

	ABR_GameState* GS = GetBRGameState();
	if (!GS || !GS->MatchFlowComponent || !GS->TeamManagerComponent)
	{
		return;
	}

	if (GS->MatchFlowComponent->GetMatchPhase() < EBR_MatchPhase::InMatch)
	{
		return;
	}

	if (IsTeamMode())
	{
		if (GS->TeamManagerComponent->GetAliveTeamCount() <= 1)
		{
			GS->MatchFlowComponent->EndMatch(GS->TeamManagerComponent->GetFirstAliveMemberOfLastTeam());
		}
	}
	else if (GS->AlivePlayerCount <= 1)
	{
		GS->MatchFlowComponent->EndMatch(GS->TeamManagerComponent->GetFirstAliveMemberOfLastTeam());
	}
}

void ABR_GameMode::SpawnWarGroundsVehicles()
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	for (TActorIterator<ABR_VehicleSpawner> It(GetWorld()); It; ++It)
	{
		It->SpawnVehicle();
	}
}

void ABR_GameMode::SpawnLootZones()
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}
	for (TActorIterator<ABR_LootSpawnZone> It(GetWorld()); It; ++It)
	{
		It->SpawnLoot();
	}
}

bool ABR_GameMode::IsTeamMode() const
{
	if (const ABR_GameState* GS = GetBRGameState())
	{
		return GS->TeamSize != EBR_TeamSize::Solo;
	}
	return false;
}

ABR_GameState* ABR_GameMode::GetBRGameState() const
{
	return GetGameState<ABR_GameState>();
}

void ABR_GameMode::TickBots()
{
	ABR_GameState* GS = GetBRGameState();
	UWorld* World = GetWorld();
	if (!GS || !GS->MatchFlowComponent || !World)
	{
		return;
	}
	Bots.RemoveAll([](const TWeakObjectPtr<ABR_BotController>& Bot) { return !Bot.IsValid(); });

	const EBR_MatchPhase Phase = GS->MatchFlowComponent->GetMatchPhase();
	if (Phase > EBR_MatchPhase::PreMatch)
	{
		return;
	}

	const UDA_BR_MatchRules* Rules = MatchRules.LoadSynchronous();
	const int32 MaxPlayers = Rules ? Rules->MaxPlayers : 100;
	const int32 Humans = GetNumPlayers();
	const int32 Desired = CVarBRBots.GetValueOnGameThread() > 0
		? FMath::Clamp(MaxPlayers - Humans, 0, CVarBRMaxBots.GetValueOnGameThread())
		: 0;

	// Humans have priority: trim bots as people join.
	while (Bots.Num() > Desired)
	{
		RemoveBot(Bots.Last().Get());
		Bots.Pop();
	}

	// Trickle in during the lobby like players connecting; top up at once before the plane.
	int32 ToAdd = Desired - Bots.Num();
	if (Phase == EBR_MatchPhase::Lobby || Phase == EBR_MatchPhase::None)
	{
		ToAdd = FMath::Min(ToAdd, FMath::RandRange(1, 4));
	}
	bool bAdded = false;
	for (int32 I = 0; I < ToAdd; ++I)
	{
		if (!SpawnBot())
		{
			break;
		}
		bAdded = true;
	}
	if (bAdded)
	{
		UpdateAliveCount();
	}
}

bool ABR_GameMode::SpawnBot()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	if (BotSpawnPoints.Num() == 0)
	{
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			BotSpawnPoints.Add(It->GetActorLocation());
		}
		if (BotSpawnPoints.Num() == 0)
		{
			return false;
		}
	}

	static const TCHAR* First[] = { TEXT("Shadow"), TEXT("Rogue"), TEXT("Viper"), TEXT("Ghost"), TEXT("Blaze"), TEXT("Rahul"), TEXT("Aman"), TEXT("Sniper"), TEXT("Desi"), TEXT("Toxic"),
		TEXT("Lucky"), TEXT("Storm"), TEXT("Arjun"), TEXT("Kabir"), TEXT("Noob"), TEXT("Pro"), TEXT("Silent"), TEXT("Mad"), TEXT("Iron"), TEXT("Wolf"), TEXT("Ninja"), TEXT("Raja"), TEXT("Tiger"), TEXT("Rocky") };
	static const TCHAR* Second[] = { TEXT("King"), TEXT("OP"), TEXT("Gamer"), TEXT("Killer"), TEXT("YT"), TEXT("X"), TEXT("Boss"), TEXT("Master"), TEXT("_07"), TEXT("Legend"), TEXT("99"),
		TEXT("Hunter"), TEXT("Pvt"), TEXT("Bhai"), TEXT("Rider"), TEXT("Clutch"), TEXT("Soul"), TEXT("Ace"), TEXT("Wala"), TEXT("_FF") };

	FVector Loc = BotSpawnPoints[FMath::RandRange(0, BotSpawnPoints.Num() - 1)];
	Loc += FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-900.f, 900.f), 0.f);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRBotSpawn), false);
	if (World->LineTraceSingleByChannel(Hit, Loc + FVector(0.f, 0.f, 1500.f), Loc - FVector(0.f, 0.f, 3000.f), ECC_Visibility, Params))
	{
		Loc = Hit.ImpactPoint + FVector(0.f, 0.f, 100.f);
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ABR_BotController* Bot = World->SpawnActor<ABR_BotController>(ABR_BotController::StaticClass(), Loc, FRotator::ZeroRotator, SpawnParams);
	if (!Bot)
	{
		return false;
	}
	// Most bots are average, a few are sharp, a few are clueless.
	Bot->Skill = FMath::Clamp((FMath::FRand() + FMath::FRand() + FMath::FRand()) / 3.f * 1.1f, 0.05f, 0.95f);

	UClass* PawnClass = DefaultPawnClass ? DefaultPawnClass.Get() : ABR_Character::StaticClass();
	APawn* Pawn = World->SpawnActor<APawn>(PawnClass, Loc, FRotator(0.f, FMath::FRandRange(-180.f, 180.f), 0.f), SpawnParams);
	if (!Pawn)
	{
		Bot->Destroy();
		return false;
	}
	Bot->Possess(Pawn);
	Bot->SetControlRotation(Pawn->GetActorRotation());
	if (APlayerState* PS = Bot->PlayerState)
	{
		++BotSerial;
		FString Name = FString(First[FMath::RandRange(0, UE_ARRAY_COUNT(First) - 1)]) + Second[FMath::RandRange(0, UE_ARRAY_COUNT(Second) - 1)];
		if (FMath::FRand() < 0.35f)
		{
			Name += FString::FromInt(FMath::RandRange(1, 999));
		}
		PS->SetPlayerName(Name);
	}
	Bots.Add(Bot);
	return true;
}

void ABR_GameMode::RemoveBot(ABR_BotController* Bot)
{
	if (!Bot)
	{
		return;
	}
	if (APawn* Pawn = Bot->GetPawn())
	{
		Pawn->Destroy();
	}
	Bot->Destroy();
}