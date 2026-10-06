#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DA_GrenadeDefinition.generated.h"

class UDamageType;
class UFXSystemAsset;

/** Data-driven grenade type (spawn class + tuning). Pair with FMTPSFGrenadeConfigRow in a DataTable. */
UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_GrenadeDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FName GrenadeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSoftClassPtr<AActor> GrenadeActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throw", meta = (ClampMin = "0.0"))
	float ThrowSpeed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throw")
	float ProjectileGravityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throw", meta = (ClampMin = "0.0"))
	float ProjectileRadius = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fuse", meta = (ClampMin = "0.0"))
	float FuseSeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float DamageRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0"))
	float BaseDamage = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UDamageType> DamageType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FX")
	TSoftObjectPtr<UFXSystemAsset> ExplosionFx;
};
