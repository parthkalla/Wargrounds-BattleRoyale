#include "Components/MTPSFCharacterFrameworkComponent.h"

#include "Components/MTPSFAnimationEffectsComponent.h"
#include "Components/MTPSFAssetLoaderComponent.h"
#include "Components/MTPSFCameraRigComponent.h"
#include "Components/MTPSFCombatComponent.h"
#include "Components/MTPSFCoreComponentBase.h"
#include "Components/MTPSFInventoryComponent.h"
#include "Components/MTPSFMantleComponent.h"
#include "Components/MTPSFWeaponComponent.h"

UMTPSFCharacterFrameworkComponent::UMTPSFCharacterFrameworkComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMTPSFCharacterFrameworkComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoInitializeOnBeginPlay)
	{
		InitializeFramework();
	}
}

bool UMTPSFCharacterFrameworkComponent::ResolveCoreComponents()
{
	WeaponComponent = ResolveOrCreateComponent<UMTPSFWeaponComponent>(bEnableWeaponModule);
	InventoryComponent = ResolveOrCreateComponent<UMTPSFInventoryComponent>(bEnableInventoryModule);
	CombatComponent = ResolveOrCreateComponent<UMTPSFCombatComponent>(bEnableCombatModule);
	MantleComponent = ResolveOrCreateComponent<UMTPSFMantleComponent>(bEnableMantleModule);
	AssetLoaderComponent = ResolveOrCreateComponent<UMTPSFAssetLoaderComponent>(bEnablePresentationModule);
	AnimationEffectsComponent = ResolveOrCreateComponent<UMTPSFAnimationEffectsComponent>(bEnablePresentationModule);
	CameraRigComponent = ResolveOrCreateComponent<UMTPSFCameraRigComponent>(bEnableCameraRigModule);

	const bool bWeaponOk = !bEnableWeaponModule || WeaponComponent;
	const bool bInventoryOk = !bEnableInventoryModule || InventoryComponent;
	const bool bCombatOk = !bEnableCombatModule || CombatComponent;
	const bool bMantleOk = !bEnableMantleModule || MantleComponent;
	const bool bAssetLoaderOk = !bEnablePresentationModule || bTreatPresentationComponentsAsOptional || AssetLoaderComponent;
	const bool bAnimFxOk = !bEnablePresentationModule || bTreatPresentationComponentsAsOptional || AnimationEffectsComponent;
	const bool bCameraRigOk = !bEnableCameraRigModule || CameraRigComponent;

	return bWeaponOk && bInventoryOk && bCombatOk && bMantleOk && bAssetLoaderOk && bAnimFxOk && bCameraRigOk;
}

bool UMTPSFCharacterFrameworkComponent::InitializeFramework()
{
	if (bFrameworkInitialized)
	{
		return true;
	}

	BP_OnPreCoreInitialize();

	const bool bResolved = ResolveCoreComponents();
	if (!bResolved)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MTPSF Framework (%s): InitializeFramework failed at ResolveCoreComponents. EnabledModules Weapon=%d Inventory=%d Combat=%d Mantle=%d Presentation=%d CameraRig=%d"),
			*GetNameSafe(this),
			bEnableWeaponModule ? 1 : 0,
			bEnableInventoryModule ? 1 : 0,
			bEnableCombatModule ? 1 : 0,
			bEnableMantleModule ? 1 : 0,
			bEnablePresentationModule ? 1 : 0,
			bEnableCameraRigModule ? 1 : 0);
		BP_OnPostCoreInitialize(false);
		return false;
	}

	if (bEnableWeaponModule)
	{
		InitializeResolvedComponent(WeaponComponent);
	}
	if (bEnableInventoryModule)
	{
		InitializeResolvedComponent(InventoryComponent);
	}
	if (bEnableCombatModule)
	{
		InitializeResolvedComponent(CombatComponent);
	}
	if (bEnableMantleModule)
	{
		InitializeResolvedComponent(MantleComponent);
	}
	if (bEnablePresentationModule)
	{
		InitializeResolvedComponent(AnimationEffectsComponent);
	}

	if (bEnableInventoryModule && InventoryComponent)
	{
		InventoryComponent->InitializeInventory(DefaultInventoryCapacity);
		InventoryComponent->SetInventoryDependencies(WeaponComponent);
	}
	if (bEnableCombatModule && CombatComponent)
	{
		CombatComponent->SetCombatDependencies(WeaponComponent, InventoryComponent);
	}
	if (bEnableCameraRigModule && CameraRigComponent && CombatComponent)
	{
		CameraRigComponent->SetAimProviderFromComponent(CombatComponent);
	}
	if (bEnablePresentationModule && AnimationEffectsComponent)
	{
		AnimationEffectsComponent->SetPresentationDependencies(WeaponComponent, CombatComponent, MantleComponent, AssetLoaderComponent);
	}

	bFrameworkInitialized = true;
	OnCoreFrameworkInitialized.Broadcast();
	BP_OnPostCoreInitialize(true);
	return true;
}

template <typename TComponentType>
TComponentType* UMTPSFCharacterFrameworkComponent::ResolveOrCreateComponent(const bool bShouldExist)
{
	if (!bShouldExist)
	{
		return nullptr;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (TComponentType* ExistingComponent = OwnerActor->FindComponentByClass<TComponentType>())
	{
		return ExistingComponent;
	}

	if (!bAutoCreateMissingComponents)
	{
		return nullptr;
	}

	TComponentType* NewComponent = NewObject<TComponentType>(OwnerActor, TComponentType::StaticClass(), NAME_None, RF_Transactional);
	if (!NewComponent)
	{
		return nullptr;
	}

	OwnerActor->AddInstanceComponent(NewComponent);
	OwnerActor->AddOwnedComponent(NewComponent);
	NewComponent->OnComponentCreated();
	NewComponent->RegisterComponent();
	return NewComponent;
}

void UMTPSFCharacterFrameworkComponent::InitializeResolvedComponent(UMTPSFCoreComponentBase* Component) const
{
	if (Component)
	{
		Component->InitializeCoreComponent();
	}
}
