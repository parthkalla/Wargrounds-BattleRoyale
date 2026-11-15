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
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/FileHelper.h"
#include "BR_RoadSpline.h"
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
	SpawnRoadNetwork();
	SpawnPUBGStyleSettlement();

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

void ABR_GameMode::SpawnRoadNetwork()
{
	if (bRoadsSpawned || !GetWorld() || !HasAuthority())
	{
		return;
	}
	bRoadsSpawned = true;
	FVector Center = FVector::ZeroVector;
	if (APlayerStart* Start = Cast<APlayerStart>(FindPlayerStart(nullptr)))
	{
		Center = Start->GetActorLocation();
	}

	UStaticMesh* RoadMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!RoadMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("BR roads: no road mesh available"));
		return;
	}

	// Full-island road layout in PlayerStart-relative world coordinates. The first
	// loop follows the large island; the second loop covers the southeast island.
	// Each edge is built by ABR_RoadSpline and then height-fitted to the landscape.
	const FVector MainRing[] =
	{
		FVector(-62000, 60000, 0), FVector(-12000, 80000, 0), FVector(38000, 100000, 0),
		FVector(78000, 130000, 0), FVector(78000, 190000, 0), FVector(58000, 240000, 0),
		FVector(18000, 280000, 0), FVector(-42000, 270000, 0), FVector(-82000, 220000, 0),
		FVector(-92000, 140000, 0), FVector(-62000, 60000, 0)
	};
	const FVector SouthRing[] =
	{
		FVector(128000, 240000, 0), FVector(188000, 240000, 0), FVector(218000, 270000, 0),
		FVector(188000, 320000, 0), FVector(138000, 310000, 0), FVector(128000, 240000, 0)
	};
	TArray<TPair<FVector, FVector>> Segments;
	for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(MainRing); ++I)
	{
		Segments.Emplace(Center + MainRing[I], Center + MainRing[I + 1]);
	}
	for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(SouthRing); ++I)
	{
		Segments.Emplace(Center + SouthRing[I], Center + SouthRing[I + 1]);
	}
	// Main-island spokes and town connectors kept inside the landmass.
	Segments.Emplace(Center + FVector(-62000, 60000, 0), Center + FVector(18000, 160000, 0));
	Segments.Emplace(Center + FVector(-92000, 140000, 0), Center + FVector(18000, 160000, 0));
	Segments.Emplace(Center + FVector(38000, 100000, 0), Center + FVector(18000, 160000, 0));
	Segments.Emplace(Center + FVector(18000, 160000, 0), Center + FVector(58000, 240000, 0));
	Segments.Emplace(Center + FVector(-42000, 270000, 0), Center + FVector(18000, 160000, 0));

	// Add a broad land-only road grid from the captured landscape heightmap. This
	// keeps the network on the two islands even where collision traces return the
	// shared Plane_2 water/base actor instead of a LandscapeProxy.
	TArray<uint8> HeightBytes;
	const int32 HeightResolution = 4096;
	const double MapLoX = -232000.0;
	const double MapHiX = 208000.0;
	const double MapLoY = -212000.0;
	const double MapHiY = 228000.0;
	const bool bHasHeightmap = FFileHelper::LoadFileToArray(HeightBytes, *(FPaths::ProjectSavedDir() / TEXT("BR_Map/map_height.bin")))
		&& HeightBytes.Num() >= HeightResolution * HeightResolution * static_cast<int32>(sizeof(float));
	auto MapHeightAtWorld = [&](const FVector& World) -> float
	{
		if (!bHasHeightmap)
		{
			return -1000000.0f;
		}
		const int32 X = FMath::Clamp(FMath::RoundToInt(((World.X - MapLoX) / (MapHiX - MapLoX)) * (HeightResolution - 1)), 0, HeightResolution - 1);
		const int32 Y = FMath::Clamp(FMath::RoundToInt(((World.Y - MapLoY) / (MapHiY - MapLoY)) * (HeightResolution - 1)), 0, HeightResolution - 1);
		return reinterpret_cast<const float*>(HeightBytes.GetData())[Y * HeightResolution + X];
	};
	auto IsLandAtWorld = [&](const FVector& World) -> bool
	{
		return !bHasHeightmap || MapHeightAtWorld(World) > -6500.0f;
	};
	const FVector2D GridStep(24000.0f, 24000.0f);
	for (double X = MapLoX + 12000.0; X < MapHiX - GridStep.X; X += GridStep.X)
	{
		for (double Y = MapLoY + 12000.0; Y < MapHiY - GridStep.Y; Y += GridStep.Y)
		{
			const FVector P(Center.X + static_cast<float>(X - Center.X), Center.Y + static_cast<float>(Y - Center.Y), 0.0f);
			const FVector Right(P.X + GridStep.X, P.Y, 0.0f);
			const FVector Down(P.X, P.Y + GridStep.Y, 0.0f);
			if (IsLandAtWorld(P) && IsLandAtWorld(Right))
			{
				Segments.Emplace(P, Right);
			}
			if (IsLandAtWorld(P) && IsLandAtWorld(Down))
			{
				Segments.Emplace(P, Down);
			}
		}
	}

	// Use the engine basic material for the capture/debug pass.  The project asphalt
	// instance is very dark under the map-capture exposure and disappears into the
	// terrain; the final asphalt instance can be swapped back after layout approval.
	UMaterialInterface* RoadMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	int32 RoadCount = 0;
	int32 GroundHits = 0;
	TSet<FString> GroundHitClasses;
	TSet<FString> GroundHitActors;
	TSet<FString> GroundHitSamples;
	auto SpawnRoadRun = [&](const TArray<FVector>& Points)
	{
		if (Points.Num() < 2)
		{
			return;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		ABR_RoadSpline* Road = GetWorld()->SpawnActor<ABR_RoadSpline>(Center, FRotator::ZeroRotator, Params);
		if (Road)
		{
			Road->RoadMesh = RoadMesh;
			Road->RoadMaterial = RoadMaterial;
			Road->SetRoadPoints(Points, 4200.0f);
			#if WITH_EDITOR
			Road->SetActorLabel(FString::Printf(TEXT("BR_Road_%03d"), ++RoadCount));
			#endif
		}
	};
	for (const TPair<FVector, FVector>& Segment : Segments)
	{
		TArray<FVector> LandRun;
		for (int32 PointIndex = 0; PointIndex < 21; ++PointIndex)
		{
			const float A = PointIndex / 20.0f;
			FVector Location = FMath::Lerp(Segment.Key, Segment.Value, A);
			bool bWaterPoint = false;
			if (bHasHeightmap)
			{
				const float SampledHeight = MapHeightAtWorld(Location);
				bWaterPoint = SampledHeight <= -6500.0f;
				if (!bWaterPoint)
				{
					Location.Z = SampledHeight + 500.0f;
				}
			}
			FHitResult Ground;
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BRLandscapeRoadGround), false);
			if (!bHasHeightmap && GetWorld()->LineTraceSingleByChannel(Ground, Location + FVector(0, 0, 6000), Location - FVector(0, 0, 6000), ECC_Visibility, Query))
			{
				const AActor* HitActor = Ground.GetActor();
				const FString HitClass = HitActor ? HitActor->GetClass()->GetName() : FString();
				const FString HitActorName = HitActor ? HitActor->GetName() : FString();
				GroundHitClasses.Add(HitClass);
				GroundHitActors.Add(HitActorName.IsEmpty() ? TEXT("None") : HitActorName);
				GroundHitSamples.Add(HitActorName + TEXT("@") + FString::SanitizeFloat(Ground.ImpactPoint.Z));
				bWaterPoint = HitActorName.Equals(TEXT("Plane_2"));
				Location.Z = Ground.ImpactPoint.Z + 90.0f;
				++GroundHits;
			}
			else
			{
				// Keep an unhit point at the player-start elevation instead of leaving
				// it at world zero, which would bury the road below the landscape.
				Location.Z = Center.Z + 90.0f;
			}
			if (bWaterPoint)
			{
				// End the current land run at the shoreline; never bridge the water
				// plane unless a dedicated bridge asset is added later.
				SpawnRoadRun(LandRun);
				LandRun.Reset();
			}
			else
			{
				LandRun.Add(Location);
			}
		}
		SpawnRoadRun(LandRun);
	}
	UE_LOG(LogTemp, Display, TEXT("BR landscape-following roads spawned: %d spline routes across ring and branches; ground hits=%d; hit classes=%s; hit actors=%s; samples=%s; center=%s; mesh=%s; material=%s"), RoadCount, GroundHits, *FString::Join(GroundHitClasses.Array(), TEXT(",")), *FString::Join(GroundHitActors.Array(), TEXT(",")), *FString::Join(GroundHitSamples.Array(), TEXT(",")), *Center.ToString(), *GetNameSafe(RoadMesh), *GetNameSafe(RoadMaterial));
}

