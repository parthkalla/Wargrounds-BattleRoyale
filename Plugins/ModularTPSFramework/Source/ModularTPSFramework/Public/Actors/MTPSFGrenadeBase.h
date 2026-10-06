#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MTPSFGrenadeBase.generated.h"

class UDA_GrenadeDefinition;
class UDamageType;
class UFXSystemAsset;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/**
 * Base replicated grenade: flies with ProjectileMovement, arms fuse on spawn, explodes with radial damage + optional Niagara/FX asset.
 * Tune mesh/collision in Blueprint subclasses; drive parameters from UDA_GrenadeDefinition.
 */
UCLASS(Blueprintable, BlueprintType)
class MODULARTPSFRAMEWORK_API AMTPSFGrenadeBase : public AActor
{
	GENERATED_BODY()

public:
	AMTPSFGrenadeBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Copy tuning from a definition (typically server-side right after spawn). */
	UFUNCTION(BlueprintCallable, Category = "Grenade")
	void ApplyDefinition(const UDA_GrenadeDefinition* Definition);

	UFUNCTION(BlueprintNativeEvent, Category = "Grenade")
	void Explode();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade|Components")
	TObjectPtr<USphereComponent> CollisionComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade|Components")
	TObjectPtr<UStaticMeshComponent> MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grenade|Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMove;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Grenade")
	float FuseSeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Grenade")
	float DamageRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Grenade")
	float BaseDamage = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Grenade")
	TSubclassOf<UDamageType> DamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade")
	TSoftObjectPtr<UFXSystemAsset> ExplosionFx;

protected:
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayExplosionFx(FVector Location);

	void ArmFuseTimer();
	void HandleFuseExpired();

	FTimerHandle FuseTimerHandle;
};
