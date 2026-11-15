#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/MTPSFTypes.h"
#include "Interfaces/MTPSFCameraRigAimProviderInterface.h"
#include "MTPSFCameraRigComponent.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UActorComponent;

/**
 * Spring arm + camera settings for one rig preset.
 * Defaults match a typical third-person character; Top Down / First Person presets override these in MTPSFCameraRigComponent's constructor.
 */
USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFCameraRigPoseSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	float SpringArmTargetLength = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	FRotator SpringArmRelativeRotation = FRotator(-15.0f, 0.0f, 0.0f);

	/** Standard TPS: boom follows controller yaw/pitch. Top-down usually false (fixed diagonal boom). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmUsePawnControlRotation = true;

	/** Standard TPS: pull camera in when colliding with geometry. Top-down / FPS-on-socket often false. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmDoCollisionTest = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmInheritPitch = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmInheritYaw = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmInheritRoll = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmEnableCameraLag = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	bool bSpringArmEnableCameraRotationLag = false;

	/** World-space offset from boom start (before arm length). Slight +Z often helps tight interiors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm")
	FVector SpringArmTargetOffset = FVector::ZeroVector;

	/** Sweep sphere radius for boom collision; 0 leaves the arm’s current probe size unchanged when applying this preset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring Arm|Collision", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float SpringArmProbeSize = 0.0f;

	/** Standard TPS/FPS: camera uses controller rotation. Top-down usually false. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bCameraUsePawnControlRotation = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bOverrideCameraFieldOfView = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (EditCondition = "bOverrideCameraFieldOfView"))
	float CameraFieldOfView = 90.0f;
};

/**
 * Applies camera / spring arm presets when aim mode changes (Top Down vs View Camera) and for third vs first person.
 * Uses IMTPSFCameraRigAimProviderInterface so it does not hard-depend on MTPSFCombatComponent, and optional TSoftClassPtr
 * so the combat component type can be resolved after async load (mobile / chunked content).
 */
UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFCameraRigComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSFCameraRigComponent();
	virtual ~UMTPSFCameraRigComponent() override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** When true, Tick watches aim mode + ViewCameraRigStyle and applies matching presets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	bool bAutoDriveFromCombatAimMode = true;

	/** If true, the rig uses AimModeOverride instead of reading aim mode from the provider (so Top Down can be switched from this component). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	bool bOverrideAimMode = false;

	/** Only used when bOverrideAimMode is true. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig", meta = (EditCondition = "bOverrideAimMode", DisplayName = "Aim Mode (View / Top Down)"))
	EMTPSFAimMode AimModeOverride = EMTPSFAimMode::ViewCamera;

	/**
	 * Optional explicit provider (e.g. combat component). If unset, resolves via SoftAimProviderComponentClass or
	 * the first owner component that implements IMTPSFCameraRigAimProviderInterface.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	TScriptInterface<IMTPSFCameraRigAimProviderInterface> AimProvider;

	/**
	 * Soft class used to find the provider on the owner (default: native MTPSFCombatComponent path).
	 * Keeps a hard TSubclassOf<> out of the header graph; load can be deferred with bAsyncLoadSoftAimProviderClass.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig|Mobile")
	TSoftClassPtr<UActorComponent> SoftAimProviderComponentClass;

	/** When true and AssetManager streamables are available, soft class loads asynchronously. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig|Mobile")
	bool bAsyncLoadSoftAimProviderClass = true;

	/**
	 * Third or first person layout when Combat Aim Mode is View Camera.
	 * Top-down is chosen on the Combat component (Aim Mode = Top Down (Mouse)), not here — then the Top Down Mouse preset below is used.
	 */
	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Camera Rig",
		meta = (DisplayName = "View Camera Style (TPS / FPS)", ToolTip = "Only for View Camera aim mode. For top-down camera, set MTPSF Combat -> Aim Mode to Top Down (Mouse); this rig applies Top Down Mouse Preset automatically."))
	EMTPSFViewCameraRigStyle ViewCameraRigStyle = EMTPSFViewCameraRigStyle::ThirdPerson;

	/** If set, only spring arms with this component tag are modified. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	FName SpringArmComponentTag = NAME_None;

	/** If set, only camera components with this tag are modified. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	FName CameraComponentTag = NAME_None;

	UPROPERTY(
		EditAnywhere,
		BlueprintReadWrite,
		Category = "Camera Rig|Presets",
		meta = (DisplayName = "Top Down Mouse Preset", ToolTip = "Spring arm + camera when Combat Aim Mode is Top Down (Mouse)."))
	FMTPSFCameraRigPoseSettings TopDownMousePreset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig|Presets")
	FMTPSFCameraRigPoseSettings ThirdPersonPreset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig|Presets")
	FMTPSFCameraRigPoseSettings FirstPersonPreset;

	/** Periodically re-apply until a spring arm exists (late-spawned rigs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	bool bRetryApplyWithTimer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig", meta = (ClampMin = "0.1", UIMin = "0.1", EditCondition = "bRetryApplyWithTimer"))
	float CameraRigRetryIntervalSeconds = 1.0f;

	/**
	 * If the player controller’s yaw does not match the pawn at spawn, the boom can sit in front of the character.
	 * When true, locally controlled pawns retry-align control yaw to actor yaw shortly after play begins (View modes only; not Top Down).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig")
	bool bAlignLocalControlYawToPawnOnStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Rig", meta = (ClampMin = "1", UIMin = "1", EditCondition = "bAlignLocalControlYawToPawnOnStart"))
	int32 AlignControlYawToPawnMaxTicks = 90;

	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void SetAimProviderFromComponent(UActorComponent* ProviderComponent);

	/** Match controller yaw to pawn yaw so third-person camera sits behind the character (local player only). */
	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void RequestAlignLocalControlYawToPawn();

	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void ClearAimProvider();

	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void SetViewCameraRigStyle(EMTPSFViewCameraRigStyle NewStyle);

	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void SetAimModeOverrideEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void SetAimModeOverride(EMTPSFAimMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Camera Rig")
	void ApplyCameraRigForCurrentCombatMode();

protected:
	void TryResolveAimProvider();
	void BindAimProviderFromComponent(UActorComponent* ProviderComponent);
	void OnSoftAimProviderClassLoaded();
	void StartAsyncLoadSoftAimProviderClassIfNeeded();
	void CancelAimProviderAsyncLoad();
	void SyncFromAimProviderIfNeeded();

	UObject* ResolveAimProviderObject() const;

	EMTPSFAimMode LastSyncedAimMode = EMTPSFAimMode::ViewCamera;
	EMTPSFViewCameraRigStyle LastSyncedViewStyle = EMTPSFViewCameraRigStyle::ThirdPerson;

	FTimerHandle RetryTimerHandle;
	TSharedPtr<struct FStreamableHandle> AimProviderClassLoadHandle;
	bool bSoftAimProviderLoadRequested = false;

	int32 AlignControlYawTicksRemaining = 0;

	void ApplyPoseToOwnerPawn(const FMTPSFCameraRigPoseSettings& Settings);
	void HandleRetryTimer();
	bool ShouldAlignControlYawForCurrentRig() const;
	void TryAlignLocalControlYawToPawn();
};
