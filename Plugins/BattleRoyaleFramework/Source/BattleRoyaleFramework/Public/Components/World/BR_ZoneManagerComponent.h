#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Types.h"
#include "BR_ZoneManagerComponent.generated.h"

class AActor;

/**
 * PUBG-style play area: a white circle marks the next safe zone, then the blue zone closes in on it.
 * Each phase waits (white circle shown, countdown running), then shrinks the blue zone onto the white one.
 */
UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_ZoneManagerComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_ZoneManagerComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Origin is where the first safe zone may be centred around (zero = middle of the islands). */
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Zone")
	void StartZones(UDataTable* OuterPhases, const FVector& Origin);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Zone")
	void DeactivateZones();

	/** Inside the blue zone (the area that does not hurt). */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	bool IsPointInsideSafeZone(const FVector& Location) const;

	/** Inside the white circle (where the zone ends up this phase). */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	bool IsPointInsideNextZone(const FVector& Location) const;

	/** Blue zone right now, interpolated locally so clients see it move smoothly. */
	void GetBlueZone(FVector2D& OutCenter, float& OutRadius) const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	float GetStageTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	float GetStageDuration() const { return StageEndTime - StageStartTime; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	bool IsShrinking() const { return ZoneStage == 1; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	bool IsFinalZoneClosed() const { return ZoneStage == 2; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	int32 GetNumPhases() const { return NumPhases; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	TObjectPtr<UDataTable> OuterZonePhases;

	/** Blue zone radius before the first shrink; large enough to cover the whole map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float InitialBlueRadius = 300000.0f;

	/** Safe zone centres are only placed on ground above this height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float SeaLevel = -5508.87f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	bool bZoneActive = false;

	/** Blue zone centre (server value; clients should use GetBlueZone). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	FVector ZoneCenter = FVector::ZeroVector;

	/** Blue zone radius (server value; clients should use GetBlueZone). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float CurrentRadius = 0.0f;

	/** White circle: where the blue zone closes to this phase. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	FVector SafeCenter = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float TargetRadius = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float DamagePerSecond = 0.0f;

	/** 1-based phase number shown on the HUD. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	int32 CurrentPhaseIndex = 0;

protected:
	struct FPhase
	{
		float Wait;
		float Shrink;
		float Radius;
		float Dps;
	};

	void BeginWait(int32 PhaseIndex);
	void BeginShrink();
	void ApplyOutsideDamage(float DeltaTime);
	FVector PickSafeCenter(const FVector2D& Around, float MaxOffset) const;
	float ServerNow() const;
	void UpdateWall(float DeltaTime);

	TArray<FPhase> Phases;

	/** 0 = waiting (white circle shown), 1 = shrinking, 2 = final zone closed. */
	UPROPERTY(Replicated)
	uint8 ZoneStage = 0;

	UPROPERTY(Replicated)
	int32 NumPhases = 0;

	UPROPERTY(Replicated)
	float StageStartTime = 0.0f;

	UPROPERTY(Replicated)
	float StageEndTime = 0.0f;

	/** Blue zone at the start of the current shrink. */
	UPROPERTY(Replicated)
	FVector_NetQuantize BlueStartCenter = FVector::ZeroVector;

	UPROPERTY(Replicated)
	float BlueStartRadius = 0.0f;

	FVector2D Origin2D = FVector2D::ZeroVector;
	float DamageAccumulator = 0.0f;

	/** Local-only visuals: the blue wall and the "outside the zone" screen effect. */
	UPROPERTY(Transient)
	TObjectPtr<AActor> WallActor;

	float WallRadius = -1.0f;
	FVector2D WallCenter = FVector2D::ZeroVector;
	float OutsideBlend = 0.0f;
};
