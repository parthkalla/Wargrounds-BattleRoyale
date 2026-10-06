#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSFCoreComponentBase.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFAnimationEffectsComponent.generated.h"

class ACharacter;
class UAnimMontage;
class UDA_WeaponAnimationSet;
class UDA_WeaponEffectsConfig;
class UMTPSFAssetLoaderComponent;
class UMTPSFCombatComponent;
class UMTPSFMantleComponent;
class UMTPSFWeaponComponent;
class UFXSystemAsset;
class USoundBase;

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFAnimationEffectsComponent : public UMTPSFCoreComponentBase
{
	GENERATED_BODY()

public:
	UMTPSFAnimationEffectsComponent();

	virtual void InitializeCoreComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	bool bAutoBindDependencies = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	bool bPlayWeaponMontages = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	bool bPlayWeaponActorMontages = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	bool bPlayFireMontage = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	bool bPlayWeaponEffects = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	bool bPreloadAssetsOnWeaponChange = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	float MontagePlayRate = 1.0f;

	/**
	 * When set (default UpperBody), the first sequence from the weapon montage is played into this AnimBP slot so legs keep locomoting.
	 * Use None only if your montage is authored for an upper-body slot already; full-body default-slot montages will freeze legs while firing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation|Montage")
	FName DefaultCharacterMontagePlaySlotName = FName(TEXT("UpperBody"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation|Montage", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float CharacterMontageSlotBlendInTime = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation|Montage", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float CharacterMontageSlotBlendOutTime = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	FName FallbackMuzzleSocketName = TEXT("Muzzle");

	UFUNCTION(BlueprintCallable, Category = "Presentation")
	void SetPresentationDependencies(UMTPSFWeaponComponent* InWeaponComponent, UMTPSFCombatComponent* InCombatComponent, UMTPSFMantleComponent* InMantleComponent, UMTPSFAssetLoaderComponent* InAssetLoader);

	UFUNCTION(BlueprintCallable, Category = "Presentation")
	bool PreloadActivePresentationAssets();

	UFUNCTION(BlueprintCallable, Category = "Presentation")
	bool PlayCurrentWeaponFirePresentation(const FMTPSFShotResult& ShotResult);

	UFUNCTION(BlueprintCallable, Category = "Presentation")
	bool PlayCurrentWeaponReloadPresentation();

	UFUNCTION(BlueprintCallable, Category = "Presentation")
	bool PlayCurrentWeaponEquipPresentation();

	UFUNCTION(BlueprintCallable, Category = "Presentation")
	bool PlayCurrentWeaponUnequipPresentation();

	UFUNCTION(BlueprintImplementableEvent, Category = "Presentation")
	void BP_OnMuzzleEffectRequested(UFXSystemAsset* FxAsset, const FTransform& SpawnTransform);

	UFUNCTION(BlueprintImplementableEvent, Category = "Presentation")
	void BP_OnImpactEffectRequested(UFXSystemAsset* FxAsset, const FHitResult& HitResult);

protected:
	UFUNCTION()
	void HandleWeaponEquipped(EMTPSFWeaponSlot Slot, FName WeaponId);

	UFUNCTION()
	void HandleWeaponUnequipped(EMTPSFWeaponSlot Slot, FName WeaponId);

	UFUNCTION()
	void HandleActiveWeaponChanged(EMTPSFWeaponSlot NewActiveSlot);

	UFUNCTION()
	void HandleShotResolved(const FMTPSFShotResult& ShotResult);

	UFUNCTION()
	void HandleDryFire(FName WeaponId);

	UFUNCTION()
	void HandleReloaded(FName WeaponId, int32 NewLoadedAmmo, int32 NewReserveAmmo);

	UFUNCTION()
	void HandleAimingChanged(bool bNewAimingState);

	UFUNCTION()
	void HandleMantleStarted(const FMTPSFMantleDetection& Detection);

	UFUNCTION()
	void HandleMantleEnded(bool bSuccess, bool bLowMantle);

	bool ResolveActiveAnimationSet(UDA_WeaponAnimationSet*& OutAnimationSet) const;
	bool ResolveActiveEffectsConfig(UDA_WeaponEffectsConfig*& OutEffectsConfig) const;
	FName ResolveCharacterMontagePlaySlot() const;
	bool PlayMontage(UAnimMontage* Montage, bool bRestartIfPlaying = true) const;
	bool PlayMontageFromSoft(const TSoftObjectPtr<UAnimMontage>& MontageRef, bool bRestartIfPlaying = true) const;
	bool PlayWeaponActorMontage(UAnimMontage* Montage, bool bRestartIfPlaying = true) const;
	bool PlayWeaponActorMontageFromSoft(const TSoftObjectPtr<UAnimMontage>& MontageRef, bool bRestartIfPlaying = true) const;
	bool SpawnFxAssetAtTransform(UFXSystemAsset* FxAsset, const FTransform& SpawnTransform, const FHitResult* HitContext);
	void ResolveImpactAssetsForHit(const UDA_WeaponEffectsConfig* EffectsConfig, const FHitResult& HitResult, TSoftObjectPtr<UFXSystemAsset>& OutImpactFx, TSoftObjectPtr<USoundBase>& OutImpactSound) const;
	void PlayMuzzleEffects(UDA_WeaponEffectsConfig* EffectsConfig);
	void PlayImpactEffects(UDA_WeaponEffectsConfig* EffectsConfig, const FHitResult& HitResult);
	void PlayCameraShake(UDA_WeaponEffectsConfig* EffectsConfig);
	void BindDelegates();
	void UnbindDelegates();
	void TryResolveDependencies();
	ACharacter* GetCharacterOwner() const;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UMTPSFWeaponComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UMTPSFCombatComponent> CombatComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UMTPSFMantleComponent> MantleComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UMTPSFAssetLoaderComponent> AssetLoaderComponent = nullptr;

	UPROPERTY(Transient)
	bool bDelegatesBound = false;
};
