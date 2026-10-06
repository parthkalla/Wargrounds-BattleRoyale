#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/MTPSFTypes.h"
#include "DA_WeaponBehaviorConfig.generated.h"

class UMTPSFFireModePolicy;
class UDamageType;

UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_WeaponBehaviorConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	EMTPSFFireType FireType = EMTPSFFireType::Hitscan;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	bool bAutomatic = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "1.0"))
	float FireRateRPM = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "1"))
	int32 PelletsPerShot = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "1"))
	int32 AmmoPerShot = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	FName DamageTypeId = TEXT("Bullet");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float Damage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float HeadshotMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	bool bDispatchInterfaceDamage = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	EMTPSFEngineDamageMode EngineDamageMode = EMTPSFEngineDamageMode::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSoftClassPtr<UDamageType> EngineDamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialInnerRadius = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialOuterRadius = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialMinimumDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialDamageFalloff = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float Range = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float BaseSpreadDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	TSoftClassPtr<UMTPSFFireModePolicy> FirePolicyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	TSoftClassPtr<AActor> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Projectile")
	float ProjectileInitialSpeed = 2500.0f;
};
