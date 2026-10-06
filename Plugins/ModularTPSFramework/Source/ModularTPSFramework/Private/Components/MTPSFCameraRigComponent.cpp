#include "Components/MTPSFCameraRigComponent.h"

#include "Camera/CameraComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/SoftObjectPath.h"

UMTPSFCameraRigComponent::UMTPSFCameraRigComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	SoftAimProviderComponentClass = TSoftClassPtr<UActorComponent>(
		FSoftObjectPath(TEXT("/Script/ModularTPSFramework.MTPSFCombatComponent")));

	// Top Down (Mouse): same idea as TopDownAimComponent — fixed boom, no controller-driven boom/camera, no collision shrink.
	TopDownMousePreset.SpringArmTargetLength = 1200.0f;
	TopDownMousePreset.SpringArmRelativeRotation = FRotator(-60.0f, 0.0f, 0.0f);
	TopDownMousePreset.bSpringArmUsePawnControlRotation = false;
	TopDownMousePreset.bSpringArmDoCollisionTest = false;
	TopDownMousePreset.bSpringArmInheritPitch = false;
	TopDownMousePreset.bSpringArmInheritYaw = false;
	TopDownMousePreset.bSpringArmInheritRoll = false;
	TopDownMousePreset.bSpringArmEnableCameraLag = false;
	TopDownMousePreset.bSpringArmEnableCameraRotationLag = false;
	TopDownMousePreset.bCameraUsePawnControlRotation = false;
	TopDownMousePreset.bOverrideCameraFieldOfView = false;
	TopDownMousePreset.CameraFieldOfView = 90.0f;

	// Third person: standard Character + SpringArm + Camera (controller drives look, collision pulls camera in).
	ThirdPersonPreset.SpringArmTargetLength = 350.0f;
	ThirdPersonPreset.SpringArmRelativeRotation = FRotator(-15.0f, 0.0f, 0.0f);
	ThirdPersonPreset.bSpringArmUsePawnControlRotation = true;
	ThirdPersonPreset.bSpringArmDoCollisionTest = true;
	ThirdPersonPreset.bSpringArmInheritPitch = false;
	ThirdPersonPreset.bSpringArmInheritYaw = false;
	ThirdPersonPreset.bSpringArmInheritRoll = false;
	ThirdPersonPreset.bSpringArmEnableCameraLag = false;
	ThirdPersonPreset.bSpringArmEnableCameraRotationLag = false;
	ThirdPersonPreset.bCameraUsePawnControlRotation = true;
	ThirdPersonPreset.bOverrideCameraFieldOfView = false;
	ThirdPersonPreset.CameraFieldOfView = 90.0f;
	ThirdPersonPreset.SpringArmTargetOffset = FVector(0.0f, 0.0f, 55.0f);
	ThirdPersonPreset.SpringArmProbeSize = 14.0f;

	// First person: zero-length boom, inherit mesh/socket rotation; camera follows controller.
	FirstPersonPreset.SpringArmTargetLength = 0.0f;
	FirstPersonPreset.SpringArmRelativeRotation = FRotator::ZeroRotator;
	FirstPersonPreset.bSpringArmUsePawnControlRotation = true;
	FirstPersonPreset.bSpringArmDoCollisionTest = false;
	FirstPersonPreset.bSpringArmInheritPitch = true;
	FirstPersonPreset.bSpringArmInheritYaw = true;
	FirstPersonPreset.bSpringArmInheritRoll = true;
	FirstPersonPreset.bSpringArmEnableCameraLag = false;
	FirstPersonPreset.bSpringArmEnableCameraRotationLag = false;
	FirstPersonPreset.bCameraUsePawnControlRotation = true;
	FirstPersonPreset.bOverrideCameraFieldOfView = false;
	FirstPersonPreset.CameraFieldOfView = 90.0f;
}

UMTPSFCameraRigComponent::~UMTPSFCameraRigComponent() = default;

