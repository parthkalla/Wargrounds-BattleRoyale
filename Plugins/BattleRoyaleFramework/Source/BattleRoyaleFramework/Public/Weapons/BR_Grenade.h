#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_Grenade.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UFXSystemComponent;

enum class EBR_NadeType : uint8
{
	None,
	Frag,
	Molotov,
	Smoke
};

namespace BRNades
{
	BATTLEROYALEFRAMEWORK_API EBR_NadeType TypeOf(int32 Item);
	/** Effects and sounds used by thrown grenades (for background preloading). */
	BATTLEROYALEFRAMEWORK_API void GetAssetPaths(TArray<FSoftObjectPath>& Out);
	/** Seconds from pulling the pin to detonation (frag and smoke). */
	constexpr float FragFuse = 4.5f;
	constexpr float SmokeFuse = 2.f;
	constexpr float Gravity = -980.f;
}

/**
 * Thrown frag / molotov / smoke. Simulated on the server and replicated as movement plus a burst
 * state: frags explode (radial damage with line of sight), molotovs shatter into a burning area,
 * smokes release a long-lasting cloud.
 */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_Grenade : public AActor
{
	GENERATED_BODY()

public:
	ABR_Grenade();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server, before FinishSpawning. */
	void Init(int32 InItem, const FVector& Velocity, float CookTime);

	EBR_NadeType GetType() const { return BRNades::TypeOf(Item); }
	bool HasBurst() const { return Burst != 0; }

	static constexpr float FragRadius = 900.f;
	static constexpr float FireRadius = 330.f;
	static constexpr float SmokeRadius = 520.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_Item();

	UFUNCTION()
	void OnRep_Burst();

	UFUNCTION()
	void OnBounce(const FHitResult& Hit, const FVector& ImpactVelocity);

	UFUNCTION()
	void OnStop(const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Grenade")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Grenade")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Grenade")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(ReplicatedUsing = OnRep_Item)
	int32 Item = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_Burst)
	uint8 Burst = 0;

	UPROPERTY(Replicated)
	FVector_NetQuantize BurstLocation;

private:
	void RefreshMesh();
	void Detonate(const FVector& Location);
	void PlayBurstFx();
	void ApplyFragDamage();
	void TickFire(float DeltaSeconds);
	bool HasLineOfSight(const FVector& From, const AActor* Target) const;
	UFXSystemComponent* SpawnFx(const TCHAR* Path, const FVector& Location, float Scale);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFXSystemComponent>> BurstFx;

	double DetonateTime = 0.0;
	double BurstEndTime = 0.0;
	float FireTick = 0.f;
	float BounceSoundCooldown = 0.f;
	bool bFxPlayed = false;
};
