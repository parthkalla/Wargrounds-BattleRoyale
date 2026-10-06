#include "Weapons/BR_LootDirector.h"
#include "Weapons/BR_GunTypes.h"
#include "Weapons/BR_WeaponPickup.h"
#include "Items/BR_ItemPickup.h"
#include "Items/BR_ItemTypes.h"
#include "Components/BoxComponent.h"
#include "Engine/OverlapResult.h"
#include "Vehicles/BR_Aircraft.h"
#include "Vehicles/BR_Car.h"
#include "Vehicles/BR_VehicleFighterJet.h"
#include "Vehicles/BR_VehicleHelicopter.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

static TAutoConsoleVariable<int32> CVarBRLoot(TEXT("BR.Loot"), 1, TEXT("Spawn gun loot through the map areas at match start"));
static TAutoConsoleVariable<float> CVarBRHouseLoot(TEXT("BR.HouseLoot"), 1.f, TEXT("Loot piles per building room, as a multiplier (0 = no building loot)"));
static TAutoConsoleVariable<int32> CVarBRCars(TEXT("BR.Cars"), 1, TEXT("Park drivable cars around the map areas at match start"));
static TAutoConsoleVariable<int32> CVarBRAutoAircraft(TEXT("BR.AutoAircraft"), 0, TEXT("Spawn jets and helicopters automatically (off: they are placed by hand in the level)"));

namespace BRLoot
{
	/** First loot pile of each house, for BR.TpHouseLoot. */
	TArray<FVector> HousePiles;

	struct FArea
	{
		FVector2D Centre;
		float Radius;
		int32 Count;
	};

	/** Same places as the map labels. */
	const FArea Areas[] = {
		{ FVector2D(-194000.f, -66000.f), 9000.f, 14 },  // Iron Harbor
		{ FVector2D(101000.f, 128000.f), 9000.f, 16 },   // Fort Vanguard
		{ FVector2D(-121000.f, 9000.f), 8000.f, 12 },    // Pinewood Village
		{ FVector2D(-121600.f, 42400.f), 6000.f, 9 },    // Fisher's Cove
		{ FVector2D(-7300.f, 8900.f), 10000.f, 16 },     // Central City
		{ FVector2D(-38900.f, 51600.f), 7000.f, 8 },     // Golden Fields
		{ FVector2D(-107600.f, 81300.f), 6000.f, 8 },    // Tribal Ruins
		{ FVector2D(-29000.f, -41600.f), 7000.f, 8 },    // Crater Lake
		{ FVector2D(-12900.f, -162000.f), 6000.f, 9 },   // Radar Station
		{ FVector2D(89600.f, -84900.f), 7000.f, 10 },    // Sunset Resort
		{ FVector2D(32200.f, 3800.f), 6000.f, 8 },       // Stone Dam
		{ FVector2D(31800.f, -133300.f), 6000.f, 8 },    // Echo Caves
		{ FVector2D(-92000.f, -99800.f), 7000.f, 10 },   // Ghost Town
		{ FVector2D(-116200.f, 63600.f), 4500.f, 5 },    // Willow Farm
		{ FVector2D(-60800.f, 78700.f), 4500.f, 5 },     // Oak Hollow
		{ FVector2D(-600.f, -130800.f), 4500.f, 5 },     // Cliffside
		{ FVector2D(-20700.f, -16100.f), 4500.f, 5 },    // Mill Creek
		{ FVector2D(-1400.f, 41300.f), 4500.f, 5 },      // Hilltop
		{ FVector2D(47700.f, 41200.f), 4500.f, 5 },      // East Point
	};

	const float WaterZ = -5508.87f;
}

void UBR_LootDirector::GetAreas(TArray<FVector4>& OutAreas)
{
	OutAreas.Reset();
	for (const BRLoot::FArea& Area : BRLoot::Areas)
	{
		OutAreas.Add(FVector4(Area.Centre.X, Area.Centre.Y, Area.Radius, Area.Count));
	}
}

bool UBR_LootDirector::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE);
}

static void BRClearRunwayFoliage(UWorld& World)
{
	// Fort Vanguard runway + a margin; foliage was painted across it.
	const FBox Strip(FVector(71300.f, 141600.f, -100000.f), FVector(137300.f, 147600.f, 100000.f));
	int32 Removed = 0;
	for (TObjectIterator<UInstancedStaticMeshComponent> It; It; ++It)
	{
		UInstancedStaticMeshComponent* ISM = *It;
		if (!ISM || ISM->GetWorld() != &World || !ISM->GetOwner() || !ISM->GetOwner()->GetClass()->GetName().Contains(TEXT("Foliage")))
		{
			continue;
		}
		if (!ISM->Bounds.GetBox().Intersect(Strip))
		{
			continue;
		}
		TArray<int32> Remove;
		for (int32 i = 0; i < ISM->GetInstanceCount(); ++i)
		{
			FTransform T;
			if (ISM->GetInstanceTransform(i, T, true) && Strip.IsInsideXY(T.GetLocation()))
			{
				Remove.Add(i);
			}
		}
		if (Remove.Num() > 0)
		{
			ISM->RemoveInstances(Remove);
			Removed += Remove.Num();
		}
	}
	UE_LOG(LogTemp, Display, TEXT("BR Loot: cleared %d foliage instances from the runway"), Removed);
}

