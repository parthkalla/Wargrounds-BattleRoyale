#include "Actors/BR_VehicleSpawner.h"
#include "Game/BR_GameState.h"
#include "Vehicles/BR_VehicleBase.h"
#include "Vehicles/BR_VehicleTank.h"
#include "Vehicles/BR_VehicleHelicopter.h"
#include "Vehicles/BR_VehicleFighterJet.h"

ABR_VehicleSpawner::ABR_VehicleSpawner()
{
	bReplicates = false;
}

void ABR_VehicleSpawner::SpawnVehicle()
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}

	if (bSpawnOnlyInWarGrounds)
	{
		if (const ABR_GameState* GS = GetWorld()->GetGameState<ABR_GameState>())
		{
			if (GS->GameModeType != EBR_GameModeType::WarGrounds)
			{
				return;
			}
		}
	}

	UClass* ClassToSpawn = VehicleClass.Get();
	if (!ClassToSpawn)
	{
		switch (VehicleType)
		{
		case EBR_VehicleType::Tank: ClassToSpawn = ABR_Vehicle_Tank::StaticClass(); break;
		case EBR_VehicleType::Helicopter: ClassToSpawn = ABR_Vehicle_Helicopter::StaticClass(); break;
		case EBR_VehicleType::FighterJet: ClassToSpawn = ABR_Vehicle_FighterJet::StaticClass(); break;
		default: ClassToSpawn = ABR_VehicleBase::StaticClass(); break;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	GetWorld()->SpawnActor<ABR_VehicleBase>(ClassToSpawn, GetActorTransform(), Params);
}
