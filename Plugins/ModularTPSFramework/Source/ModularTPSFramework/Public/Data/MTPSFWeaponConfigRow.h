#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFWeaponConfigRow.generated.h"

class UDA_WeaponAnimationSet;
class UDA_WeaponAttachmentSet;
class UDA_WeaponBehaviorConfig;
class UDA_WeaponEffectsConfig;

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFWeaponConfigRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EMTPSFWeaponSlot DefaultSlot = EMTPSFWeaponSlot::PrimaryA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EMTPSFSecondaryWeaponType SecondaryType = EMTPSFSecondaryWeaponType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.0"))
	float EquipTimeSeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.0"))
	float UnequipTimeSeconds = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 MagazineSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 MaxReserveAmmo = 120;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftClassPtr<AActor> WeaponActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UDA_WeaponBehaviorConfig> BehaviorConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UDA_WeaponAnimationSet> AnimationSet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UDA_WeaponEffectsConfig> EffectsConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UDA_WeaponAttachmentSet> AttachmentSet;
};