void UMTPSFCameraRigComponent::BeginPlay()
{
	Super::BeginPlay();

	TryResolveAimProvider();

	if (bAutoDriveFromCombatAimMode)
	{
		if (UObject* Obj = ResolveAimProviderObject())
		{
			LastSyncedAimMode = IMTPSFCameraRigAimProviderInterface::Execute_GetMTPSFCameraRigAimMode(Obj);
			LastSyncedViewStyle = ViewCameraRigStyle;
		}

		ApplyCameraRigForCurrentCombatMode();

		if (bAlignLocalControlYawToPawnOnStart)
		{
			AlignControlYawTicksRemaining = AlignControlYawToPawnMaxTicks;
		}

		if (bRetryApplyWithTimer && GetWorld())
		{
			GetWorld()->GetTimerManager().SetTimer(
				RetryTimerHandle,
				this,
				&UMTPSFCameraRigComponent::HandleRetryTimer,
				CameraRigRetryIntervalSeconds,
				true,
				CameraRigRetryIntervalSeconds);
		}
	}
}

void UMTPSFCameraRigComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelAimProviderAsyncLoad();
	bSoftAimProviderLoadRequested = false;

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(RetryTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UMTPSFCameraRigComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bAlignLocalControlYawToPawnOnStart && AlignControlYawTicksRemaining > 0)
	{
		--AlignControlYawTicksRemaining;
		TryAlignLocalControlYawToPawn();
	}

	if (bAutoDriveFromCombatAimMode)
	{
		SyncFromAimProviderIfNeeded();
	}
}

void UMTPSFCameraRigComponent::RequestAlignLocalControlYawToPawn()
{
	AlignControlYawTicksRemaining = FMath::Max(AlignControlYawTicksRemaining, AlignControlYawToPawnMaxTicks);
	TryAlignLocalControlYawToPawn();
}

bool UMTPSFCameraRigComponent::ShouldAlignControlYawForCurrentRig() const
{
	if (bOverrideAimMode && AimModeOverride == EMTPSFAimMode::TopDownMouse)
	{
		return false;
	}

	if (UObject* Obj = ResolveAimProviderObject())
	{
		if (IMTPSFCameraRigAimProviderInterface::Execute_GetMTPSFCameraRigAimMode(Obj) == EMTPSFAimMode::TopDownMouse)
		{
			return false;
		}
	}

	return true;
}

void UMTPSFCameraRigComponent::TryAlignLocalControlYawToPawn()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled())
	{
		return;
	}

	if (!ShouldAlignControlYawForCurrentRig())
	{
		AlignControlYawTicksRemaining = 0;
		return;
	}

	AController* Controller = Pawn->GetController();
	if (!Controller)
	{
		return;
	}

	const FRotator ActorRot = Pawn->GetActorRotation();
	const FRotator ControlRot = Controller->GetControlRotation();
	Controller->SetControlRotation(FRotator(ControlRot.Pitch, ActorRot.Yaw, ControlRot.Roll));
	AlignControlYawTicksRemaining = 0;
}

void UMTPSFCameraRigComponent::SetAimProviderFromComponent(UActorComponent* ProviderComponent)
{
	CancelAimProviderAsyncLoad();
	bSoftAimProviderLoadRequested = false;

	if (!ProviderComponent)
	{
		AimProvider = nullptr;
		return;
	}

	BindAimProviderFromComponent(ProviderComponent);
	if (bAutoDriveFromCombatAimMode)
	{
		ApplyCameraRigForCurrentCombatMode();
	}
}

void UMTPSFCameraRigComponent::ClearAimProvider()
{
	CancelAimProviderAsyncLoad();
	bSoftAimProviderLoadRequested = false;
	AimProvider = nullptr;
}

void UMTPSFCameraRigComponent::SetViewCameraRigStyle(const EMTPSFViewCameraRigStyle NewStyle)
{
	ViewCameraRigStyle = NewStyle;
	if (bAutoDriveFromCombatAimMode)
	{
		ApplyCameraRigForCurrentCombatMode();
	}
}

void UMTPSFCameraRigComponent::SetAimModeOverrideEnabled(const bool bEnabled)
{
	bOverrideAimMode = bEnabled;
	if (bAutoDriveFromCombatAimMode)
	{
		ApplyCameraRigForCurrentCombatMode();
	}
}

void UMTPSFCameraRigComponent::SetAimModeOverride(const EMTPSFAimMode NewMode)
{
	AimModeOverride = NewMode;
	if (bAutoDriveFromCombatAimMode)
	{
		ApplyCameraRigForCurrentCombatMode();
	}
}

