#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSFCharacterFrameworkComponent.generated.h"

class UMTPSFCombatComponent;
class UMTPSFCoreComponentBase;
class UMTPSFInventoryComponent;
class UMTPSFAnimationEffectsComponent;
class UMTPSFAssetLoaderComponent;
class UMTPSFCameraRigComponent;
class UMTPSFMantleComponent;
class UMTPSFWeaponComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMTPSFOnCoreFrameworkInitialized);

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFCharacterFrameworkComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSFCharacterFrameworkComponent();

	UPROPERTY(BlueprintAssignable, Category = "Core")
	FMTPSFOnCoreFrameworkInitialized OnCoreFrameworkInitialized;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	bool bAutoInitializeOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	bool bAutoCreateMissingComponents = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bEnableWeaponModule = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bEnableInventoryModule = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bEnableCombatModule = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bEnableMantleModule = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bEnablePresentationModule = true;

	/** Auto top-down vs third/first person spring arm + camera presets (UMTPSFCameraRigComponent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bEnableCameraRigModule = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core|Modules")
	bool bTreatPresentationComponentsAsOptional = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core", meta = (ClampMin = "1"))
	int32 DefaultInventoryCapacity = 32;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Core")
	bool bFrameworkInitialized = false;

	UFUNCTION(BlueprintCallable, Category = "Core")
	bool InitializeFramework();

	UFUNCTION(BlueprintCallable, Category = "Core")
	bool ResolveCoreComponents();

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFCombatComponent* GetCombatComponent() const { return CombatComponent; }

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFMantleComponent* GetMantleComponent() const { return MantleComponent; }

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFAssetLoaderComponent* GetAssetLoaderComponent() const { return AssetLoaderComponent; }

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFAnimationEffectsComponent* GetAnimationEffectsComponent() const { return AnimationEffectsComponent; }

	UFUNCTION(BlueprintPure, Category = "Core")
	UMTPSFCameraRigComponent* GetCameraRigComponent() const { return CameraRigComponent; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Core")
	void BP_OnPreCoreInitialize();

	UFUNCTION(BlueprintImplementableEvent, Category = "Core")
	void BP_OnPostCoreInitialize(bool bSuccess);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFWeaponComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFInventoryComponent> InventoryComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFCombatComponent> CombatComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFMantleComponent> MantleComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFAssetLoaderComponent> AssetLoaderComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFAnimationEffectsComponent> AnimationEffectsComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Core")
	TObjectPtr<UMTPSFCameraRigComponent> CameraRigComponent = nullptr;

private:
	template <typename TComponentType>
	TComponentType* ResolveOrCreateComponent(bool bShouldExist);

	void InitializeResolvedComponent(UMTPSFCoreComponentBase* Component) const;
};
