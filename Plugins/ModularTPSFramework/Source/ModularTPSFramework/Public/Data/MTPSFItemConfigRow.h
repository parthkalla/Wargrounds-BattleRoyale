#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFItemConfigRow.generated.h"

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFItemConfigRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EMTPSFItemType ItemType = EMTPSFItemType::Generic;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bStackable = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStackSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FGameplayTagContainer ItemTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponIntegration")
	FName LinkedWeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponIntegration")
	EMTPSFWeaponSlot PreferredWeaponSlot = EMTPSFWeaponSlot::PrimaryA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeaponIntegration")
	bool bAutoEquipOnAdd = false;
};
