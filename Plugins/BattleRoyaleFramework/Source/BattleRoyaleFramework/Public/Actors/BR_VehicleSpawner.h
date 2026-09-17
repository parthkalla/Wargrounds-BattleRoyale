#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Shared/BR_Enums.h"
#include "BR_VehicleSpawner.generated.h"

class ABR_VehicleBase;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_VehicleSpawner : public AActor
{
	GENERATED_BODY()

public:
	ABR_VehicleSpawner();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Vehicle")
	void SpawnVehicle();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	TSubclassOf<ABR_VehicleBase> VehicleClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	EBR_VehicleType VehicleType = EBR_VehicleType::Car;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	bool bSpawnOnlyInWarGrounds = true;
};
