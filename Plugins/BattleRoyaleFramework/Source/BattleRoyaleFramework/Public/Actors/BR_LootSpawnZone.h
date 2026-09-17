#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Shared/BR_Enums.h"
#include "BR_LootSpawnZone.generated.h"

class UDA_BR_LootItem;
class ALootPickup;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_LootSpawnZone : public AActor
{
	GENERATED_BODY()

public:
	ABR_LootSpawnZone();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Loot")
	void SpawnLoot();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	TArray<TObjectPtr<UDA_BR_LootItem>> LootTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	int32 SpawnCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	FVector BoxExtent = FVector(1000.f, 1000.f, 200.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	TSubclassOf<ALootPickup> PickupClass;
};