void UMTPSFCameraRigComponent::ApplyCameraRigForCurrentCombatMode()
{
	TryResolveAimProvider();

	UObject* Obj = ResolveAimProviderObject();
	if (!Obj)
	{
		return;
	}

	const EMTPSFAimMode Mode = bOverrideAimMode ? AimModeOverride : IMTPSFCameraRigAimProviderInterface::Execute_GetMTPSFCameraRigAimMode(Obj);
	if (bOverrideAimMode)
	{
		IMTPSFCameraRigAimProviderInterface::Execute_SetMTPSFCameraRigAimMode(Obj, Mode);
	}
	if (Mode == EMTPSFAimMode::TopDownMouse)
	{
		ApplyPoseToOwnerPawn(TopDownMousePreset);
		IMTPSFCameraRigAimProviderInterface::Execute_NotifyMTPSFCameraRigAppliedTopDownPreset(Obj);
	}
	else if (ViewCameraRigStyle == EMTPSFViewCameraRigStyle::FirstPerson)
	{
		ApplyPoseToOwnerPawn(FirstPersonPreset);
	}
	else
	{
		ApplyPoseToOwnerPawn(ThirdPersonPreset);
	}

	LastSyncedAimMode = Mode;
	LastSyncedViewStyle = ViewCameraRigStyle;
}

void UMTPSFCameraRigComponent::TryResolveAimProvider()
{
	if (ResolveAimProviderObject())
	{
		return;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	if (!SoftAimProviderComponentClass.IsNull())
	{
		UClass* Cls = SoftAimProviderComponentClass.Get();
		if (!Cls)
		{
			if (bAsyncLoadSoftAimProviderClass && UAssetManager::GetIfInitialized())
			{
				StartAsyncLoadSoftAimProviderClassIfNeeded();
				return;
			}

			Cls = SoftAimProviderComponentClass.LoadSynchronous();
		}

		if (Cls)
		{
			if (UActorComponent* Found = OwnerActor->FindComponentByClass(Cls))
			{
				BindAimProviderFromComponent(Found);
			}
		}

		if (ResolveAimProviderObject())
		{
			return;
		}
	}

	TArray<UActorComponent*> Components;
	OwnerActor->GetComponents<UActorComponent>(Components);
	for (UActorComponent* Comp : Components)
	{
		if (Comp && Comp->GetClass()->ImplementsInterface(UMTPSFCameraRigAimProviderInterface::StaticClass()))
		{
			BindAimProviderFromComponent(Comp);
			return;
		}
	}
}

void UMTPSFCameraRigComponent::BindAimProviderFromComponent(UActorComponent* ProviderComponent)
{
	if (!ProviderComponent
		|| !ProviderComponent->GetClass()->ImplementsInterface(UMTPSFCameraRigAimProviderInterface::StaticClass()))
	{
		return;
	}

	AimProvider = ProviderComponent;
}

void UMTPSFCameraRigComponent::OnSoftAimProviderClassLoaded()
{
	AimProviderClassLoadHandle.Reset();
	bSoftAimProviderLoadRequested = false;

	UClass* Cls = SoftAimProviderComponentClass.Get();
	if (!Cls)
	{
		Cls = SoftAimProviderComponentClass.LoadSynchronous();
	}

	if (AActor* OwnerActor = GetOwner())
	{
		if (Cls)
		{
			if (UActorComponent* Found = OwnerActor->FindComponentByClass(Cls))
			{
				BindAimProviderFromComponent(Found);
			}
		}

		if (!ResolveAimProviderObject())
		{
			TArray<UActorComponent*> Components;
			OwnerActor->GetComponents<UActorComponent>(Components);
			for (UActorComponent* Comp : Components)
			{
				if (Comp && Comp->GetClass()->ImplementsInterface(UMTPSFCameraRigAimProviderInterface::StaticClass()))
				{
					BindAimProviderFromComponent(Comp);
					break;
				}
			}
		}
	}

	ApplyCameraRigForCurrentCombatMode();
}

void UMTPSFCameraRigComponent::StartAsyncLoadSoftAimProviderClassIfNeeded()
{
	if (bSoftAimProviderLoadRequested || SoftAimProviderComponentClass.IsNull())
	{
		return;
	}

	const FSoftObjectPath Path = SoftAimProviderComponentClass.ToSoftObjectPath();
	if (!Path.IsValid())
	{
		return;
	}

	bSoftAimProviderLoadRequested = true;

	if (UAssetManager* AM = UAssetManager::GetIfInitialized())
	{
		AimProviderClassLoadHandle = AM->GetStreamableManager().RequestAsyncLoad(
			Path,
			FStreamableDelegate::CreateUObject(this, &UMTPSFCameraRigComponent::OnSoftAimProviderClassLoaded));
	}
	else
	{
		bSoftAimProviderLoadRequested = false;
		OnSoftAimProviderClassLoaded();
	}
}

void UMTPSFCameraRigComponent::CancelAimProviderAsyncLoad()
{
	if (AimProviderClassLoadHandle.IsValid())
	{
		AimProviderClassLoadHandle->CancelHandle();
	}
	AimProviderClassLoadHandle.Reset();
}

UObject* UMTPSFCameraRigComponent::ResolveAimProviderObject() const
{
	return AimProvider.GetObject();
}

void UMTPSFCameraRigComponent::ApplyPoseToOwnerPawn(const FMTPSFCameraRigPoseSettings& Settings)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	TArray<USpringArmComponent*> SpringArms;
	OwnerActor->GetComponents<USpringArmComponent>(SpringArms);
	for (USpringArmComponent* Arm : SpringArms)
	{
		if (!Arm)
		{
			continue;
		}

		if (!SpringArmComponentTag.IsNone() && !Arm->ComponentHasTag(SpringArmComponentTag))
		{
			continue;
		}

		Arm->TargetArmLength = Settings.SpringArmTargetLength;
		Arm->SetRelativeRotation(Settings.SpringArmRelativeRotation);
		Arm->bUsePawnControlRotation = Settings.bSpringArmUsePawnControlRotation;
		Arm->bDoCollisionTest = Settings.bSpringArmDoCollisionTest;
		Arm->bInheritPitch = Settings.bSpringArmInheritPitch;
		Arm->bInheritYaw = Settings.bSpringArmInheritYaw;
		Arm->bInheritRoll = Settings.bSpringArmInheritRoll;
		Arm->bEnableCameraLag = Settings.bSpringArmEnableCameraLag;
		Arm->bEnableCameraRotationLag = Settings.bSpringArmEnableCameraRotationLag;
		Arm->TargetOffset = Settings.SpringArmTargetOffset;
		if (Settings.SpringArmProbeSize > KINDA_SMALL_NUMBER)
		{
			Arm->ProbeSize = Settings.SpringArmProbeSize;
		}
	}

	TArray<UCameraComponent*> Cameras;
	OwnerActor->GetComponents<UCameraComponent>(Cameras);
	for (UCameraComponent* Cam : Cameras)
	{
		if (!Cam)
		{
			continue;
		}

		if (!CameraComponentTag.IsNone() && !Cam->ComponentHasTag(CameraComponentTag))
		{
			continue;
		}

		Cam->bUsePawnControlRotation = Settings.bCameraUsePawnControlRotation;
		if (Settings.bOverrideCameraFieldOfView)
		{
			Cam->SetFieldOfView(Settings.CameraFieldOfView);
		}
	}
}