void UBR_LootDirector::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetMapName().Contains(TEXT("Level_Battle")))
	{
		BRClearRunwayFoliage(InWorld);
	}
	if (InWorld.GetNetMode() == NM_Client || CVarBRLoot.GetValueOnGameThread() == 0)
	{
		return;
	}
	if (!InWorld.GetMapName().Contains(TEXT("Level_Battle")))
	{
		return;
	}
	BRLoot::HousePiles.Reset();
	FRandomStream Rng(FPlatformTime::Cycles());
	int32 Total = 0;
	for (const BRLoot::FArea& Area : BRLoot::Areas)
	{
		Total += SpawnAround(Area.Centre, Area.Radius, Area.Count, Rng);
	}
	UE_LOG(LogTemp, Display, TEXT("BR Loot: spawned %d gun pickups"), Total);
	SpawnBuildingLoot(Rng);
	SpawnContainerLoot(Rng);

	if (CVarBRCars.GetValueOnGameThread() != 0)
	{
		int32 Cars = 0;
		const FVector CarClear(300.f, 150.f, 90.f);
		for (const BRLoot::FArea& Area : BRLoot::Areas)
		{
			const int32 Want = Area.Count >= 10 ? 2 : 1;
			int32 Placed = 0;
			for (int32 Attempt = 0; Attempt < 300 && Placed < Want; ++Attempt)
			{
				const float Angle = Rng.FRandRange(0.f, 2.f * PI);
				const FVector2D XY = Area.Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Area.Radius * Rng.FRandRange(0.5f, 1.15f);
				const float Yaw = Rng.FRandRange(0.f, 360.f);
				FVector Ground;
				if (!FindFlatClearing(XY, Yaw, CarClear, Ground))
				{
					continue;
				}
				FActorSpawnParameters CarParams;
				CarParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				if (InWorld.SpawnActor<ABR_Car>(ABR_Car::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Ground + FVector(0.f, 0.f, 30.f)), CarParams))
				{
					++Placed;
				}
			}
			Cars += Placed;
		}
		UE_LOG(LogTemp, Display, TEXT("BR Loot: parked %d cars"), Cars);
	}

	if (CVarBRAutoAircraft.GetValueOnGameThread() == 0)
	{
		return;
	}
	struct FAirSpot { bool bJet; FVector2D Centre; float Radius; };
	int32 Air = 0;
	// Fort Vanguard airbase: runway runs along +X at Y 144588 (X 71.8k..136.8k); jets wait at the west threshold.
	struct FFixedAir { bool bJet; FVector2D XY; float Yaw; };
	const FFixedAir FixedAir[] = {
		{ true, FVector2D(80500.f, 143300.f), 0.f },
		{ true, FVector2D(80500.f, 145900.f), 0.f },
		{ false, FVector2D(115489.f, 131168.f), 90.f },   // airbase apron
	};
	for (const FFixedAir& Fixed : FixedAir)
	{
		UClass* Class = Fixed.bJet ? ABR_Vehicle_FighterJet::StaticClass() : ABR_Vehicle_Helicopter::StaticClass();
		const FVector Extent = Class->GetDefaultObject<ABR_Aircraft>()->Box->GetUnscaledBoxExtent();
		FHitResult Hit;
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(BRRunwaySpawn), false);
		if (!InWorld.LineTraceSingleByChannel(Hit, FVector(Fixed.XY.X, Fixed.XY.Y, 60000.f), FVector(Fixed.XY.X, Fixed.XY.Y, BRLoot::WaterZ), ECC_Visibility, TraceParams))
		{
			continue;
		}
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform Xf(FRotator(0.f, Fixed.Yaw, 0.f), Hit.ImpactPoint + FVector(0.f, 0.f, Extent.Z + 5.f));
		Air += InWorld.SpawnActor<ABR_Aircraft>(Class, Xf, SpawnParams) ? 1 : 0;
	}

	const FAirSpot AirSpots[] = {
		{ false, FVector2D(101000.f, 128000.f), 9000.f },   // Fort Vanguard
		{ false, FVector2D(-7300.f, 8900.f), 9000.f },      // Central City
		{ false, FVector2D(-121000.f, 9000.f), 8000.f },    // Pinewood Village
		{ false, FVector2D(89600.f, -84900.f), 8000.f },    // Sunset Resort
		{ false, FVector2D(-12900.f, -162000.f), 7000.f },  // Radar Station
		{ false, FVector2D(-38900.f, 51600.f), 12000.f },   // Golden Fields
	};
	for (const FAirSpot& Spot : AirSpots)
	{
		Air += SpawnAircraft(Spot.bJet, Spot.Centre, Spot.Radius, Rng) ? 1 : 0;
	}
	UE_LOG(LogTemp, Display, TEXT("BR Loot: spawned %d aircraft"), Air);
}

