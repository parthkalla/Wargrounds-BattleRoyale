#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "DA_WeaponEffectsConfig.generated.h"

class UCameraShakeBase;
class UFXSystemAsset;
class USoundBase;

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFImpactEffectRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	FName ActorTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	TEnumAsByte<EPhysicalSurface> SurfaceType = SurfaceType_Default;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	TSoftObjectPtr<UFXSystemAsset> ImpactFx;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	TSoftObjectPtr<USoundBase> ImpactSound;
};

UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_WeaponEffectsConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	FName MuzzleSocketName = TEXT("Muzzle");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TSoftObjectPtr<UFXSystemAsset> MuzzleFx;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TSoftObjectPtr<UFXSystemAsset> ImpactFx;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TSoftObjectPtr<USoundBase> ImpactSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TSoftObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TSoftObjectPtr<USoundBase> DryFireSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TSoftClassPtr<UCameraShakeBase> FireCameraShake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects|ImpactRules")
	TArray<FMTPSFImpactEffectRule> ImpactRules;
};
