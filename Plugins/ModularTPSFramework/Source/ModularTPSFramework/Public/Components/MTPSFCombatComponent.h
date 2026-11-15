#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSFCoreComponentBase.h"
#include "Data/MTPSFTypes.h"
#include "Interfaces/MTPSFCameraRigAimProviderInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "MTPSFCombatComponent.generated.h"

class UDA_WeaponBehaviorConfig;
class UMTPSFFireModePolicy;
class UMTPSFInventoryComponent;
class UMTPSFWeaponComponent;
class APlayerController;
class USpringArmComponent;
struct FHitResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMTPSFOnFireRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnAdsChanged, bool, bNewAimingState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnDryFire, FName, WeaponId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMTPSFOnReloaded, FName, WeaponId, int32, NewLoadedAmmo, int32, NewReserveAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnFirePolicyResolved, TSubclassOf<UMTPSFFireModePolicy>, PolicyClass);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnShotResolvedNative, const FMTPSFShotResult&, ShotResult);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnTopDownAimUpdated, FVector, AimLocation);

/** Where top-down aim location comes from (mouse pointer vs a joystick vector). */
UENUM(BlueprintType)
enum class EMTPSFTopDownAimInputMode : uint8
{
	MousePointer UMETA(DisplayName = "Mouse Pointer"),
	JoystickVector UMETA(DisplayName = "Joystick Vector")
};

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFCombatComponent : public UMTPSFCoreComponentBase, public IMTPSFCameraRigAimProviderInterface
{
	GENERATED_BODY()

public:
	UMTPSFCombatComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void InitializeCoreComponent() override;
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FMTPSFOnFireRequested OnFireRequested;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FMTPSFOnAdsChanged OnAimingStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FMTPSFOnDryFire OnDryFire;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FMTPSFOnReloaded OnReloaded;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FMTPSFOnFirePolicyResolved OnFirePolicyResolved;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FMTPSFOnShotResolvedNative OnShotResolved;

	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedAiming, VisibleAnywhere, BlueprintReadOnly, Category = "Combat|State")
	bool bIsAiming = false;

	UFUNCTION()
	void OnRep_ReplicatedAiming();

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Combat|State")
	bool bIsFiring = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|State")
	FName ActiveWeaponId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|State")
	float LastShotWorldTimeSeconds = -1.0f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Combat|State")
	TObjectPtr<UMTPSFFireModePolicy> ActiveFirePolicy = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Combat|State")
	TObjectPtr<UDA_WeaponBehaviorConfig> ActiveBehaviorConfig = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|State")
	FMTPSFShotResult LastShotResult;

	/** When Top Down (Mouse), shots aim at the world point under the cursor (requires a local PlayerController). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Aim")
	EMTPSFAimMode AimMode = EMTPSFAimMode::ViewCamera;

	/**
	 * If true (default), leaving Top Down aim restores the spring arm length/rotation captured when top-down camera pose started.
	 * If false, only orbit/edge state is cleared; use MTPSFCameraRigComponent (or Blueprint) to set the arm for View Camera modes.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera")
	bool bTopDownRestoreSpringArmTransformWhenLeavingMode = true;

	// ---- Debug: aim / trace visualization (editor & game, use "Show > Gameplay Debugger" or default game viewport) ----

	/** Draws aim lines for a few seconds: camera/cursor ray to aim point, and muzzle to aim (when building a shot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug|Aim Trace")
	bool bDebugDrawCombatAimTraces = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug|Aim Trace", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bDebugDrawCombatAimTraces"))
	float CombatAimTraceDebugDuration = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug|Aim Trace", meta = (EditCondition = "bDebugDrawCombatAimTraces"))
	FColor CombatAimTraceDebugColor = FColor::Cyan;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug|Aim Trace", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bDebugDrawCombatAimTraces"))
	float CombatAimTraceDebugThickness = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug|Aim Trace", meta = (EditCondition = "bDebugDrawCombatAimTraces"))
	FColor CombatMuzzleToAimDebugColor = FColor::Red;

	// ---- Top-down aim (ported from TopDownAimSystem; active when Aim Mode == Top Down Mouse) ----

	/** For top-down mode, choose whether aim comes from mouse pointer or a joystick vector you feed from BP (touch/right stick). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Input")
	EMTPSFTopDownAimInputMode TopDownAimInputMode = EMTPSFTopDownAimInputMode::MousePointer;

	/** Deadzone for TopDownAimInputMode == JoystickVector. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Input", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", EditCondition = "TopDownAimInputMode == EMTPSFTopDownAimInputMode::JoystickVector"))
	float TopDownAimJoystickDeadzone = 0.15f;

	/** If true (default), joystick aiming is relative to the camera yaw (so "up" aims toward what the camera is looking at). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Input", meta = (EditCondition = "TopDownAimInputMode == EMTPSFTopDownAimInputMode::JoystickVector"))
	bool bTopDownAimJoystickRelativeToCameraYaw = true;

	/** Distance of the synthetic aim point from the pawn when using joystick aim (only used to build a stable aim location). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Input", meta = (ClampMin = "100.0", UIMin = "100.0", EditCondition = "TopDownAimInputMode == EMTPSFTopDownAimInputMode::JoystickVector"))
	float TopDownAimJoystickAimPointDistance = 15000.0f;

	/** Feed the current joystick vector (X=Right, Y=Forward), normalized -1..1. Call every frame while using joystick aim. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim|Input")
	void SetTopDownAimJoystickVector(const FVector2D& NewVector);

	/**
	 * When Aim Mode is Top Down (Mouse) and Top Down Aim Input Mode is Mouse Pointer, shots use controller / pawn facing
	 * (horizontal forward when Top Down Facing Mode is Yaw Only) instead of the cursor hit or deprojected mouse ray.
	 * Joystick aim is unchanged. Client fire snapshots still match this path.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Firing", meta = (EditCondition = "TopDownAimInputMode == EMTPSFTopDownAimInputMode::MousePointer"))
	bool bTopDownStraightShootNoMouseAim = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Tracing")
	TEnumAsByte<ECollisionChannel> TopDownTraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Tracing", meta = (ClampMin = "1000.0", UIMin = "1000.0"))
	float TopDownMaxAimTraceDistance = 250000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Tracing")
	bool bTopDownTraceComplex = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Tracing")
	bool bTopDownIgnoreSelfAndAttachedHits = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Tracing")
	bool bTopDownUseScreenPlaneFallback = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Tracing", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TopDownAimUpdateInterval = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	bool bTopDownAutoRotateToCursor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	EMTPSFTopDownCombatFacingMode TopDownFacingMode = EMTPSFTopDownCombatFacingMode::YawOnly;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TopDownRotationSpeed = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TopDownMinYawDeltaToRotate = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TopDownMinPitchDeltaToRotate = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float TopDownMinAimDistanceToRotate = 40.0f;

	/**
	 * If true (default), body yaw uses active weapon muzzle -> aim (same horizontal idea as the red muzzle debug line).
	 * If false, uses pawn root; gun can point one way while feet face another when the mesh/anim offsets the rifle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	bool bTopDownFaceUsingMuzzleBearing = true;

	/** Extra degrees added to target yaw (e.g. -90 if your skeletal mesh is authored facing +Y while the shot uses +X). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	float TopDownFacingWorldYawOffsetDegrees = 0.0f;

	/** If true (default), yaw follows the cursor via the PlayerController when one exists; turn off only if you rotate the mesh manually elsewhere. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	bool bTopDownRotateViaControllerWhenPossible = true;

	/** If true, rotation is skipped while CharacterMovement uses Orient Rotation to Movement (often blocks aim-turn). Default false so the character can turn toward the cursor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	bool bTopDownIgnoreRotationWhenOrientToMovement = false;

	/** If true, rotation only runs on a blocking trace hit; plane / non-blocking aim never turns the pawn. Default false so cursor aim always rotates. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	bool bTopDownRotateOnlyOnBlockingAimHit = false;

	/**
	 * If true (default), turns off CharacterMovement->bOrientRotationToMovement while top-down aim rotation runs.
	 * Otherwise movement keeps rotating the pawn toward velocity every frame and the body never stays locked to the cursor (bullets look correct but mesh faces walk direction).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Rotation")
	bool bTopDownDisableOrientRotationToMovement = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Settings")
	bool bTopDownOnlyUpdateForLocallyControlled = true;

	// ---- Top-down camera orbit (spring arm yaw; keeps tilt, spins view around pawn) ----

	/** Orbit camera around vertical axis using horizontal mouse delta on the pawn's SpringArm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit")
	bool bTopDownEnableCameraOrbitYaw = false;

	/**
	 * Always = orbit follows horizontal mouse movement with no button held (default).
	 * Right/Middle/Left = hold that button while moving the mouse (use if Always fights cursor-aim on the same mouse).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit", meta = (EditCondition = "bTopDownEnableCameraOrbitYaw"))
	EMTPSFTopDownCameraOrbitMouseButton TopDownCameraOrbitMouseButton = EMTPSFTopDownCameraOrbitMouseButton::Always;

	/** Degrees of spring-arm yaw per pixel of horizontal mouse movement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bTopDownEnableCameraOrbitYaw"))
	float TopDownCameraOrbitYawSensitivity = 0.72f;

	/** Optional: only use spring arms with this component tag (otherwise first SpringArm on the owner is used). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit", meta = (EditCondition = "bTopDownEnableCameraOrbitYaw"))
	FName TopDownOrbitSpringArmTag = NAME_None;

	/**
	 * If true (default), turns off Use Pawn Control Rotation on the orbit spring arm and any camera under it.
	 * Otherwise the controller overwrites rotation each frame and mouse delta spins the camera in place instead of the boom yaw.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit", meta = (EditCondition = "bTopDownEnableCameraOrbitYaw"))
	bool bTopDownOrbitDisablePawnControlRotationOnArm = true;

	// ---- Top-down screen-edge camera (extend boom + tilt slightly, RTS-style) ----

	/** When the cursor sits near the viewport border, lengthen the spring arm and ease pitch so you see more ahead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Edge Scroll")
	bool bTopDownEnableEdgeScrollCamera = false;

	/** Pixels from each screen edge that count as the scroll band (larger = easier to trigger). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Edge Scroll", meta = (ClampMin = "1.0", UIMin = "1.0", EditCondition = "bTopDownEnableEdgeScrollCamera"))
	float TopDownEdgeScrollBorderPixels = 48.0f;

	/** Extra TargetArmLength at full edge strength (0 = center, 1 = deepest in border). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Edge Scroll", meta = (UIMin = "0.0", EditCondition = "bTopDownEnableEdgeScrollCamera"))
	float TopDownEdgeScrollExtraArmLength = 350.0f;

	/**
	 * Added to the spring arm relative pitch at full edge strength (usually positive = less top-down, more horizon).
	 * Tune against your default boom pitch (e.g. -65 -> -50).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Edge Scroll", meta = (EditCondition = "bTopDownEnableEdgeScrollCamera"))
	float TopDownEdgeScrollExtraPitchDegrees = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Edge Scroll", meta = (ClampMin = "0.0", UIMin = "0.0", EditCondition = "bTopDownEnableEdgeScrollCamera"))
	float TopDownEdgeScrollInterpSpeed = 10.0f;

	/**
	 * Optional: use a tagged spring arm for edge scroll. If None, uses the same arm as camera orbit (or first boom on the owner).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Edge Scroll", meta = (EditCondition = "bTopDownEnableEdgeScrollCamera"))
	FName TopDownEdgeScrollSpringArmTag = NAME_None;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Top Down Aim")
	FMTPSFOnTopDownAimUpdated OnTopDownAimUpdated;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Top Down Aim|State")
	bool bHasTopDownAimLocation = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Top Down Aim|State")
	bool bLastTopDownAimWasBlockingHit = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Top Down Aim|State")
	FVector CachedTopDownAimLocation = FVector::ZeroVector;

	/** Pitch (degrees) from owner to current top-down aim point; useful for animation / UI. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Top Down Aim|State")
	float TopDownDetectedAimPitchDegrees = 0.0f;

	/** Yaw (degrees) from owner to current top-down aim point (ground-projected when using Yaw Only facing). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Top Down Aim|State")
	float TopDownDetectedAimYawDegrees = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim")
	FVector GetTopDownAimWorldLocation(bool bForceRefresh = false);

	/**
	 * Pitch/yaw for AimOffset-style nodes: direction from pawn (or muzzle) to aim **relative to actor rotation**.
	 * Top-down cameras use a steep ControlRotation.Pitch — that value is wrong here; use this instead of GetControlRotation().Pitch in AnimBP.
	 */
	UFUNCTION(BlueprintPure, Category = "Combat|Top Down Aim|Animation")
	void GetTopDownAimOffsetAnglesForAnim(float& OutPitchDeg, float& OutYawDeg, bool bUseMuzzleAsOrigin = true) const;

	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim")
	bool UpdateTopDownAimFromInput();

	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim")
	void RotateCharacterTowardTopDownAim(float DeltaTime);

	/** Adds yaw (degrees) to the orbit spring arm — use from input axis / gamepad when not using mouse orbit. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim|Camera Orbit")
	void AddTopDownCameraOrbitYawDegrees(float DeltaYawDegrees);

	/** Adds pitch (degrees) to the orbit spring arm — use from input axis / gamepad for vertical orbit. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim|Camera Orbit")
	void AddTopDownCameraOrbitPitchDegrees(float DeltaPitchDegrees);

	/** Min/Max pitch clamp applied to orbit pitch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit")
	float TopDownOrbitPitchMinDegrees = -85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Top Down Aim|Camera Orbit")
	float TopDownOrbitPitchMaxDegrees = -15.0f;

	/** Clears the cached top-down spring-arm baseline so the next pose pass re-captures from the current boom (call after MTPSFCameraRigComponent applies Top Down layout). */
	UFUNCTION(BlueprintCallable, Category = "Combat|Top Down Aim|Camera")
	void InvalidateTopDownSpringArmBaseline();

	//~ Begin IMTPSFCameraRigAimProviderInterface
	virtual EMTPSFAimMode GetMTPSFCameraRigAimMode_Implementation() const override;
	virtual void SetMTPSFCameraRigAimMode_Implementation(EMTPSFAimMode NewAimMode) override;
	virtual void NotifyMTPSFCameraRigAppliedTopDownPreset_Implementation() override;
	//~ End IMTPSFCameraRigAimProviderInterface

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetCombatDependencies(UMTPSFWeaponComponent* InWeaponComponent, UMTPSFInventoryComponent* InInventoryComponent);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartFire();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void StopFire();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool ReloadActiveWeapon();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetAiming(bool bNewAiming);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryMeleeAttack();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool ResolveActiveFirePolicy();

	UFUNCTION(BlueprintPure, Category = "Combat")
	TSubclassOf<UMTPSFFireModePolicy> GetActiveFirePolicyClass() const;

	UFUNCTION(BlueprintCallable, Category = "Combat|Trace")
	bool GetLastShotResult(FMTPSFShotResult& OutResult) const;

	UFUNCTION(BlueprintCallable, Category = "Combat|Trace")
	bool GetLastBlockingHitTrace(FHitResult& OutHitResult) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void BP_OnShotResolved(const FMTPSFShotResult& ShotResult);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void BP_OnDryFire(FName WeaponId);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void BP_OnReloaded(FName WeaponId, int32 NewLoadedAmmo, int32 NewReserveAmmo);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_StartFire(FMTPSFNetFireSnapshot ClientFireSnapshot);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_StopFire();

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ReloadActiveWeapon();

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SetAiming(bool bNewAiming);

	/** Reliable so shot presentation (fire montages, muzzle FX) reaches observing clients; matches reload multicast. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayShotPresentation(bool bFired, bool bOutOfAmmo, FName WeaponIdForFx, const TArray<FMTPSFNetShotImpactFX>& Impacts);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_NotifyReloaded(FName WeaponId, int32 NewLoadedAmmo, int32 NewReserveAmmo);

	bool ExecuteSingleShot(FMTPSFShotResult& OutShotResult, const FMTPSFNetFireSnapshot* OptionalClientFireSnapshot = nullptr);
	void BuildShotRequest(
		const UDA_WeaponBehaviorConfig* BehaviorConfig,
		FMTPSFShotRequest& OutShotRequest,
		const FMTPSFNetFireSnapshot* OptionalClientFireSnapshot = nullptr);
	bool StartFire_Internal(const FMTPSFNetFireSnapshot* OptionalClientFireSnapshot = nullptr);
	void StopFire_Internal();
	bool ReloadActiveWeapon_Internal();
	void DispatchShotPresentationToRemotes(const FMTPSFShotResult& ShotResult);
	void HandleAutomaticFireTick();
	float GetFireIntervalSeconds(const UDA_WeaponBehaviorConfig* BehaviorConfig) const;
	bool CanShootByCadence(const UDA_WeaponBehaviorConfig* BehaviorConfig) const;
	UClass* ResolvePolicyClass(const UDA_WeaponBehaviorConfig* BehaviorConfig) const;
	UMTPSFFireModePolicy* GetOrCreatePolicy(UClass* PolicyClass);

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Combat|State")
	TObjectPtr<UMTPSFWeaponComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Combat|State")
	TObjectPtr<UMTPSFInventoryComponent> InventoryComponent = nullptr;

	TMap<TObjectPtr<UClass>, TObjectPtr<UMTPSFFireModePolicy>> PolicyCache;
	FTimerHandle AutomaticFireTimerHandle;

	float TopDownAimUpdateAccumulator = 0.0f;

	/** Current joystick vector for TopDownAimInputMode == JoystickVector (X=Right, Y=Forward). */
	UPROPERTY(Transient)
	FVector2D TopDownAimJoystickVector = FVector2D::ZeroVector;

	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> CachedTopDownOrbitSpringArm = nullptr;

	APlayerController* ResolveTopDownPlayerController() const;
	/** When true, top-down shots ignore mouse-derived aim (see bTopDownStraightShootNoMouseAim). */
	bool IsTopDownStraightShootNoMouseAimActive() const;
	bool IsTopDownLocallyControlledOwner() const;
	bool IsTopDownSelfOrAttachedActor(const AActor* CandidateActor) const;
	bool TryTopDownTraceFromScreenPosition(APlayerController* PlayerController, float ScreenX, float ScreenY, FHitResult& OutHitResult) const;
	bool TryTopDownProjectScreenToOwnerPlane(APlayerController* PlayerController, float ScreenX, float ScreenY, FVector& OutWorldPoint) const;
	bool TryTopDownGetMouseHitResult(APlayerController* PlayerController, FHitResult& OutHitResult) const;
	void RefreshTopDownDetectedAngles(const FVector& AimLocation);
	void DebugDrawCombatAimLineIfEnabled(const FVector& LineStart, const FVector& LineEnd, const FColor& Color) const;
	bool TryGetActiveWeaponMuzzleWorldLocation(FVector& OutMuzzle) const;

	void ApplyTopDownCameraOrbitFromMouse();
	void ApplyTopDownEdgeScrollCamera(float DeltaTime);
	void ApplyTopDownSpringArmCameraPose();
	void RestoreTopDownSpringArmCameraToBaseline();
	USpringArmComponent* ResolveTopDownOrbitSpringArm();
	USpringArmComponent* ResolveTopDownEdgeScrollSpringArm();
	USpringArmComponent* ResolveTopDownCameraSpringArmForTopDown();
	bool ShouldApplyTopDownCameraOrbit(APlayerController* PlayerController) const;
	void EnsureTopDownSpringArmDetachedFromPawnControlRotation();

	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> CachedTopDownEdgeScrollSpringArm = nullptr;

	float TopDownEdgeScrollSmoothedStrength = 0.0f;

	/** Captured spring-arm pose before we drive orbit/edge (so we can re-apply deterministically each tick). */
	FRotator TopDownSpringArmBaselineRelativeRotation = FRotator::ZeroRotator;
	float TopDownSpringArmBaselineArmLength = 0.0f;
	bool bTopDownSpringArmBaselineCaptured = false;
	float TopDownOrbitAccumulatedYawDegrees = 0.0f;

	/** Additional pitch to apply on top of baseline boom pitch (degrees). */
	float TopDownOrbitAccumulatedPitchDegrees = 0.0f;
};
