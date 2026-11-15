#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFFireModePolicy.generated.h"

class UDA_WeaponBehaviorConfig;
class AController;

UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class MODULARTPSFRAMEWORK_API UMTPSFFireModePolicy : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Fire")
	void InitializePolicy(UDA_WeaponBehaviorConfig* InBehaviorConfig);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Fire")
	bool CanFire(const FMTPSFShotRequest& ShotRequest) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Fire")
	void ExecuteFire(const FMTPSFShotRequest& ShotRequest, FMTPSFShotResult& OutResult);

protected:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Fire")
	TObjectPtr<UDA_WeaponBehaviorConfig> BehaviorConfig = nullptr;

	float ResolveDamageForHit(const FMTPSFShotRequest& ShotRequest, const FHitResult& HitResult) const;
	AController* ResolveInstigatorController(const FMTPSFShotRequest& ShotRequest) const;
	float DispatchConfiguredDamage(const FMTPSFShotRequest& ShotRequest, const FHitResult& HitResult) const;
};

UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class MODULARTPSFRAMEWORK_API UMTPSFFireModePolicy_Hitscan : public UMTPSFFireModePolicy
{
	GENERATED_BODY()

public:
	virtual void ExecuteFire_Implementation(const FMTPSFShotRequest& ShotRequest, FMTPSFShotResult& OutResult) override;
};

UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class MODULARTPSFRAMEWORK_API UMTPSFFireModePolicy_Projectile : public UMTPSFFireModePolicy
{
	GENERATED_BODY()

public:
	virtual void ExecuteFire_Implementation(const FMTPSFShotRequest& ShotRequest, FMTPSFShotResult& OutResult) override;
};