bool UBR_LootDirector::SpawnAircraft(bool bJet, const FVector2D& Centre, float Radius, FRandomStream& Rng)
{
	UWorld* World = GetWorld();
	UClass* Class = bJet ? ABR_Vehicle_FighterJet::StaticClass() : ABR_Vehicle_Helicopter::StaticClass();
	const ABR_Aircraft* CDO = Class->GetDefaultObject<ABR_Aircraft>();
	const FVector Extent = CDO->Box->GetUnscaledBoxExtent();
	// Jets need a runway-length clear strip ahead of them.
	const FVector Clear = bJet ? FVector(Extent.X + 1500.f, 700.f, Extent.Z) : FVector(850.f, 850.f, Extent.Z);
	for (int32 Attempt = 0; Attempt < 400; ++Attempt)
	{
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const FVector2D XY = Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius * FMath::Sqrt(Rng.FRand());
		const float Yaw = Rng.FRandRange(0.f, 360.f);
		FVector Ground;
		if (!FindFlatClearing(XY, Yaw, Clear, Ground))
		{
			continue;
		}
		const FRotator Rot(0.f, Yaw, 0.f);
		const FVector Back = bJet ? Rot.Vector() * -(Clear.X - Extent.X - 100.f) : FVector::ZeroVector;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (World->SpawnActor<ABR_Aircraft>(Class, FTransform(Rot, Ground + Back + FVector(0.f, 0.f, Extent.Z + 5.f)), Params))
		{
			return true;
		}
	}
	return false;
}

bool UBR_LootDirector::FindFlatClearing(const FVector2D& XY, float Yaw, const FVector& HalfSize, FVector& OutGround) const
{
	UWorld* World = GetWorld();
	const FRotator Rot(0.f, Yaw, 0.f);
	const FVector Fwd = Rot.Vector();
	const FVector Right = FRotationMatrix(Rot).GetUnitAxis(EAxis::Y);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRAirClearing), false);
	float MinZ = TNumericLimits<float>::Max();
	float MaxZ = -TNumericLimits<float>::Max();
	for (int32 i = -2; i <= 2; ++i)
	{
		for (int32 j = -1; j <= 1; ++j)
		{
			const FVector P = FVector(XY.X, XY.Y, 0.f) + Fwd * (HalfSize.X * i * 0.5f) + Right * (HalfSize.Y * j);
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, FVector(P.X, P.Y, 60000.f), FVector(P.X, P.Y, BRLoot::WaterZ), ECC_Visibility, Params))
			{
				return false;
			}
			if (Hit.ImpactNormal.Z < 0.93f || Hit.ImpactPoint.Z < BRLoot::WaterZ + 150.f)
			{
				return false;
			}
			const bool bTerrain = Hit.GetActor() && Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"));
			if (!bTerrain && Hit.GetComponent() && Hit.GetComponent()->Bounds.BoxExtent.Z > 250.f)
			{
				return false;
			}
			MinZ = FMath::Min(MinZ, static_cast<float>(Hit.ImpactPoint.Z));
			MaxZ = FMath::Max(MaxZ, static_cast<float>(Hit.ImpactPoint.Z));
		}
	}
	if (MaxZ - MinZ > 110.f)
	{
		return false;
	}
	const FVector Centre(XY.X, XY.Y, MaxZ + HalfSize.Z + 60.f);
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Vehicle);
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Centre, Rot.Quaternion(), Objects, FCollisionShape::MakeBox(HalfSize), Params);
	for (const FOverlapResult& O : Overlaps)
	{
		const AActor* A = O.GetActor();
		const FString Name = A ? A->GetClass()->GetName() : FString();
		if (A && !A->IsA<ABR_WeaponPickup>() && !A->IsA<ABR_ItemPickup>() && !Name.Contains(TEXT("Landscape")) && !Name.Contains(TEXT("Ocean")) && !Name.Contains(TEXT("Volume")) && !Name.Contains(TEXT("Trigger")) && !Name.Contains(TEXT("Sky")))
		{
			return false;
		}
	}
	OutGround = FVector(XY.X, XY.Y, MaxZ);
	return true;
}

