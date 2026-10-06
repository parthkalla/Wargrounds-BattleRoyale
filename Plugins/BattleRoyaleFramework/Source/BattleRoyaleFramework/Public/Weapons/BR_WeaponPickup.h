#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_WeaponPickup.generated.h"

class USkeletalMeshComponent;
class USceneComponent;
class UPointLightComponent;

/** A gun lying in the world. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_WeaponPickup : public AActor
{
	GENERATED_BODY()

public:
	ABR_WeaponPickup();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Server only. */
	void InitPickup(int32 InGunIndex, int32 InMag, int32 InReserve);

	/** Server only; false if already taken or out of reach. */
	bool TryClaim(APawn* Claimant);

	int32 GetGunIndex() const { return GunIndex; }
	int32 GetMag() const { return Mag; }
	int32 GetReserve() const { return Reserve; }

	static constexpr float PickupRange = 260.f;

protected:
	UFUNCTION()
	void OnRep_Gun();

	void RefreshVisual();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(ReplicatedUsing = OnRep_Gun)
	int32 GunIndex = INDEX_NONE;

	UPROPERTY(Replicated)
	int32 Mag = 0;

	UPROPERTY(Replicated)
	int32 Reserve = 0;

	bool bClaimed = false;
};

/** Short-lived visual bullet streak. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_Tracer : public AActor
{
	GENERATED_BODY()

public:
	ABR_Tracer();
	virtual void Tick(float DeltaSeconds) override;
	void Init(const FVector& InStart, const FVector& InEnd);

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Streak;

	FVector Start = FVector::ZeroVector;
	FVector Dir = FVector::ForwardVector;
	float Length = 0.f;
	float Travel = 0.f;
	float Speed = 60000.f;
	float StreakLength = 450.f;
};