void UMTPSFCameraRigComponent::HandleRetryTimer()
{
	if (!bAutoDriveFromCombatAimMode)
	{
		return;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	TArray<USpringArmComponent*> SpringArms;
	OwnerActor->GetComponents<USpringArmComponent>(SpringArms);
	int32 Count = 0;
	for (USpringArmComponent* Arm : SpringArms)
	{
		if (!Arm)
		{
			continue;
		}
		if (!SpringArmComponentTag.IsNone() && !Arm->ComponentHasTag(SpringArmComponentTag))
		{
			continue;
		}
		++Count;
	}

	if (Count == 0)
	{
		ApplyCameraRigForCurrentCombatMode();
		return;
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(RetryTimerHandle);
	}
}

void UMTPSFCameraRigComponent::SyncFromAimProviderIfNeeded()
{
	UObject* Obj = ResolveAimProviderObject();
	if (!Obj)
	{
		TryResolveAimProvider();
		Obj = ResolveAimProviderObject();
	}

	if (!Obj)
	{
		return;
	}

	const EMTPSFAimMode Mode = bOverrideAimMode ? AimModeOverride : IMTPSFCameraRigAimProviderInterface::Execute_GetMTPSFCameraRigAimMode(Obj);
	const bool bModeChanged = Mode != LastSyncedAimMode;
	const bool bStyleChanged = ViewCameraRigStyle != LastSyncedViewStyle;
	if (bModeChanged || bStyleChanged)
	{
		ApplyCameraRigForCurrentCombatMode();
	}
}
