#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BR_LootDirector.generated.h"

/** Scatters gun pickups through every named area of the battle map when a match world starts. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_LootDirector : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Named map areas as (X, Y, radius, loot weight), used e.g. by bots to pick drop spots. */
	static void GetAreas(TArray<FVector4>& OutAreas);

	/** Spawns loot around one point; returns how many pickups were placed. */
	int32 SpawnAround(const FVector2D& Centre, float Radius, int32 Count, FRandomStream& Rng);

	/** Places an aircraft on open flat ground near the point; returns false if no clear spot was found. */
	bool SpawnAircraft(bool bJet, const FVector2D& Centre, float Radius, FRandomStream& Rng);

	/** Finds every building on the map and fills its rooms with loot piles; returns the number of piles. */
	int32 SpawnBuildingLoot(FRandomStream& Rng);
	/** Loot on the roofs of shipping containers and on the floor of open ones. */
	int32 SpawnContainerLoot(FRandomStream& Rng);

private:
	/** One loot pile at a floor spot: a gun with its ammo and extras, or just a few items. */
	void SpawnPile(const FVector& Spot, bool bGun, FRandomStream& Rng);
	/** Indoor floor spots (roof above, walls around) inside a building's bounds. */
	void FindIndoorSpots(const FBox& Building, TArray<FVector>& OutSpots) const;
	bool FindSpot(const FVector2D& XY, FRandomStream& Rng, FVector& OutLocation) const;
	bool FindFlatClearing(const FVector2D& XY, float Yaw, const FVector& HalfSize, FVector& OutGround) const;
};
