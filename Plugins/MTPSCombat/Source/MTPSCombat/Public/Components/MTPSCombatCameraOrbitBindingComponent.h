#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSCombatCameraOrbitBindingComponent.generated.h"

class UMTPSFCombatComponent;

/**
 * Feed joystick axis (X/Y) to orbit the top-down camera.
 *
 * Attach to the locally controlled Pawn/Character (or PlayerController).
 * Call `InputOrbitAxis` from your joystick axis events.
 */
UCLASS(ClassGroup=(MTPSCombat), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatCameraOrbitBindingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatCameraOrbitBindingComponent();

	/** Degrees per second at full axis value (X -> yaw). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MTPSCombat|Camera Orbit", meta=(ClampMin="0.0"))
	float YawSpeedDegPerSec = 120.0f;

	/** Degrees per second at full axis value (Y -> pitch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MTPSCombat|Camera Orbit", meta=(ClampMin="0.0"))
	float PitchSpeedDegPerSec = 90.0f;

	/** If true, inverts Y axis (common for camera pitch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MTPSCombat|Camera Orbit")
	bool bInvertY = true;

	/** Deadzone applied to both axes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MTPSCombat|Camera Orbit", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Deadzone = 0.08f;

	/** If set, will use this component on the owning actor. If not found, orbit input is ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MTPSCombat|Camera Orbit")
	bool bRequireMTPSFCombatComponent = true;

	/**
	 * Call from joystick axis.
	 * If DeltaSeconds <= 0, uses World DeltaSeconds.
	 */
	UFUNCTION(BlueprintCallable, Category="MTPSCombat|Camera Orbit")
	void InputOrbitAxis(float AxisX, float AxisY, float DeltaSeconds = 0.0f);

protected:
	virtual void BeginPlay() override;

private:
	UMTPSFCombatComponent* ResolveCombat() const;
	static float ApplyDeadzone(float Value, float Dz);
};