int32 UBR_LootDirector::SpawnAround(const FVector2D& Centre, float Radius, int32 Count, FRandomStream& Rng)
{
	UWorld* World = GetWorld();
	int32 Placed = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		for (int32 Attempt = 0; Attempt < 8; ++Attempt)
		{
			const float Angle = Rng.FRandRange(0.f, 2.f * PI);
			const float Dist = Radius * FMath::Sqrt(Rng.FRand());
			const FVector2D XY = Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Dist;
			FVector Spot;
			if (!FindSpot(XY, Rng, Spot))
			{
				continue;
			}
			SpawnPile(Spot, true, Rng);
			++Placed;
			break;
		}
	}
	return Placed;
}

void UBR_LootDirector::SpawnPile(const FVector& Spot, bool bGun, FRandomStream& Rng)
{
	UWorld* World = GetWorld();
	auto Near = [&](float Min, float Max)
	{
		const float A = Rng.FRandRange(0.f, 2.f * PI);
		const float D = Rng.FRandRange(Min, Max);
		return Spot + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 30.f);
	};
	auto Drop = [&](int32 Item, int32 Stacks, const FVector& At)
	{
		if (const FBR_ItemSpec* ItemSpec = BRItems::Get(Item))
		{
			ABR_ItemPickup::SpawnDrop(World, Item, ItemSpec->PickupCount * Stacks, At, nullptr);
		}
	};
	// PUBG style: the gun lies empty with a stack of its ammo and a few other items around it.
	const int32 Gun = BRGuns::RandomLootIndex(Rng);
	const FBR_GunSpec* Spec = BRGuns::Get(Gun);
	if (bGun && Spec)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ABR_WeaponPickup* Pickup = World->SpawnActor<ABR_WeaponPickup>(ABR_WeaponPickup::StaticClass(), FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), Spot), Params))
		{
			Pickup->InitPickup(Gun, 0, 0);
		}
		Drop(BRItems::IndexOf(Spec->Ammo), Rng.FRand() < 0.5f ? 1 : 2, Near(40.f, 70.f));
		for (int32 E = Rng.RandRange(1, 2); E > 0; --E)
		{
			Drop(BRItems::RandomLootIndex(Rng), 1, Near(60.f, 120.f));
		}
		return;
	}
	for (int32 E = Rng.RandRange(2, 3); E > 0; --E)
	{
		Drop(BRItems::RandomLootIndex(Rng), 1, E == 1 ? Spot + FVector(0.f, 0.f, 30.f) : Near(40.f, 100.f));
	}
	if (Spec && Rng.FRand() < 0.6f)
	{
		Drop(BRItems::IndexOf(Spec->Ammo), 1, Near(40.f, 90.f));
	}
}

namespace BRLoot
{
	/** Big solid meshes that are not buildings. */
	bool IsBuildingMesh(const UStaticMesh* Mesh)
	{
		static const TCHAR* Skip[] = {
			TEXT("Rock"), TEXT("Cliff"), TEXT("Stone"), TEXT("Mountain"), TEXT("Boulder"), TEXT("Terrain"), TEXT("Road"), TEXT("Bridge"),
			TEXT("Tree"), TEXT("Pine"), TEXT("Palm"), TEXT("Foliage"), TEXT("Grass"), TEXT("Bush"), TEXT("Water"), TEXT("Ocean"), TEXT("Sky"),
			TEXT("Cloud"), TEXT("Fence"), TEXT("Ground"), TEXT("Landscape"), TEXT("Dune"), TEXT("Sand"), TEXT("Plane"), TEXT("Heli"), TEXT("Jet"),
			TEXT("Tank"), TEXT("Truck"), TEXT("Car"), TEXT("Ship"), TEXT("Boat"), TEXT("Container"), TEXT("Pipe"), TEXT("Runway"), TEXT("Decal") };
		const FString Name = Mesh->GetName();
		for (const TCHAR* S : Skip)
		{
			if (Name.Contains(S))
			{
				return false;
			}
		}
		return true;
	}
}