void ABR_GameMode::SpawnPUBGStyleSettlement()
{
	if (bSettlementSpawned || !GetWorld() || !HasAuthority())
	{
		return;
	}
	bSettlementSpawned = true;

	FVector Center = FVector::ZeroVector;
	if (APlayerStart* Start = Cast<APlayerStart>(FindPlayerStart(nullptr)))
	{
		Center = Start->GetActorLocation();
	}
	Center.Z += 40.0f;

	const TCHAR* HomePaths[] =
	{
		TEXT("/Game/Assets/Maps/Buildings/Models/MobileHome_A.MobileHome_A"),
		TEXT("/Game/Assets/Maps/Buildings/Models/MobileHome_B.MobileHome_B"),
		TEXT("/Game/Assets/Maps/Buildings/Models/MobileHome_A_B.MobileHome_A_B"),
		TEXT("/Game/Assets/Maps/Buildings/Models/Motel_Room.Motel_Room")
	};
	const FVector Offsets[] =
	{
		FVector(3200, -2200, 0), FVector(6500, -1800, 0), FVector(9400, -1500, 0),
		FVector(3300, 1800, 0), FVector(6700, 2200, 0), FVector(10200, 2400, 0),
		FVector(4700, 5200, 0), FVector(8200, 5400, 0), FVector(11800, 5200, 0),
		FVector(7800, 0, 0), FVector(14000, -4200, 0), FVector(17100, -1200, 0),
		FVector(15100, 3200, 0), FVector(12600, 7600, 0), FVector(16200, 9000, 0),
		FVector(-3200, -4800, 0), FVector(-6500, -2500, 0), FVector(-5100, 2500, 0),
		FVector(-8200, 5200, 0), FVector(-1200, 8200, 0), FVector(3000, 9000, 0),
		FVector(20500, 4200, 0), FVector(21400, 8200, 0), FVector(18500, 11800, 0)
	};

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Offsets); ++Index)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, HomePaths[Index % UE_ARRAY_COUNT(HomePaths)]);
		if (!Mesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("BR settlement asset missing: %s"), HomePaths[Index % UE_ARRAY_COUNT(HomePaths)]);
			continue;
		}

		FVector Location = Center + Offsets[Index];
		FHitResult Ground;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BRSettlementGround), false);
		if (GetWorld()->LineTraceSingleByChannel(Ground, Location + FVector(0, 0, 5000), Location - FVector(0, 0, 5000), ECC_Visibility, Query))
		{
			Location.Z = Ground.ImpactPoint.Z + 20.0f;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		const FRotator Rotation(0.0f, (Index % 4) * 90.0f, 0.0f);
		AStaticMeshActor* Building = GetWorld()->SpawnActor<AStaticMeshActor>(Location, Rotation, Params);
		if (Building)
		{
			Building->GetStaticMeshComponent()->SetStaticMesh(Mesh);
			Building->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
			Building->GetStaticMeshComponent()->SetWorldScale3D(Index == 9 ? FVector(2.2f) : FVector(1.35f));
			#if WITH_EDITOR
			Building->SetActorLabel(FString::Printf(TEXT("BR_Settlement_%02d"), Index + 1));
			#endif
		}
	}
	UE_LOG(LogTemp, Display, TEXT("BR settlement spawned: worn homes + motel/apartment block around PlayerStart"));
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
	UE_LOG(LogTemp, Display, TEXT("BR Bot: spawned %s using native ABR_Character"), Bot->PlayerState ? *Bot->PlayerState->GetPlayerName() : TEXT("bot"));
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
