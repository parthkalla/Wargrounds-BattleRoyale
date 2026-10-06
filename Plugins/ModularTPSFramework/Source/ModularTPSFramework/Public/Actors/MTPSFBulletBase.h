#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFBulletBase.generated.h"

class UProjectileMovementComponent;
class UPrimitiveComponent;
class USphereComponent;
class UStaticMeshComponent;
class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnBulletHitTrace, const FHitResult&, HitTrace);

UCLASS(BlueprintType, Blueprintable)
class MODULARTPSFRAMEWORK_API AMTPSFBulletBase : public AActor
{
	GENERATED_BODY()

public:
	AMTPSFBulletBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet")
	TObjectPtr<USphereComponent> CollisionComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet")
	TObjectPtr<UStaticMeshComponent> VisualMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	float InitialLifeSpanSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	bool bDestroyOnImpact = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage")
	float BulletDamage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage")
	float HeadshotMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage")
	FName DamageTypeId = TEXT("Bullet");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage")
	bool bDispatchInterfaceDamage = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage")
	EMTPSFEngineDamageMode EngineDamageMode = EMTPSFEngineDamageMode::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage")
	TSoftClassPtr<UDamageType> EngineDamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialInnerRadius = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialOuterRadius = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialMinimumDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Damage|Radial", meta = (ClampMin = "0.0"))
	float RadialDamageFalloff = 1.0f;

	UPROPERTY(BlueprintAssignable, Category = "Bullet")
	FMTPSFOnBulletHitTrace OnBulletHitTrace;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet|Trace")
	FHitResult LastHitTrace;

	UFUNCTION(BlueprintCallable, Category = "Bullet")
	virtual void InitializeBullet(const FVector& Direction, float InitialSpeed, float InDamage, float InHeadshotMultiplier, FName InDamageTypeId, AActor* InDamageInstigator);

	UFUNCTION(BlueprintCallable, Category = "Bullet")
	virtual void InitializeBulletFromShotRequest(const FMTPSFShotRequest& ShotRequest);

	UFUNCTION(BlueprintCallable, Category = "Bullet|Trace")
	bool GetLastHitTrace(FHitResult& OutHitTrace) const;

	UFUNCTION(BlueprintPure, Category = "Bullet")
	AActor* GetDamageInstigator() const { return DamageInstigatorActor.Get(); }

	UFUNCTION(BlueprintImplementableEvent, Category = "Bullet")
	void BP_OnBulletInitialized(const FVector& Direction, float Speed);

	UFUNCTION(BlueprintImplementableEvent, Category = "Bullet")
	void BP_OnBulletImpact(const FHitResult& HitResult);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBulletHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& HitResult);

	float DispatchConfiguredDamage(const FHitResult& HitResult);

	TWeakObjectPtr<AActor> DamageInstigatorActor;
	bool bHasLastHitTrace = false;
};