void UBR_LootDirector::FindIndoorSpots(const FBox& Building, TArray<FVector>& OutSpots) const
{
	UWorld* World = GetWorld();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRHouseLoot), true);
	const float Step = 170.f;
	const FVector Size = Building.GetSize();
	const int32 NX = FMath::Max(1, FMath::FloorToInt32((Size.X - 60.f) / Step));
	const int32 NY = FMath::Max(1, FMath::FloorToInt32((Size.Y - 60.f) / Step));
	const FVector2D Origin(Building.Min.X + (Size.X - (NX - 1) * Step) * 0.5f, Building.Min.Y + (Size.Y - (NY - 1) * Step) * 0.5f);
	static const FVector Dirs[] = { FVector(1.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f) };
	for (int32 ix = 0; ix < NX; ++ix)
	{
		for (int32 iy = 0; iy < NY; ++iy)
		{
			const FVector2D XY(Origin.X + ix * Step, Origin.Y + iy * Step);
			FVector From(XY.X, XY.Y, Building.Max.Z + 100.f);
			const FVector To(XY.X, XY.Y, Building.Min.Z - 150.f);
			// Walk down through roofs and floors; a floor with a ceiling a storey above it is a room.
			TOptional<float> Above;
			for (int32 Pass = 0; Pass < 8; ++Pass)
			{
				FHitResult Hit;
				if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params))
				{
					break;
				}
				const float Z = static_cast<float>(Hit.ImpactPoint.Z);
				if (Above.IsSet() && Hit.ImpactNormal.Z > 0.8f && Z > BRLoot::WaterZ + 60.f)
				{
					const float Headroom = Above.GetValue() - Z;
					if (Headroom > 220.f && Headroom < 700.f)
					{
						const FVector Eye = Hit.ImpactPoint + FVector(0.f, 0.f, 100.f);
						int32 Walls = 0;
						for (const FVector& D : Dirs)
						{
							FHitResult WallHit;
							Walls += World->LineTraceSingleByChannel(WallHit, Eye, Eye + D * 1500.f, ECC_Visibility, Params) ? 1 : 0;
						}
						if (Walls >= 3)
						{
							OutSpots.Add(Hit.ImpactPoint);
						}
					}
				}
				const bool bTerrain = Hit.GetActor() && Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"));
				if (bTerrain)
				{
					break;
				}
				Above = Z;
				From = Hit.ImpactPoint - FVector(0.f, 0.f, 8.f);
			}
		}
	}
}

int32 UBR_LootDirector::SpawnBuildingLoot(FRandomStream& Rng)
{
	UWorld* World = GetWorld();
	const float Density = CVarBRHouseLoot.GetValueOnGameThread();
	if (!World || Density <= 0.f)
	{
		return 0;
	}
	const double Start = FPlatformTime::Seconds();

	// Every large non-foliage mesh piece; pieces of one house are merged below.
	TArray<FBox> Pieces;
	auto Consider = [&](const UStaticMesh* Mesh, const FBox& Box)
	{
		const FVector Size = Box.GetSize();
		if (Size.X >= 300.f && Size.Y >= 300.f && Size.Z >= 250.f && Size.Z <= 4000.f && Size.X <= 8000.f && Size.Y <= 8000.f && BRLoot::IsBuildingMesh(Mesh))
		{
			Pieces.Add(Box);
		}
	};
	for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
	{
		UStaticMeshComponent* Comp = *It;
		UStaticMesh* Mesh = Comp->GetStaticMesh();
		const AActor* Owner = Comp->GetOwner();
		if (Comp->GetWorld() != World || !Mesh || !Owner || Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision
			|| Owner->GetClass()->GetName().Contains(TEXT("Foliage")) || Owner->IsA<ABR_WeaponPickup>() || Owner->IsA<ABR_ItemPickup>())
		{
			continue;
		}
		if (const UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp))
		{
			const FBox Local = Mesh->GetBoundingBox();
			for (int32 i = 0; i < ISM->GetInstanceCount(); ++i)
			{
				FTransform T;
				if (ISM->GetInstanceTransform(i, T, true))
				{
					Consider(Mesh, Local.TransformBy(T));
				}
			}
		}
		else
		{
			Consider(Mesh, Comp->Bounds.GetBox());
		}
	}

	// Greedy merge of touching pieces into buildings, via a coarse spatial hash.
	TArray<FBox> Buildings;
	TMap<FIntPoint, TArray<int32>> Cells;
	const float Cell = 3000.f;
	auto CellsOf = [Cell](const FBox& B, TArray<FIntPoint>& Out)
	{
		Out.Reset();
		for (int32 x = FMath::FloorToInt32(B.Min.X / Cell); x <= FMath::FloorToInt32(B.Max.X / Cell); ++x)
		{
			for (int32 y = FMath::FloorToInt32(B.Min.Y / Cell); y <= FMath::FloorToInt32(B.Max.Y / Cell); ++y)
			{
				Out.Add(FIntPoint(x, y));
			}
		}
	};
	TArray<FIntPoint> Touch;
	for (const FBox& Piece : Pieces)
	{
		const FBox Grown = Piece.ExpandBy(FVector(60.f, 60.f, 0.f));
		CellsOf(Grown, Touch);
		int32 Into = INDEX_NONE;
		for (const FIntPoint& C : Touch)
		{
			if (const TArray<int32>* List = Cells.Find(C))
			{
				for (int32 Index : *List)
				{
					if (Buildings[Index].Intersect(Grown))
					{
						Into = Index;
						break;
					}
				}
			}
			if (Into != INDEX_NONE)
			{
				break;
			}
		}
		if (Into == INDEX_NONE)
		{
			Into = Buildings.Add(Piece);
		}
		else
		{
			Buildings[Into] += Piece;
		}
		CellsOf(Buildings[Into], Touch);
		for (const FIntPoint& C : Touch)
		{
			Cells.FindOrAdd(C).AddUnique(Into);
		}
	}

	int32 Houses = 0;
	int32 Piles = 0;
	TArray<FVector> Spots;
	for (const FBox& Building : Buildings)
	{
		const FVector Size = Building.GetSize();
		if (Size.X > 9000.f || Size.Y > 9000.f)
		{
			continue;
		}
		Spots.Reset();
		FindIndoorSpots(Building, Spots);
		if (Spots.Num() == 0)
		{
			continue;
		}
		++Houses;
		// Roughly one pile per small room's worth of floor, never fewer than three in a house.
		const int32 Want = FMath::Max(1, FMath::RoundToInt32(FMath::Clamp(Spots.Num() / 3.f, 3.f, 10.f) * Density));
		TArray<FVector> Chosen;
		for (int32 Attempt = 0; Attempt < Want * 6 && Chosen.Num() < Want && Spots.Num() > 0; ++Attempt)
		{
			const FVector Candidate = Spots[Rng.RandRange(0, Spots.Num() - 1)];
			bool bClear = true;
			for (const FVector& C : Chosen)
			{
				bClear &= FVector::DistSquared(C, Candidate) > FMath::Square(300.f);
			}
			if (bClear)
			{
				Chosen.Add(Candidate);
			}
		}
		for (int32 i = 0; i < Chosen.Num(); ++i)
		{
			// Every house has at least one gun; the rest of the piles are split between guns and supplies.
			SpawnPile(Chosen[i], i == 0 || Rng.FRand() < 0.45f, Rng);
		}
		Piles += Chosen.Num();
		BRLoot::HousePiles.Add(Chosen[0]);
	}
	UE_LOG(LogTemp, Display, TEXT("BR Loot: %d mesh pieces -> %d buildings, %d with rooms, %d loot piles in %.2fs"),
		Pieces.Num(), Buildings.Num(), Houses, Piles, FPlatformTime::Seconds() - Start);
	return Piles;
}

