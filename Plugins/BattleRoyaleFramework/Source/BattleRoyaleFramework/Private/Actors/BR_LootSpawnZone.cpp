#include "Actors/BR_LootSpawnZone.h"
#include "Actors/BR_LootPickup.h"
#include "Data/DA_BR_LootItem.h"

ABR_LootSpawnZone::ABR_LootSpawnZone()
{
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = false;
}

void ABR_LootSpawnZone::SpawnLoot()
{
	if (!HasAuthority() || LootTable.IsEmpty() || !GetWorld())
	{
		return;
	}

	UClass* ClassToSpawn = PickupClass ? PickupClass.Get() : ALootPickup::StaticClass();
	for (int32 i = 0; i < SpawnCount; ++i)
	{
		float TotalWeight = 0.f;
		for (UDA_BR_LootItem* Item : LootTable)
		{
			if (Item)
			{
				TotalWeight += Item->SpawnWeight;
			}
		}
		if (TotalWeight <= 0.f)
		{
			break;
		}

		float Roll = FMath::FRandRange(0.f, TotalWeight);
		UDA_BR_LootItem* Chosen = nullptr;
		for (UDA_BR_LootItem* Item : LootTable)
		{
			if (!Item)
			{
				continue;
			}
			Roll -= Item->SpawnWeight;
			if (Roll <= 0.f)
			{
				Chosen = Item;
				break;
			}
		}
		if (!Chosen)
		{
			continue;
		}

		const FVector Offset(
			FMath::FRandRange(-BoxExtent.X, BoxExtent.X),
			FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y),
			0.f);
		FVector SpawnLoc = GetActorLocation() + Offset;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, SpawnLoc + FVector(0, 0, 500), SpawnLoc - FVector(0, 0, 2000), ECC_WorldStatic))
		{
			SpawnLoc = Hit.ImpactPoint + FVector(0, 0, 10);
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ALootPickup* Pickup = GetWorld()->SpawnActor<ALootPickup>(ClassToSpawn, SpawnLoc, FRotator::ZeroRotator, Params))
		{
			Pickup->InitializeLoot(Chosen, 1);
		}
	}
}
