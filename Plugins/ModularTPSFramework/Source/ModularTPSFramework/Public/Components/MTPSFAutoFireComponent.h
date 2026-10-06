#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSFAutoFireComponent.generated.h"

class UMTPSFCombatComponent;

/**
 * Simple aim-assist style auto-fire:
 * - When the local player "sees" a target via a forward trace, it triggers StartFire.
 * - For automatic weapons it holds fire while a target is visible.
 * - For manual weapons it taps fire at a controlled interval.
 * - Aim is intentionally imprecise: adds random cone spread to the trace direction.
 *
 * Attach to the Pawn/Character that owns a MTPSFCombatComponent.
 */
UCLASS(ClassGroup=(ModularTPS), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFAutoFireComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSFAutoFireComponent();

	/** Enable/disable auto-fire at runtime. */
	UFUNCTION(BlueprintCallable, Category="AutoFire")
	void SetAutoFireEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category="AutoFire")
	bool IsAutoFireEnabled() const { return bAutoFireEnabled; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void TickAutoFire();
	bool IsLocallyControlled() const;
	UMTPSFCombatComponent* ResolveCombat() const;
	bool TryGetViewRay(FVector& OutStart, FVector& OutDir) const;
	bool TraceForTarget(const FVector& Start, const FVector& Dir, FHitResult& OutHit) const;

	UPROPERTY(EditAnywhere, Category="AutoFire")
	bool bAutoFireEnabled = true;

	/** How often to evaluate target visibility + fire decisions. */
	UPROPERTY(EditAnywhere, Category="AutoFire", meta=(ClampMin="0.02", UIMin="0.02"))
	float UpdateIntervalSeconds = 0.08f;

	/** Trace distance to look for a target in front of the camera. */
	UPROPERTY(EditAnywhere, Category="AutoFire", meta=(ClampMin="100.0", UIMin="100.0"))
	float TraceDistance = 12000.0f;

	/** Only accept blocking hits as "target acquired". */
	UPROPERTY(EditAnywhere, Category="AutoFire")
	bool bRequireBlockingHit = true;

	/** If true, only auto-fire when the trace hits a Pawn/Character. */
	UPROPERTY(EditAnywhere, Category="AutoFire")
	bool bOnlyTargetPawns = true;

	/** If true (default), only auto-fire when the hit actor ALSO has a MTPSFAutoFireComponent. */
	UPROPERTY(EditAnywhere, Category="AutoFire")
	bool bRequireTargetHasAutoFireComponent = true;

	/** If true, the target must have its auto-fire enabled too (only applies when bRequireTargetHasAutoFireComponent is true). */
	UPROPERTY(EditAnywhere, Category="AutoFire", meta=(EditCondition="bRequireTargetHasAutoFireComponent"))
	bool bRequireTargetAutoFireEnabled = true;

	/** Collision channel for the visibility trace. */
	UPROPERTY(EditAnywhere, Category="AutoFire")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** Extra random cone half-angle (degrees) added to aim ray (lower = more accurate). */
	UPROPERTY(EditAnywhere, Category="AutoFire|Imprecision", meta=(ClampMin="0.0", UIMin="0.0"))
	float ExtraAimConeDegrees = 6.0f;

	/** Additional random offset on top of cone, in degrees (uniform yaw/pitch jitter). */
	UPROPERTY(EditAnywhere, Category="AutoFire|Imprecision", meta=(ClampMin="0.0", UIMin="0.0"))
	float ExtraAimJitterDegrees = 2.0f;

	/** For manual weapons (bAutomatic=false), minimum time between taps. */
	UPROPERTY(EditAnywhere, Category="AutoFire|Manual", meta=(ClampMin="0.05", UIMin="0.05"))
	float ManualTapIntervalSeconds = 0.25f;

	FTimerHandle UpdateTimerHandle;
	double LastManualTapTimeSeconds = -1.0;
	bool bHoldingAutoFire = false;
};

