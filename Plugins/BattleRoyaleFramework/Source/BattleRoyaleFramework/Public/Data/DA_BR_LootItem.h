#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Shared/BR_Enums.h"
#include "DA_BR_LootItem.generated.h"

class UDA_BR_WeaponStats;

UCLASS(BlueprintType, Blueprintable)
class BATTLEROYALEFRAMEWORK_API UDA_BR_LootItem : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	FName LootId = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	EBR_LootType LootType = EBR_LootType::Weapon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	float SpawnWeight = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	TSoftObjectPtr<UDA_BR_WeaponStats> WeaponStats;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	EBR_PowerType PowerType = EBR_PowerType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	TSubclassOf<AActor> PickupActorClass;
};