int32 UBR_LootDirector::SpawnContainerLoot(FRandomStream& Rng)
{
	UWorld* World = GetWorld();
	const float Density = CVarBRHouseLoot.GetValueOnGameThread();
	if (!World || Density <= 0.f)
	{
		return 0;
	}
	// Shipping-container sized boxes: a long side, a short side and a single storey of height.
	TArray<FBox> Boxes;
	auto Consider = [&](const UStaticMesh* Mesh, const FBox& Box)
	{
		const FVector Size = Box.GetSize();
		const double Long = FMath::Max(Size.X, Size.Y);
		const double Short = FMath::Min(Size.X, Size.Y);
		// Container kits in Iron Harbour are not consistent: some are named
		// Containers and some include a raised frame/stack in their bounds.
		// Accept the full family, while keeping the footprint narrow enough not to
		// classify buildings as containers.
		if (Mesh->GetName().Contains(TEXT("Container")) && Long >= 400.0 && Long <= 1800.0 && Short >= 160.0 && Short <= 800.0 && Size.Z >= 140.0 && Size.Z <= 900.0)
		{
			Boxes.Add(Box);
		}
	};
	for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
	{
		UStaticMeshComponent* Comp = *It;
		UStaticMesh* Mesh = Comp->GetStaticMesh();
		if (Comp->GetWorld() != World || !Mesh || !Comp->GetOwner() || Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}
		if (const UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp))
		{
			const FBox Local = Mesh->GetBoundingBox();
			for (int32 i = 0; i < ISM->GetInstanceCount(); ++i)
			{
				FTransform T;
				if (ISM->GetInstanceTransform(i, T, true))
				{
					Consider(Mesh, Local.TransformBy(T));
				}
			}
		}
		else
		{
			Consider(Mesh, Comp->Bounds.GetBox());
		}
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRContainerLoot), true);
	const FCollisionShape Probe = FCollisionShape::MakeSphere(40.f);
	int32 Top = 0;
	int32 Inside = 0;
	for (const FBox& Box : Boxes)
	{
		const FVector C = Box.GetCenter();
		// Roof, unless another container sits on it.
		if (Rng.FRand() < 0.25f * Density)
		{
			FHitResult Hit;
			const FVector2D Off(Rng.FRandRange(-0.25f, 0.25f) * Box.GetSize().X, Rng.FRandRange(-0.25f, 0.25f) * Box.GetSize().Y);
			const FVector From(C.X + Off.X, C.Y + Off.Y, Box.Max.Z + 600.f);
			if (World->LineTraceSingleByChannel(Hit, From, FVector(From.X, From.Y, Box.Min.Z), ECC_Visibility, Params)
				&& Hit.ImpactNormal.Z > 0.7f && FMath::Abs(Hit.ImpactPoint.Z - Box.Max.Z) < 40.f && Hit.ImpactPoint.Z > BRLoot::WaterZ + 60.f)
			{
				SpawnPile(Hit.ImpactPoint, Rng.FRand() < 0.5f, Rng);
				++Top;
			}
		}
		// Floor of an open (hollow) container.
		if (Rng.FRand() < 0.4f * Density)
		{
			const FVector Mid(C.X, C.Y, Box.Min.Z + 100.f);
			FHitResult Floor;
			if (!World->OverlapAnyTestByChannel(Mid, FQuat::Identity, ECC_Visibility, Probe, Params)
				&& World->LineTraceSingleByChannel(Floor, Mid, FVector(Mid.X, Mid.Y, Box.Min.Z - 60.f), ECC_Visibility, Params)
				&& Floor.ImpactNormal.Z > 0.7f && Floor.ImpactPoint.Z < Box.Min.Z + 60.f)
			{
				SpawnPile(Floor.ImpactPoint, Rng.FRand() < 0.6f, Rng);
				++Inside;
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("BR Loot: %d containers, %d roof piles, %d inside piles"), Boxes.Num(), Top, Inside);
	return Top + Inside;
}

bool UBR_LootDirector::FindSpot(const FVector2D& XY, FRandomStream& Rng, FVector& OutLocation) const
{
	UWorld* World = GetWorld();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRLootTrace), true);
	FVector From(XY.X, XY.Y, 60000.f);
	const FVector To(XY.X, XY.Y, BRLoot::WaterZ - 2000.f);

	// Walk down through roofs and floors; the last hit is the terrain.
	TArray<FHitResult, TInlineAllocator<8>> Floors;
	for (int32 Pass = 0; Pass < 8; ++Pass)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params))
		{
			break;
		}
		if (Hit.ImpactNormal.Z > 0.75f)
		{
			Floors.Add(Hit);
		}
		const bool bTerrain = Hit.GetActor() && Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"));
		if (bTerrain)
		{
			break;
		}
		From = Hit.ImpactPoint - FVector(0.f, 0.f, 8.f);
	}
	if (Floors.Num() == 0)
	{
		return false;
	}
	const FHitResult& Ground = Floors.Last();
	if (Ground.ImpactPoint.Z < BRLoot::WaterZ + 60.f)
	{
		return false;
	}
	// Prefer the lowest floor inside a building (just above the terrain, under a roof).
	if (Floors.Num() >= 2 && Rng.FRand() < 0.75f)
	{
		const FHitResult& Inside = Floors[Floors.Num() - 2];
		const float Above = static_cast<float>(Inside.ImpactPoint.Z - Ground.ImpactPoint.Z);
		if (Above > 5.f && Above < 700.f)
		{
			OutLocation = Inside.ImpactPoint;
			return true;
		}
	}
	OutLocation = Ground.ImpactPoint;
	return true;
}

