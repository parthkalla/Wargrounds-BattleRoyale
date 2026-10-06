#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFCameraRigAimProviderInterface.generated.h"

UINTERFACE(BlueprintType)
class UMTPSFCameraRigAimProviderInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by components (e.g. MTPSFCombatComponent) that drive MTPSFCameraRigComponent.
 * Lets the camera rig depend on an interface instead of a concrete class — better for packaging,
 * optional modules, and soft-loading combat on mobile.
 */
class MODULARTPSFRAMEWORK_API IMTPSFCameraRigAimProviderInterface
{
	GENERATED_BODY()

public:
	/** Current combat aim mode used to pick top-down vs view-camera rig presets. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Camera Rig")
	EMTPSFAimMode GetMTPSFCameraRigAimMode() const;

	/**
	 * Optional: allow the camera rig (or UI) to switch aim mode from outside the combat component.
	 * Implementers can ignore this if they are read-only providers.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Camera Rig")
	void SetMTPSFCameraRigAimMode(EMTPSFAimMode NewAimMode);

	/** Called after the rig applies its top-down spring arm / camera preset so aim code can refresh its baseline. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Camera Rig")
	void NotifyMTPSFCameraRigAppliedTopDownPreset();
};
