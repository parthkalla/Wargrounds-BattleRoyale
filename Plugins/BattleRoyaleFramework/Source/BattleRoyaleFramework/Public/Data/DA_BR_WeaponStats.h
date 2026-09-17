#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Shared/BR_Enums.h"
#include "DA_BR_WeaponStats.generated.h"

UCLASS(BlueprintType, meta = (DisplayName = "BR Weapon Stats"))
class BATTLEROYALEFRAMEWORK_API UDA_BR_WeaponStats : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float BaseDamage = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float HeadshotMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float FireRate = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	int32 MagazineSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float ReloadDuration = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float MaxRange = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float SpreadDegrees = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EBR_FireMode FireMode = EBR_FireMode::Hitscan;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EBR_WeaponSlot PreferredSlot = EBR_WeaponSlot::Primary1;
};