namespace BRLootDebug
{
	void TpHouse(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || BRLoot::HousePiles.Num() == 0)
		{
			return;
		}
		const int32 Index = FMath::Abs(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0) % BRLoot::HousePiles.Num();
		const FVector Pile = BRLoot::HousePiles[Index];
		const FVector Offset = FRotator(0.f, Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f, 0.f).Vector() * 180.f;
		Pawn->TeleportTo(Pile + Offset + FVector(0.f, 0.f, 100.f), (-Offset).Rotation());
		PC->SetControlRotation(FRotator(-20.f, (-Offset).Rotation().Yaw, 0.f));
		UE_LOG(LogTemp, Display, TEXT("BR Loot: teleported to house pile %d of %d at %s"), Index, BRLoot::HousePiles.Num(), *Pile.ToString());
	}

	static FAutoConsoleCommandWithWorldAndArgs TpHouseCmd(TEXT("BR.TpHouseLoot"), TEXT("BR.TpHouseLoot [index] [yaw]: stand beside the first loot pile of a house"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TpHouse));

	void SpawnHere(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UBR_LootDirector* Director = World ? World->GetSubsystem<UBR_LootDirector>() : nullptr;
		if (!Pawn || !Director)
		{
			return;
		}
		FRandomStream Rng(FPlatformTime::Cycles());
		const int32 Count = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 10;
		const FVector L = Pawn->GetActorLocation();
		Director->SpawnAround(FVector2D(L.X, L.Y), Args.Num() > 1 ? FCString::Atof(*Args[1]) : 1500.f, Count, Rng);
	}

	static FAutoConsoleCommandWithWorldAndArgs SpawnCmd(TEXT("BR.SpawnLoot"), TEXT("BR.SpawnLoot [count] [radius]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnHere));

	/** Every static mesh placement (component or instance) whose bounds centre is inside the XY circle. */
	void ForEachMeshNear(UWorld* World, const FVector2D& C, float R, TFunctionRef<void(const UStaticMesh*, const FBox&, const AActor*)> Fn)
	{
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* Comp = *It;
			const UStaticMesh* Mesh = Comp->GetStaticMesh();
			if (Comp->GetWorld() != World || !Mesh || !Comp->GetOwner())
			{
				continue;
			}
			if (const UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp))
			{
				if (!ISM->Bounds.GetBox().ExpandBy(R).IsInsideXY(FVector(C.X, C.Y, 0.f)))
				{
					continue;
				}
				const FBox Local = Mesh->GetBoundingBox();
				for (int32 i = 0; i < ISM->GetInstanceCount(); ++i)
				{
					FTransform T;
					if (ISM->GetInstanceTransform(i, T, true) && FVector2D::Distance(FVector2D(T.GetLocation()), C) < R)
					{
						Fn(Mesh, Local.TransformBy(T), Comp->GetOwner());
					}
				}
			}
			else if (FVector2D::Distance(FVector2D(Comp->Bounds.Origin), C) < R)
			{
				Fn(Mesh, Comp->Bounds.GetBox(), Comp->GetOwner());
			}
		}
	}

	void MeshesNear(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 3)
		{
			return;
		}
		TMap<FString, int32> Counts;
		TMap<FString, FString> Sizes;
		ForEachMeshNear(World, FVector2D(FCString::Atof(*Args[0]), FCString::Atof(*Args[1])), FCString::Atof(*Args[2]),
			[&](const UStaticMesh* Mesh, const FBox& Box, const AActor* Owner)
			{
				const FString Key = Mesh->GetName() + TEXT(" @") + Owner->GetClass()->GetName();
				Counts.FindOrAdd(Key)++;
				Sizes.FindOrAdd(Key) = Box.GetSize().ToCompactString() + TEXT(" at ") + Box.GetCenter().ToCompactString();
			});
		Counts.ValueSort([](int32 A, int32 B) { return A > B; });
		for (const TPair<FString, int32>& P : Counts)
		{
			UE_LOG(LogTemp, Display, TEXT("BR mesh: %4d  %s  size %s"), P.Value, *P.Key, *Sizes[P.Key]);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs MeshesNearCmd(TEXT("BR.MeshesNear"), TEXT("BR.MeshesNear X Y Radius: log static meshes placed there"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MeshesNear));

	void TpMesh(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || Args.Num() < 1)
		{
			return;
		}
		const int32 Want = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0;
		const float Dist = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 500.f;
		const FVector2D Near = Args.Num() > 4 ? FVector2D(FCString::Atof(*Args[3]), FCString::Atof(*Args[4])) : FVector2D(Pawn->GetActorLocation());
		TArray<FBox> Found;
		ForEachMeshNear(World, Near, 40000.f, [&](const UStaticMesh* Mesh, const FBox& Box, const AActor* Owner)
		{
			if (Mesh->GetName().Contains(Args[0]) || Owner->GetClass()->GetName().Contains(Args[0]))
			{
				Found.Add(Box);
			}
		});
		Found.Sort([&](const FBox& A, const FBox& B) { return FVector2D::DistSquared(FVector2D(A.GetCenter()), Near) < FVector2D::DistSquared(FVector2D(B.GetCenter()), Near); });
		if (Found.Num() == 0)
		{
			UE_LOG(LogTemp, Display, TEXT("BR mesh: no %s near"), *Args[0]);
			return;
		}
		const FBox Box = Found[FMath::Clamp(Want, 0, Found.Num() - 1)];
		const FVector Size = Box.GetSize();
		// Stand off the long side, facing the middle.
		const FVector Side = Size.X > Size.Y ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f);
		const float Half = static_cast<float>(Size.X > Size.Y ? Size.Y : Size.X) * 0.5f;
		FVector At = Box.GetCenter() + Side * (Half + Dist);
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BRTpMesh), false, Pawn);
		if (World->LineTraceSingleByChannel(Hit, FVector(At.X, At.Y, Box.Min.Z + 150.f), FVector(At.X, At.Y, Box.Min.Z - 2000.f), ECC_Pawn, Q))
		{
			At.Z = Hit.ImpactPoint.Z + 100.f;
		}
		Pawn->TeleportTo(At, (-Side).Rotation());
		PC->SetControlRotation(FRotator(-5.f, (-Side).Rotation().Yaw, 0.f));
		UE_LOG(LogTemp, Display, TEXT("BR mesh: %d of %d, size %s, teleported to %s"), Want, Found.Num(), *Size.ToCompactString(), *At.ToCompactString());
	}

	static FAutoConsoleCommandWithWorldAndArgs TpMeshCmd(TEXT("BR.TpMesh"), TEXT("BR.TpMesh Name [index] [dist] [X Y]: stand in front of a placed mesh"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TpMesh));
}
