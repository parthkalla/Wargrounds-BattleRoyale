#include "Components/MTPSFCombatComponent.h"

#include "Actors/MTPSFWeaponBase.h"
#include "Components/MTPSFInventoryComponent.h"
#include "Components/MTPSFWeaponComponent.h"
#include "Data/DA_WeaponBehaviorConfig.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "InputCoreTypes.h"
#include "Systems/MTPSFFireModePolicy.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"

namespace
{
/**
 * Split-screen / local multi: only one mouse; P2's GetMousePosition often fails even though their viewport is valid.
 * Use viewport center so aim + traces use that player's camera (not Player 0's cursor / first PC).
 */
static bool MTPSF_TryGetTopDownScreenPointer(APlayerController* PC, float& OutX, float& OutY)
{
	if (!PC)
	{
		return false;
	}

	if (PC->GetMousePosition(OutX, OutY))
	{
		return true;
	}

	const ULocalPlayer* LP = PC->GetLocalPlayer();
	if (!LP || !LP->ViewportClient)
	{
		return false;
	}

	FVector2D ViewportSize;
	LP->ViewportClient->GetViewportSize(ViewportSize);
	if (ViewportSize.X < 2.0f || ViewportSize.Y < 2.0f)
	{
		return false;
	}

	OutX = ViewportSize.X * 0.5f;
	OutY = ViewportSize.Y * 0.5f;
	return true;
}
} // namespace

namespace MTPSFNetFire
{
static constexpr uint8 UseClientTraceDir = 0x02;
}

/** Keeps shot presentation multicast under typical RPC size limits (e.g. many pellet hits). */
static constexpr int32 MTPSF_MaxShotImpactFxForMulticast = 48;

UMTPSFCombatComponent::UMTPSFCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	// As late as practical so movement/anim have run; we still disable orient-to-movement when needed.
	PrimaryComponentTick.TickGroup = TG_LastDemotable;
	SetIsReplicatedByDefault(true);
}

void UMTPSFCombatComponent::SetTopDownAimJoystickVector(const FVector2D& NewVector)
{
	TopDownAimJoystickVector = NewVector;
}

void UMTPSFCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMTPSFCombatComponent, bIsAiming);
	DOREPLIFETIME(UMTPSFCombatComponent, bIsFiring);
}

void UMTPSFCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	TopDownAimUpdateAccumulator = 0.0f;
	TopDownEdgeScrollSmoothedStrength = 0.0f;
	CachedTopDownEdgeScrollSpringArm = nullptr;
}

void UMTPSFCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (AimMode != EMTPSFAimMode::TopDownMouse)
	{
		if (bTopDownSpringArmBaselineCaptured)
		{
			RestoreTopDownSpringArmCameraToBaseline();
		}
		return;
	}

	if (bTopDownOnlyUpdateForLocallyControlled && !IsTopDownLocallyControlledOwner())
	{
		return;
	}

	bool bDoAimUpdate = true;
	if (TopDownAimUpdateInterval > KINDA_SMALL_NUMBER)
	{
		TopDownAimUpdateAccumulator += DeltaTime;
		if (TopDownAimUpdateAccumulator < TopDownAimUpdateInterval)
		{
			bDoAimUpdate = false;
		}
		else
		{
			TopDownAimUpdateAccumulator = 0.0f;
		}
	}

	if (bDoAimUpdate && !IsTopDownStraightShootNoMouseAimActive())
	{
		UpdateTopDownAimFromInput();
	}

	if (bTopDownAutoRotateToCursor && !IsTopDownStraightShootNoMouseAimActive())
	{
		RotateCharacterTowardTopDownAim(DeltaTime);
	}

	ApplyTopDownCameraOrbitFromMouse();
	ApplyTopDownEdgeScrollCamera(DeltaTime);

	if (bTopDownEnableCameraOrbitYaw || bTopDownEnableEdgeScrollCamera)
	{
		ApplyTopDownSpringArmCameraPose();
	}
	else if (bTopDownSpringArmBaselineCaptured)
	{
		RestoreTopDownSpringArmCameraToBaseline();
	}
}

void UMTPSFCombatComponent::InitializeCoreComponent()
{
	Super::InitializeCoreComponent();
	SetIsReplicated(true);
	bIsAiming = false;
	bIsFiring = false;
	ActiveWeaponId = NAME_None;
	LastShotWorldTimeSeconds = -1.0f;
	ActiveBehaviorConfig = nullptr;
	ActiveFirePolicy = nullptr;
	LastShotResult = FMTPSFShotResult();
	PolicyCache.Reset();

	bHasTopDownAimLocation = false;
	bLastTopDownAimWasBlockingHit = false;
	CachedTopDownAimLocation = FVector::ZeroVector;
	TopDownDetectedAimPitchDegrees = 0.0f;
	TopDownDetectedAimYawDegrees = 0.0f;
	TopDownAimUpdateAccumulator = 0.0f;
	CachedTopDownOrbitSpringArm = nullptr;
	CachedTopDownEdgeScrollSpringArm = nullptr;
	TopDownEdgeScrollSmoothedStrength = 0.0f;
	TopDownSpringArmBaselineRelativeRotation = FRotator::ZeroRotator;
	TopDownSpringArmBaselineArmLength = 0.0f;
	bTopDownSpringArmBaselineCaptured = false;
	TopDownOrbitAccumulatedYawDegrees = 0.0f;
}

void UMTPSFCombatComponent::OnRep_ReplicatedAiming()
{
	OnAimingStateChanged.Broadcast(bIsAiming);
}

void UMTPSFCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopFire_Internal();
	if (bTopDownSpringArmBaselineCaptured)
	{
		RestoreTopDownSpringArmCameraToBaseline();
	}
	CachedTopDownOrbitSpringArm = nullptr;
	CachedTopDownEdgeScrollSpringArm = nullptr;
	Super::EndPlay(EndPlayReason);
}

void UMTPSFCombatComponent::SetCombatDependencies(UMTPSFWeaponComponent* InWeaponComponent, UMTPSFInventoryComponent* InInventoryComponent)
{
	WeaponComponent = InWeaponComponent;
	InventoryComponent = InInventoryComponent;
}

float UMTPSFCombatComponent::GetFireIntervalSeconds(const UDA_WeaponBehaviorConfig* BehaviorConfig) const
{
	if (!BehaviorConfig || BehaviorConfig->FireRateRPM <= 0.0f)
	{
		return 0.0f;
	}

	return 60.0f / BehaviorConfig->FireRateRPM;
}

bool UMTPSFCombatComponent::CanShootByCadence(const UDA_WeaponBehaviorConfig* BehaviorConfig) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float FireInterval = GetFireIntervalSeconds(BehaviorConfig);
	if (FireInterval <= KINDA_SMALL_NUMBER)
	{
		return true;
	}

	if (LastShotWorldTimeSeconds < 0.0f)
	{
		return true;
	}

	return (World->GetTimeSeconds() - LastShotWorldTimeSeconds + KINDA_SMALL_NUMBER) >= FireInterval;
}

UClass* UMTPSFCombatComponent::ResolvePolicyClass(const UDA_WeaponBehaviorConfig* BehaviorConfig) const
{
	if (!BehaviorConfig)
	{
		return nullptr;
	}

	if (!BehaviorConfig->FirePolicyClass.IsNull())
	{
		if (UClass* LoadedPolicyClass = BehaviorConfig->FirePolicyClass.LoadSynchronous())
		{
			return LoadedPolicyClass;
		}
	}

	switch (BehaviorConfig->FireType)
	{
	case EMTPSFFireType::Projectile:
		return UMTPSFFireModePolicy_Projectile::StaticClass();
	case EMTPSFFireType::Hitscan:
	default:
		return UMTPSFFireModePolicy_Hitscan::StaticClass();
	}
}

UMTPSFFireModePolicy* UMTPSFCombatComponent::GetOrCreatePolicy(UClass* PolicyClass)
{
	if (!PolicyClass || !PolicyClass->IsChildOf(UMTPSFFireModePolicy::StaticClass()))
	{
		return nullptr;
	}

	if (TObjectPtr<UMTPSFFireModePolicy>* ExistingPolicy = PolicyCache.Find(PolicyClass))
	{
		return ExistingPolicy->Get();
	}

	UMTPSFFireModePolicy* NewPolicy = NewObject<UMTPSFFireModePolicy>(this, PolicyClass);
	if (!NewPolicy)
	{
		return nullptr;
	}

	PolicyCache.Add(PolicyClass, NewPolicy);
	return NewPolicy;
}

bool UMTPSFCombatComponent::ResolveActiveFirePolicy()
{
	if (!WeaponComponent)
	{
		return false;
	}

	FName WeaponId;
	if (!WeaponComponent->GetActiveWeaponId(WeaponId) || WeaponId.IsNone())
	{
		ActiveWeaponId = NAME_None;
		ActiveBehaviorConfig = nullptr;
		ActiveFirePolicy = nullptr;
		return false;
	}

	UDA_WeaponBehaviorConfig* BehaviorConfig = nullptr;
	if (!WeaponComponent->GetActiveWeaponBehaviorConfig(BehaviorConfig) || !BehaviorConfig)
	{
		return false;
	}

	UClass* PolicyClass = ResolvePolicyClass(BehaviorConfig);
	UMTPSFFireModePolicy* Policy = GetOrCreatePolicy(PolicyClass);
	if (!Policy)
	{
		return false;
	}

	Policy->InitializePolicy(BehaviorConfig);

	ActiveWeaponId = WeaponId;
	ActiveBehaviorConfig = BehaviorConfig;
	ActiveFirePolicy = Policy;
	OnFirePolicyResolved.Broadcast(PolicyClass);
	return true;
}

TSubclassOf<UMTPSFFireModePolicy> UMTPSFCombatComponent::GetActiveFirePolicyClass() const
{
	return ActiveFirePolicy ? ActiveFirePolicy->GetClass() : nullptr;
}

bool UMTPSFCombatComponent::GetLastShotResult(FMTPSFShotResult& OutResult) const
{
	OutResult = LastShotResult;
	return LastShotResult.bFired || LastShotResult.bOutOfAmmo || LastShotResult.HitResults.Num() > 0;
}

bool UMTPSFCombatComponent::GetLastBlockingHitTrace(FHitResult& OutHitResult) const
{
	if (LastShotResult.HitResults.Num() <= 0)
	{
		return false;
	}

	OutHitResult = LastShotResult.HitResults[0];
	return true;
}

void UMTPSFCombatComponent::BuildShotRequest(
	const UDA_WeaponBehaviorConfig* BehaviorConfig,
	FMTPSFShotRequest& OutShotRequest,
	const FMTPSFNetFireSnapshot* OptionalClientFireSnapshot)
{
	OutShotRequest = FMTPSFShotRequest();
	OutShotRequest.InstigatorActor = GetOwner();
	OutShotRequest.WeaponId = ActiveWeaponId;
	OutShotRequest.ActorsToIgnore.Add(GetOwner());

	AMTPSFWeaponBase* ActiveWeaponActor = WeaponComponent ? WeaponComponent->GetActiveWeaponActor() : nullptr;
	if (ActiveWeaponActor)
	{
		OutShotRequest.ActorsToIgnore.Add(ActiveWeaponActor);
	}

	if (!BehaviorConfig)
	{
		return;
	}

	OutShotRequest.DamageTypeId = BehaviorConfig->DamageTypeId;
	OutShotRequest.Range = BehaviorConfig->Range;
	OutShotRequest.SpreadAngleDegrees = BehaviorConfig->BaseSpreadDegrees;
	OutShotRequest.Pellets = BehaviorConfig->PelletsPerShot;
	OutShotRequest.Damage = BehaviorConfig->Damage;
	OutShotRequest.HeadshotMultiplier = BehaviorConfig->HeadshotMultiplier;
	OutShotRequest.bDispatchInterfaceDamage = BehaviorConfig->bDispatchInterfaceDamage;
	OutShotRequest.EngineDamageMode = BehaviorConfig->EngineDamageMode;
	OutShotRequest.EngineDamageTypeClass = BehaviorConfig->EngineDamageTypeClass;
	OutShotRequest.RadialInnerRadius = BehaviorConfig->RadialInnerRadius;
	OutShotRequest.RadialOuterRadius = BehaviorConfig->RadialOuterRadius;
	OutShotRequest.RadialMinimumDamage = BehaviorConfig->RadialMinimumDamage;
	OutShotRequest.RadialDamageFalloff = BehaviorConfig->RadialDamageFalloff;
	OutShotRequest.TraceChannel = BehaviorConfig->TraceChannel;
	OutShotRequest.ProjectileClass = BehaviorConfig->ProjectileClass;
	OutShotRequest.ProjectileInitialSpeed = BehaviorConfig->ProjectileInitialSpeed;

	if (OptionalClientFireSnapshot && (OptionalClientFireSnapshot->Flags & MTPSFNetFire::UseClientTraceDir) != 0)
	{
		const FVector TS = FVector(OptionalClientFireSnapshot->TraceStart);
		FVector SD = FVector(OptionalClientFireSnapshot->ShotDirection);
		if (SD.IsNearlyZero())
		{
			SD = FVector::ForwardVector;
		}
		else
		{
			SD.Normalize();
		}

		OutShotRequest.TraceStart = TS;
		OutShotRequest.ShotDirection = SD;
		OutShotRequest.MuzzleTransform = FTransform(SD.ToOrientationQuat(), TS);

		if (bDebugDrawCombatAimTraces)
		{
			const FVector AimEnd = TS + SD * OutShotRequest.Range;
			DebugDrawCombatAimLineIfEnabled(TS, AimEnd, CombatMuzzleToAimDebugColor);
		}
		return;
	}

	FVector ViewLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	FRotator ViewRotation = GetOwner() ? GetOwner()->GetActorRotation() : FRotator::ZeroRotator;

	if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
	{
		if (AController* Controller = PawnOwner->GetController())
		{
			Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}
	else if (GetOwner())
	{
		GetOwner()->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	OutShotRequest.ShotDirection = ViewRotation.Vector().GetSafeNormal();
	OutShotRequest.MuzzleTransform = FTransform(ViewRotation, ViewLocation);
	OutShotRequest.TraceStart = OutShotRequest.MuzzleTransform.GetLocation();

	FTransform ResolvedMuzzleTransform = OutShotRequest.MuzzleTransform;
	if (ActiveWeaponActor)
	{
		if (!ActiveWeaponActor->GetMuzzleTransform(ResolvedMuzzleTransform))
		{
			ResolvedMuzzleTransform = ActiveWeaponActor->GetActorTransform();
		}

		OutShotRequest.MuzzleTransform = ResolvedMuzzleTransform;
		OutShotRequest.TraceStart = ResolvedMuzzleTransform.GetLocation();
	}

	// Aim point: view camera, or top-down cursor (cached + traced like TopDownAimSystem).
	FVector AimStart = ViewLocation;
	FVector AimDir = ViewRotation.Vector().GetSafeNormal();
	FVector AimPoint = FVector::ZeroVector;
	bool bHaveAimPoint = false;

	if (AimMode == EMTPSFAimMode::TopDownMouse && IsTopDownStraightShootNoMouseAimActive())
	{
		FRotator BasisRot = ViewRotation;
		if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
		{
			if (AController* Controller = PawnOwner->GetController())
			{
				BasisRot = Controller->GetControlRotation();
			}
			else
			{
				BasisRot = PawnOwner->GetActorRotation();
			}
		}
		else if (GetOwner())
		{
			BasisRot = GetOwner()->GetActorRotation();
		}

		FRotator ShotRot = (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
			? FRotator(0.f, BasisRot.Yaw, 0.f)
			: BasisRot;
		ShotRot.Yaw = FRotator::NormalizeAxis(ShotRot.Yaw + TopDownFacingWorldYawOffsetDegrees);
		if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
		{
			ShotRot.Pitch = 0.f;
			ShotRot.Roll = 0.f;
		}
		else
		{
			ShotRot.Roll = 0.f;
		}

		AimDir = ShotRot.Vector().GetSafeNormal();
		if (AimDir.IsNearlyZero())
		{
			AimDir = FVector::ForwardVector;
		}

		AimStart = OutShotRequest.TraceStart;
		AimPoint = OutShotRequest.TraceStart + AimDir * OutShotRequest.Range;
		bHaveAimPoint = true;
	}
	else if (AimMode == EMTPSFAimMode::TopDownMouse)
	{
		UpdateTopDownAimFromInput();
		if (bHasTopDownAimLocation)
		{
			AimPoint = CachedTopDownAimLocation;
			bHaveAimPoint = true;
		}
	}

	if (!bHaveAimPoint)
	{
		if (AimMode == EMTPSFAimMode::TopDownMouse)
		{
			if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
			{
				if (APlayerController* PC = Cast<APlayerController>(PawnOwner->GetController()))
				{
					FVector MouseWorldLocation;
					FVector MouseWorldDirection;
					if (PC->DeprojectMousePositionToWorld(MouseWorldLocation, MouseWorldDirection))
					{
						AimStart = MouseWorldLocation;
						AimDir = MouseWorldDirection.GetSafeNormal();
					}
				}
			}
		}

		const FVector AimEnd = AimStart + (AimDir * OutShotRequest.Range);
		AimPoint = AimEnd;
		if (UWorld* World = GetWorld())
		{
			FCollisionQueryParams AimQueryParams(SCENE_QUERY_STAT(MTPSFAimTrace), true, GetOwner());
			AimQueryParams.bReturnPhysicalMaterial = false;
			for (AActor* IgnoredActor : OutShotRequest.ActorsToIgnore)
			{
				if (IgnoredActor)
				{
					AimQueryParams.AddIgnoredActor(IgnoredActor);
				}
			}

			FHitResult AimHit;
			if (World->LineTraceSingleByChannel(AimHit, AimStart, AimEnd, OutShotRequest.TraceChannel, AimQueryParams) && AimHit.bBlockingHit)
			{
				AimPoint = AimHit.ImpactPoint;
			}
		}
	}

	const FVector MuzzleToAim = AimPoint - OutShotRequest.TraceStart;
	if (!MuzzleToAim.IsNearlyZero())
	{
		OutShotRequest.ShotDirection = MuzzleToAim.GetSafeNormal();
	}
	else
	{
		OutShotRequest.ShotDirection = AimDir;
	}

	// Keep MuzzleTransform rotation from the weapon socket / actor (barrel alignment). ShotDirection alone drives traces
	// and projectiles; overwriting rotation here replaced the physical muzzle pose with camera aim and could make FX /
	// any consumer of MuzzleTransform disagree with the visible mesh (often read as the gun "snapping" ~180°).

	if (bDebugDrawCombatAimTraces)
	{
		DebugDrawCombatAimLineIfEnabled(AimStart, AimPoint, CombatAimTraceDebugColor);
		DebugDrawCombatAimLineIfEnabled(OutShotRequest.TraceStart, AimPoint, CombatMuzzleToAimDebugColor);
	}
}

bool UMTPSFCombatComponent::ExecuteSingleShot(FMTPSFShotResult& OutShotResult, const FMTPSFNetFireSnapshot* OptionalClientFireSnapshot)
{
	OutShotResult = FMTPSFShotResult();

	if (!WeaponComponent || !ActiveBehaviorConfig || !ActiveFirePolicy)
	{
		return false;
	}

	if (!CanShootByCadence(ActiveBehaviorConfig))
	{
		return false;
	}

	const int32 AmmoPerShot = FMath::Max(1, ActiveBehaviorConfig->AmmoPerShot);
	int32 RemainingLoadedAmmo = 0;
	if (!WeaponComponent->ConsumeAmmoForActiveWeapon(AmmoPerShot, RemainingLoadedAmmo))
	{
		OutShotResult.bFired = false;
		OutShotResult.bOutOfAmmo = true;
		return false;
	}

	FMTPSFShotRequest ShotRequest;
	BuildShotRequest(ActiveBehaviorConfig, ShotRequest, OptionalClientFireSnapshot);

	if (!ActiveFirePolicy->CanFire(ShotRequest))
	{
		OutShotResult.bFired = false;
		return false;
	}

	ActiveFirePolicy->ExecuteFire(ShotRequest, OutShotResult);
	if (OutShotResult.bFired)
	{
		if (UWorld* World = GetWorld())
		{
			LastShotWorldTimeSeconds = World->GetTimeSeconds();
		}
	}

	return OutShotResult.bFired;
}

void UMTPSFCombatComponent::DispatchShotPresentationToRemotes(const FMTPSFShotResult& ShotResult)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	TArray<FMTPSFNetShotImpactFX> Impacts;
	const int32 NumHits = ShotResult.HitResults.Num();
	const int32 NumToSend = FMath::Min(NumHits, MTPSF_MaxShotImpactFxForMulticast);
	Impacts.Reserve(NumToSend);
	for (int32 Index = 0; Index < NumToSend; ++Index)
	{
		const FHitResult& Hit = ShotResult.HitResults[Index];
		FMTPSFNetShotImpactFX Fx;
		Fx.Location = Hit.ImpactPoint;
		Fx.Normal = Hit.ImpactNormal.GetSafeNormal();
		Impacts.Add(Fx);
	}

	Multicast_PlayShotPresentation(ShotResult.bFired, ShotResult.bOutOfAmmo, ActiveWeaponId, Impacts);
}

void UMTPSFCombatComponent::Multicast_PlayShotPresentation_Implementation(
	const bool bFired,
	const bool bOutOfAmmo,
	const FName WeaponIdForFx,
	const TArray<FMTPSFNetShotImpactFX>& Impacts)
{
	AActor* OwnerActor = GetOwner();
	const ENetMode NetMode = OwnerActor ? OwnerActor->GetNetMode() : NM_Standalone;
	if (NetMode == NM_DedicatedServer)
	{
		return;
	}

	FMTPSFShotResult LocalResult;
	LocalResult.bFired = bFired;
	LocalResult.bOutOfAmmo = bOutOfAmmo;
	LocalResult.HitResults.Reserve(Impacts.Num());
	for (const FMTPSFNetShotImpactFX& Fx : Impacts)
	{
		FHitResult Hit;
		Hit.ImpactPoint = FVector(Fx.Location);
		Hit.Location = FVector(Fx.Location);
		Hit.ImpactNormal = FVector(Fx.Normal);
		Hit.Normal = FVector(Fx.Normal);
		Hit.bBlockingHit = true;
		LocalResult.HitResults.Add(Hit);
	}

	LastShotResult = LocalResult;
	OnShotResolved.Broadcast(LocalResult);
	BP_OnShotResolved(LocalResult);

	if (bOutOfAmmo && !bFired)
	{
		OnDryFire.Broadcast(WeaponIdForFx);
		BP_OnDryFire(WeaponIdForFx);
	}
}

void UMTPSFCombatComponent::Server_StartFire_Implementation(const FMTPSFNetFireSnapshot ClientFireSnapshot)
{
	StartFire_Internal(&ClientFireSnapshot);
}

bool UMTPSFCombatComponent::Server_StartFire_Validate(const FMTPSFNetFireSnapshot ClientFireSnapshot)
{
	return (ClientFireSnapshot.Flags & MTPSFNetFire::UseClientTraceDir) != 0;
}

void UMTPSFCombatComponent::Server_StopFire_Implementation()
{
	StopFire_Internal();
}

bool UMTPSFCombatComponent::Server_StopFire_Validate()
{
	return true;
}

void UMTPSFCombatComponent::Server_ReloadActiveWeapon_Implementation()
{
	ReloadActiveWeapon_Internal();
}

bool UMTPSFCombatComponent::Server_ReloadActiveWeapon_Validate()
{
	return true;
}

void UMTPSFCombatComponent::Server_SetAiming_Implementation(const bool bNewAiming)
{
	if (bIsAiming == bNewAiming)
	{
		return;
	}

	bIsAiming = bNewAiming;
	// Match authority SetAiming: OnRep does not run on the server, so listeners (AnimBP / AnimFx) must be notified here.
	OnAimingStateChanged.Broadcast(bIsAiming);
	if (AActor* OwnerActor = GetOwner())
	{
		OwnerActor->ForceNetUpdate();
	}
}

bool UMTPSFCombatComponent::Server_SetAiming_Validate(const bool bNewAiming)
{
	return true;
}

void UMTPSFCombatComponent::Multicast_NotifyReloaded_Implementation(const FName WeaponId, const int32 NewLoadedAmmo, const int32 NewReserveAmmo)
{
	AActor* OwnerActor = GetOwner();
	const ENetMode NetMode = OwnerActor ? OwnerActor->GetNetMode() : NM_Standalone;
	if (NetMode == NM_DedicatedServer)
	{
		return;
	}

	OnReloaded.Broadcast(WeaponId, NewLoadedAmmo, NewReserveAmmo);
	BP_OnReloaded(WeaponId, NewLoadedAmmo, NewReserveAmmo);
}

bool UMTPSFCombatComponent::StartFire()
{
	if (bIsFiring || !WeaponComponent)
	{
		return false;
	}

	AActor* OwnerActor = GetOwner();
	if (OwnerActor && !OwnerActor->HasAuthority())
	{
		if (!ResolveActiveFirePolicy())
		{
			return false;
		}

		FMTPSFShotRequest TempRequest;
		BuildShotRequest(ActiveBehaviorConfig, TempRequest, nullptr);

		FMTPSFNetFireSnapshot Snapshot;
		Snapshot.TraceStart = FVector_NetQuantize(TempRequest.TraceStart);
		Snapshot.ShotDirection = FVector_NetQuantizeNormal(TempRequest.ShotDirection);
		Snapshot.Flags = MTPSFNetFire::UseClientTraceDir;

		Server_StartFire(Snapshot);
		return true;
	}

	return StartFire_Internal(nullptr);
}

bool UMTPSFCombatComponent::StartFire_Internal(const FMTPSFNetFireSnapshot* OptionalClientFireSnapshot)
{
	if (bIsFiring || !WeaponComponent)
	{
		return false;
	}

	if (!ResolveActiveFirePolicy())
	{
		return false;
	}

	bIsFiring = true;
	OnFireRequested.Broadcast();

	FMTPSFShotResult ShotResult;
	const bool bFired = ExecuteSingleShot(ShotResult, OptionalClientFireSnapshot);
	LastShotResult = ShotResult;
	DispatchShotPresentationToRemotes(ShotResult);

	if (!bFired && ShotResult.bOutOfAmmo)
	{
		bIsFiring = false;
		return false;
	}

	if (!ActiveBehaviorConfig || !ActiveBehaviorConfig->bAutomatic)
	{
		bIsFiring = false;
		return bFired;
	}

	const float FireInterval = GetFireIntervalSeconds(ActiveBehaviorConfig);
	if (FireInterval <= KINDA_SMALL_NUMBER)
	{
		bIsFiring = false;
		return bFired;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(AutomaticFireTimerHandle, this, &UMTPSFCombatComponent::HandleAutomaticFireTick, FireInterval, true, FireInterval);
	}

	return bFired;
}

void UMTPSFCombatComponent::HandleAutomaticFireTick()
{
	if (!bIsFiring)
	{
		StopFire_Internal();
		return;
	}

	if (!ResolveActiveFirePolicy())
	{
		StopFire_Internal();
		return;
	}

	FMTPSFShotResult ShotResult;
	const bool bFired = ExecuteSingleShot(ShotResult, nullptr);
	LastShotResult = ShotResult;
	DispatchShotPresentationToRemotes(ShotResult);

	if (!bFired && ShotResult.bOutOfAmmo)
	{
		StopFire_Internal();
	}
}

void UMTPSFCombatComponent::StopFire()
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_StopFire();
		return;
	}

	StopFire_Internal();
}

void UMTPSFCombatComponent::StopFire_Internal()
{
	bIsFiring = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutomaticFireTimerHandle);
	}
}

bool UMTPSFCombatComponent::ReloadActiveWeapon()
{
	if (!WeaponComponent)
	{
		return false;
	}

	AActor* OwnerActor = GetOwner();
	if (OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_ReloadActiveWeapon();
		return true;
	}

	return ReloadActiveWeapon_Internal();
}

bool UMTPSFCombatComponent::ReloadActiveWeapon_Internal()
{
	if (!WeaponComponent)
	{
		return false;
	}

	FName WeaponId;
	if (!WeaponComponent->GetActiveWeaponId(WeaponId) || WeaponId.IsNone())
	{
		return false;
	}

	int32 NewLoadedAmmo = 0;
	int32 NewReserveAmmo = 0;
	if (!WeaponComponent->ReloadActiveWeapon(NewLoadedAmmo, NewReserveAmmo))
	{
		return false;
	}

	Multicast_NotifyReloaded(WeaponId, NewLoadedAmmo, NewReserveAmmo);
	return true;
}

void UMTPSFCombatComponent::SetAiming(const bool bNewAiming)
{
	AActor* OwnerActor = GetOwner();
	if (OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_SetAiming(bNewAiming);
		return;
	}

	if (bIsAiming == bNewAiming)
	{
		return;
	}

	bIsAiming = bNewAiming;
	OnAimingStateChanged.Broadcast(bIsAiming);
	if (OwnerActor)
	{
		OwnerActor->ForceNetUpdate();
	}
}

bool UMTPSFCombatComponent::TryMeleeAttack()
{
	if (!WeaponComponent)
	{
		return false;
	}

	FMTPSFWeaponSlotState ActiveState;
	return WeaponComponent->GetActiveWeaponState(ActiveState) && ActiveState.SecondaryType == EMTPSFSecondaryWeaponType::Knife;
}

FVector UMTPSFCombatComponent::GetTopDownAimWorldLocation(const bool bForceRefresh)
{
	if (bForceRefresh || !bHasTopDownAimLocation)
	{
		UpdateTopDownAimFromInput();
	}

	return CachedTopDownAimLocation;
}

void UMTPSFCombatComponent::GetTopDownAimOffsetAnglesForAnim(float& OutPitchDeg, float& OutYawDeg, const bool bUseMuzzleAsOrigin) const
{
	OutPitchDeg = 0.0f;
	OutYawDeg = 0.0f;

	if (AimMode != EMTPSFAimMode::TopDownMouse || !bHasTopDownAimLocation)
	{
		return;
	}

	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	FVector Origin = OwnerActor->GetActorLocation();
	if (bUseMuzzleAsOrigin)
	{
		FVector MuzzleLocation;
		if (TryGetActiveWeaponMuzzleWorldLocation(MuzzleLocation))
		{
			Origin = MuzzleLocation;
		}
	}

	const FVector ToAim = CachedTopDownAimLocation - Origin;
	if (ToAim.IsNearlyZero())
	{
		return;
	}

	const FRotator AimWorldRot = ToAim.Rotation();
	const FRotator RefRot = OwnerActor->GetActorRotation();
	const FRotator Delta = UKismetMathLibrary::NormalizedDeltaRotator(AimWorldRot, RefRot);
	OutPitchDeg = Delta.Pitch;
	OutYawDeg = Delta.Yaw;
}

bool UMTPSFCombatComponent::UpdateTopDownAimFromInput()
{
	if (AimMode != EMTPSFAimMode::TopDownMouse)
	{
		return false;
	}

	if (bTopDownOnlyUpdateForLocallyControlled && !IsTopDownLocallyControlledOwner())
	{
		return false;
	}

	if (TopDownAimInputMode == EMTPSFTopDownAimInputMode::JoystickVector)
	{
		const AActor* OwnerActor = GetOwner();
		if (!OwnerActor)
		{
			return false;
		}

		const FVector2D V = TopDownAimJoystickVector;
		if (V.SizeSquared() < FMath::Square(FMath::Clamp(TopDownAimJoystickDeadzone, 0.0f, 1.0f)))
		{
			// No active aim input; keep last aim point (so rotation doesn't snap), but report "no refresh".
			return bHasTopDownAimLocation;
		}

		float BasisYaw = OwnerActor->GetActorRotation().Yaw;
		if (bTopDownAimJoystickRelativeToCameraYaw)
		{
			if (APlayerController* PC = ResolveTopDownPlayerController())
			{
				if (PC->PlayerCameraManager)
				{
					BasisYaw = PC->PlayerCameraManager->GetCameraRotation().Yaw;
				}
				else
				{
					BasisYaw = PC->GetControlRotation().Yaw;
				}
			}
		}

		const FRotator YawRot(0.0f, BasisYaw, 0.0f);
		const FVector WorldForward = YawRot.RotateVector(FVector::ForwardVector);
		const FVector WorldRight = YawRot.RotateVector(FVector::RightVector);

		// X=Right, Y=Forward
		FVector Dir = WorldRight * V.X + WorldForward * V.Y;
		Dir.Z = 0.0f;
		if (Dir.IsNearlyZero())
		{
			return bHasTopDownAimLocation;
		}
		Dir.Normalize();

		const float Dist = FMath::Max(100.0f, TopDownAimJoystickAimPointDistance);
		const FVector NewAimLocation = OwnerActor->GetActorLocation() + Dir * Dist;

		const bool bAimChanged = !bHasTopDownAimLocation || !CachedTopDownAimLocation.Equals(NewAimLocation, 0.5f);
		CachedTopDownAimLocation = NewAimLocation;
		bHasTopDownAimLocation = true;
		bLastTopDownAimWasBlockingHit = false;
		RefreshTopDownDetectedAngles(CachedTopDownAimLocation);

		if (bAimChanged)
		{
			OnTopDownAimUpdated.Broadcast(CachedTopDownAimLocation);
		}
		return true;
	}

	APlayerController* PlayerController = ResolveTopDownPlayerController();
	if (!PlayerController)
	{
		return false;
	}

	FHitResult HitResult;
	if (!TryTopDownGetMouseHitResult(PlayerController, HitResult))
	{
		return false;
	}

	const FVector NewAimLocation = HitResult.bBlockingHit ? HitResult.ImpactPoint : HitResult.Location;
	const bool bAimChanged = !bHasTopDownAimLocation || !CachedTopDownAimLocation.Equals(NewAimLocation, 0.5f);

	CachedTopDownAimLocation = NewAimLocation;
	bHasTopDownAimLocation = true;
	bLastTopDownAimWasBlockingHit = HitResult.bBlockingHit;

	RefreshTopDownDetectedAngles(CachedTopDownAimLocation);

	if (bAimChanged)
	{
		OnTopDownAimUpdated.Broadcast(CachedTopDownAimLocation);
	}

	return true;
}

void UMTPSFCombatComponent::RotateCharacterTowardTopDownAim(const float DeltaTime)
{
	if (AimMode != EMTPSFAimMode::TopDownMouse)
	{
		return;
	}

	if (!bHasTopDownAimLocation && !UpdateTopDownAimFromInput())
	{
		return;
	}

	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	if (bTopDownOnlyUpdateForLocallyControlled && !IsTopDownLocallyControlledOwner())
	{
		return;
	}

	if (bTopDownRotateOnlyOnBlockingAimHit && !bLastTopDownAimWasBlockingHit)
	{
		return;
	}

	UCharacterMovementComponent* MoveComp = OwnerCharacter->GetCharacterMovement();
	if (bTopDownDisableOrientRotationToMovement && MoveComp)
	{
		MoveComp->bOrientRotationToMovement = false;
	}
	else if (bTopDownIgnoreRotationWhenOrientToMovement && MoveComp && MoveComp->bOrientRotationToMovement)
	{
		return;
	}

	FVector FacingOrigin = OwnerCharacter->GetActorLocation();
	if (bTopDownFaceUsingMuzzleBearing)
	{
		FVector MuzzleLocation;
		if (TryGetActiveWeaponMuzzleWorldLocation(MuzzleLocation))
		{
			FacingOrigin = MuzzleLocation;
		}
	}

	FVector ToAim = CachedTopDownAimLocation - FacingOrigin;

	if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
	{
		ToAim.Z = 0.0f;
	}

	if (ToAim.IsNearlyZero())
	{
		return;
	}

	if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
	{
		if (ToAim.SizeSquared2D() < FMath::Square(TopDownMinAimDistanceToRotate))
		{
			return;
		}
	}
	else if (ToAim.SizeSquared() < FMath::Square(TopDownMinAimDistanceToRotate))
	{
		return;
	}

	FRotator CurrentRotation = OwnerCharacter->GetActorRotation();
	if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
	{
		CurrentRotation.Pitch = 0.0f;
		CurrentRotation.Roll = 0.0f;
	}

	const FRotator TargetRotation = ToAim.Rotation();
	FRotator TargetFacing(0.0f, TargetRotation.Yaw, 0.0f);
	if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::FaceAimPoint3D)
	{
		TargetFacing.Pitch = TargetRotation.Pitch;
		TargetFacing.Roll = 0.0f;
	}

	TargetFacing.Yaw = FRotator::NormalizeAxis(TargetFacing.Yaw + TopDownFacingWorldYawOffsetDegrees);

	const float YawError = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentRotation.Yaw, TargetFacing.Yaw));
	const float PitchError = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentRotation.Pitch, TargetFacing.Pitch));
	const bool bYawOk = YawError < TopDownMinYawDeltaToRotate;
	const bool bPitchOk = PitchError < TopDownMinPitchDeltaToRotate;
	if (bYawOk && bPitchOk)
	{
		return;
	}

	FRotator NewRotation = FMath::RInterpTo(CurrentRotation, TargetFacing, DeltaTime, TopDownRotationSpeed);
	if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
	{
		NewRotation.Pitch = 0.0f;
		NewRotation.Roll = 0.0f;
	}
	else
	{
		NewRotation.Roll = 0.0f;
	}

	// Always drive the actor root so the mesh faces the shot; also sync controller yaw for spring arm / top-down camera.
	if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::YawOnly)
	{
		OwnerCharacter->SetActorRotation(FRotator(0.0f, NewRotation.Yaw, 0.0f));
	}
	else
	{
		OwnerCharacter->SetActorRotation(NewRotation);
	}

	if (AController* Controller = OwnerCharacter->GetController())
	{
		FRotator ControlRotation = Controller->GetControlRotation();
		ControlRotation.Yaw = NewRotation.Yaw;
		if (TopDownFacingMode == EMTPSFTopDownCombatFacingMode::FaceAimPoint3D &&
			bTopDownRotateViaControllerWhenPossible &&
			OwnerCharacter->bUseControllerRotationPitch)
		{
			ControlRotation.Pitch = NewRotation.Pitch;
		}
		Controller->SetControlRotation(ControlRotation);
	}
}

bool UMTPSFCombatComponent::IsTopDownStraightShootNoMouseAimActive() const
{
	return AimMode == EMTPSFAimMode::TopDownMouse
		&& TopDownAimInputMode == EMTPSFTopDownAimInputMode::MousePointer
		&& bTopDownStraightShootNoMouseAim;
}

APlayerController* UMTPSFCombatComponent::ResolveTopDownPlayerController() const
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		if (const UWorld* World = GetWorld())
		{
			return World->GetFirstPlayerController();
		}
		return nullptr;
	}

	if (APlayerController* PC = Cast<APlayerController>(OwnerPawn->GetController()))
	{
		return PC;
	}

	if (APlayerController* PC = Cast<APlayerController>(OwnerPawn->GetInstigatorController()))
	{
		return PC;
	}

	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && PC->GetPawn() == OwnerPawn)
			{
				return PC;
			}
		}
	}

	return nullptr;
}

bool UMTPSFCombatComponent::IsTopDownLocallyControlledOwner() const
{
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		return OwnerPawn->IsLocallyControlled();
	}

	return true;
}

bool UMTPSFCombatComponent::IsTopDownSelfOrAttachedActor(const AActor* CandidateActor) const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !CandidateActor)
	{
		return false;
	}

	if (CandidateActor == OwnerActor)
	{
		return true;
	}

	const AActor* ParentActor = CandidateActor;
	while (ParentActor)
	{
		if (ParentActor == OwnerActor)
		{
			return true;
		}

		ParentActor = ParentActor->GetAttachParentActor();
	}

	return false;
}

bool UMTPSFCombatComponent::TryTopDownTraceFromScreenPosition(
	APlayerController* PlayerController,
	const float ScreenX,
	const float ScreenY,
	FHitResult& OutHitResult) const
{
	if (!PlayerController)
	{
		return false;
	}

	FVector WorldOrigin;
	FVector WorldDirection;
	if (!PlayerController->DeprojectScreenPositionToWorld(ScreenX, ScreenY, WorldOrigin, WorldDirection))
	{
		return false;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FHitResult FilteredHitResult;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MTPSFTopDownScreenTrace), bTopDownTraceComplex, GetOwner());
	QueryParams.bReturnPhysicalMaterial = false;
	QueryParams.AddIgnoredActor(GetOwner());

	if (const AActor* OwnerActor = GetOwner())
	{
		TArray<AActor*> AttachedActors;
		OwnerActor->GetAttachedActors(AttachedActors, true, true);
		for (AActor* AttachedActor : AttachedActors)
		{
			QueryParams.AddIgnoredActor(AttachedActor);
		}
	}

	const FVector TraceEnd = WorldOrigin + (WorldDirection.GetSafeNormal() * TopDownMaxAimTraceDistance);
	if (World->LineTraceSingleByChannel(FilteredHitResult, WorldOrigin, TraceEnd, TopDownTraceChannel, QueryParams))
	{
		OutHitResult = FilteredHitResult;
		const FVector HitPos = FilteredHitResult.bBlockingHit ? FilteredHitResult.ImpactPoint : FilteredHitResult.Location;
		DebugDrawCombatAimLineIfEnabled(WorldOrigin, HitPos, CombatAimTraceDebugColor);
		return true;
	}

	if (bTopDownUseScreenPlaneFallback)
	{
		FVector PlanePoint;
		if (TryTopDownProjectScreenToOwnerPlane(PlayerController, ScreenX, ScreenY, PlanePoint))
		{
			OutHitResult = FHitResult();
			OutHitResult.Location = PlanePoint;
			OutHitResult.ImpactPoint = PlanePoint;
			OutHitResult.bBlockingHit = false;
			DebugDrawCombatAimLineIfEnabled(WorldOrigin, PlanePoint, CombatAimTraceDebugColor);
			return true;
		}
	}

	return false;
}

bool UMTPSFCombatComponent::TryTopDownProjectScreenToOwnerPlane(
	APlayerController* PlayerController,
	const float ScreenX,
	const float ScreenY,
	FVector& OutWorldPoint) const
{
	if (!PlayerController || !GetOwner())
	{
		return false;
	}

	FVector WorldOrigin;
	FVector WorldDirection;
	if (!PlayerController->DeprojectScreenPositionToWorld(ScreenX, ScreenY, WorldOrigin, WorldDirection))
	{
		return false;
	}

	const FVector PlaneOrigin = GetOwner()->GetActorLocation();
	const FVector PlaneNormal = FVector::UpVector;
	const float Denominator = FVector::DotProduct(WorldDirection, PlaneNormal);
	if (FMath::IsNearlyZero(Denominator))
	{
		return false;
	}

	const float T = FVector::DotProduct(PlaneOrigin - WorldOrigin, PlaneNormal) / Denominator;
	OutWorldPoint = WorldOrigin + (WorldDirection * FMath::Max(T, 0.0f));
	return !OutWorldPoint.ContainsNaN();
}

bool UMTPSFCombatComponent::TryTopDownGetMouseHitResult(APlayerController* PlayerController, FHitResult& OutHitResult) const
{
	if (!PlayerController)
	{
		return false;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!MTPSF_TryGetTopDownScreenPointer(PlayerController, MouseX, MouseY))
	{
		return false;
	}

	if (PlayerController->GetHitResultAtScreenPosition(
			FVector2D(MouseX, MouseY),
			TopDownTraceChannel,
			bTopDownTraceComplex,
			OutHitResult))
	{
		if (!bTopDownIgnoreSelfAndAttachedHits || !IsTopDownSelfOrAttachedActor(OutHitResult.GetActor()))
		{
			if (bDebugDrawCombatAimTraces)
			{
				FVector RayOrigin;
				FVector RayDir;
				if (PlayerController->DeprojectScreenPositionToWorld(MouseX, MouseY, RayOrigin, RayDir))
				{
					const FVector HitPos = OutHitResult.bBlockingHit ? OutHitResult.ImpactPoint : OutHitResult.Location;
					DebugDrawCombatAimLineIfEnabled(RayOrigin, HitPos, CombatAimTraceDebugColor);
				}
			}
			return true;
		}
	}

	return TryTopDownTraceFromScreenPosition(PlayerController, MouseX, MouseY, OutHitResult);
}

bool UMTPSFCombatComponent::TryGetActiveWeaponMuzzleWorldLocation(FVector& OutMuzzle) const
{
	OutMuzzle = FVector::ZeroVector;
	if (!WeaponComponent)
	{
		return false;
	}

	AMTPSFWeaponBase* ActiveWeapon = WeaponComponent->GetActiveWeaponActor();
	if (!ActiveWeapon)
	{
		return false;
	}

	FTransform MuzzleTransform;
	if (ActiveWeapon->GetMuzzleTransform(MuzzleTransform))
	{
		OutMuzzle = MuzzleTransform.GetLocation();
		return true;
	}

	OutMuzzle = ActiveWeapon->GetActorLocation();
	return true;
}

void UMTPSFCombatComponent::DebugDrawCombatAimLineIfEnabled(const FVector& LineStart, const FVector& LineEnd, const FColor& Color) const
{
	if (!bDebugDrawCombatAimTraces || LineStart.Equals(LineEnd, 0.5f))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	DrawDebugLine(
		World,
		LineStart,
		LineEnd,
		Color,
		false,
		CombatAimTraceDebugDuration,
		0,
		CombatAimTraceDebugThickness);
}

void UMTPSFCombatComponent::RefreshTopDownDetectedAngles(const FVector& AimLocation)
{
	if (!GetOwner())
	{
		return;
	}

	const FVector OwnerLocation = GetOwner()->GetActorLocation();
	const FVector ToAim = AimLocation - OwnerLocation;
	if (ToAim.IsNearlyZero())
	{
		return;
	}

	const FRotator FullLook = ToAim.Rotation();
	TopDownDetectedAimPitchDegrees = FullLook.Pitch;

	FVector ToAimGround = ToAim;
	ToAimGround.Z = 0.0f;
	if (!ToAimGround.IsNearlyZero())
	{
		TopDownDetectedAimYawDegrees = ToAimGround.Rotation().Yaw;
	}
	else
	{
		TopDownDetectedAimYawDegrees = FullLook.Yaw;
	}
}

void UMTPSFCombatComponent::AddTopDownCameraOrbitYawDegrees(const float DeltaYawDegrees)
{
	if (FMath::IsNearlyZero(DeltaYawDegrees))
	{
		return;
	}

	TopDownOrbitAccumulatedYawDegrees += DeltaYawDegrees;
	TopDownOrbitAccumulatedYawDegrees = FRotator::NormalizeAxis(TopDownOrbitAccumulatedYawDegrees);
}

void UMTPSFCombatComponent::AddTopDownCameraOrbitPitchDegrees(const float DeltaPitchDegrees)
{
	if (FMath::IsNearlyZero(DeltaPitchDegrees))
	{
		return;
	}

	TopDownOrbitAccumulatedPitchDegrees += DeltaPitchDegrees;
}

bool UMTPSFCombatComponent::ShouldApplyTopDownCameraOrbit(APlayerController* PlayerController) const
{
	if (!bTopDownEnableCameraOrbitYaw || !PlayerController)
	{
		return false;
	}

	switch (TopDownCameraOrbitMouseButton)
	{
	case EMTPSFTopDownCameraOrbitMouseButton::Always:
		return true;
	case EMTPSFTopDownCameraOrbitMouseButton::RightMouse:
		return PlayerController->IsInputKeyDown(EKeys::RightMouseButton);
	case EMTPSFTopDownCameraOrbitMouseButton::MiddleMouse:
		return PlayerController->IsInputKeyDown(EKeys::MiddleMouseButton);
	case EMTPSFTopDownCameraOrbitMouseButton::LeftMouse:
		return PlayerController->IsInputKeyDown(EKeys::LeftMouseButton);
	default:
		return false;
	}
}

USpringArmComponent* UMTPSFCombatComponent::ResolveTopDownOrbitSpringArm()
{
	if (CachedTopDownOrbitSpringArm.Get())
	{
		return CachedTopDownOrbitSpringArm.Get();
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	TArray<USpringArmComponent*> SpringArms;
	OwnerActor->GetComponents<USpringArmComponent>(SpringArms);

	USpringArmComponent* Fallback = nullptr;
	for (USpringArmComponent* Arm : SpringArms)
	{
		if (!Arm)
		{
			continue;
		}

		if (!Fallback)
		{
			Fallback = Arm;
		}

		if (!TopDownOrbitSpringArmTag.IsNone() && Arm->ComponentHasTag(TopDownOrbitSpringArmTag))
		{
			CachedTopDownOrbitSpringArm = Arm;
			return Arm;
		}
	}

	if (!TopDownOrbitSpringArmTag.IsNone())
	{
		return nullptr;
	}

	CachedTopDownOrbitSpringArm = Fallback;
	return Fallback;
}

USpringArmComponent* UMTPSFCombatComponent::ResolveTopDownCameraSpringArmForTopDown()
{
	if (!TopDownEdgeScrollSpringArmTag.IsNone())
	{
		return ResolveTopDownEdgeScrollSpringArm();
	}

	return ResolveTopDownOrbitSpringArm();
}

void UMTPSFCombatComponent::EnsureTopDownSpringArmDetachedFromPawnControlRotation()
{
	if (!bTopDownOrbitDisablePawnControlRotationOnArm)
	{
		return;
	}

	if (!bTopDownEnableCameraOrbitYaw && !bTopDownEnableEdgeScrollCamera)
	{
		return;
	}

	USpringArmComponent* Arm = ResolveTopDownCameraSpringArmForTopDown();
	if (!Arm)
	{
		return;
	}

	if (Arm->bUsePawnControlRotation)
	{
		Arm->bUsePawnControlRotation = false;
	}

	TArray<USceneComponent*> Descendants;
	Arm->GetChildrenComponents(true, Descendants);
	for (USceneComponent* Child : Descendants)
	{
		if (UCameraComponent* Cam = Cast<UCameraComponent>(Child))
		{
			Cam->bUsePawnControlRotation = false;
		}
	}
}

void UMTPSFCombatComponent::ApplyTopDownSpringArmCameraPose()
{
	if (!bTopDownEnableCameraOrbitYaw && !bTopDownEnableEdgeScrollCamera)
	{
		return;
	}

	USpringArmComponent* Arm = ResolveTopDownCameraSpringArmForTopDown();
	if (!Arm)
	{
		return;
	}

	EnsureTopDownSpringArmDetachedFromPawnControlRotation();

	if (!bTopDownSpringArmBaselineCaptured)
	{
		TopDownSpringArmBaselineRelativeRotation = Arm->GetRelativeRotation();
		TopDownSpringArmBaselineArmLength = Arm->TargetArmLength;
		bTopDownSpringArmBaselineCaptured = true;
	}

	FRotator R = TopDownSpringArmBaselineRelativeRotation;
	R.Yaw += TopDownOrbitAccumulatedYawDegrees;
	R.Yaw = FRotator::NormalizeAxis(R.Yaw);

	float Len = TopDownSpringArmBaselineArmLength;

	if (bTopDownEnableEdgeScrollCamera)
	{
		R.Pitch = TopDownSpringArmBaselineRelativeRotation.Pitch + TopDownOrbitAccumulatedPitchDegrees +
			TopDownEdgeScrollSmoothedStrength * TopDownEdgeScrollExtraPitchDegrees;
		Len += TopDownEdgeScrollSmoothedStrength * TopDownEdgeScrollExtraArmLength;
	}
	else
	{
		R.Pitch = TopDownSpringArmBaselineRelativeRotation.Pitch + TopDownOrbitAccumulatedPitchDegrees;
	}

	R.Pitch = FMath::Clamp(R.Pitch, TopDownOrbitPitchMinDegrees, TopDownOrbitPitchMaxDegrees);

	Arm->SetRelativeRotation(R);
	Arm->TargetArmLength = Len;
}

void UMTPSFCombatComponent::InvalidateTopDownSpringArmBaseline()
{
	bTopDownSpringArmBaselineCaptured = false;
	TopDownOrbitAccumulatedYawDegrees = 0.0f;
	TopDownOrbitAccumulatedPitchDegrees = 0.0f;
}

EMTPSFAimMode UMTPSFCombatComponent::GetMTPSFCameraRigAimMode_Implementation() const
{
	return AimMode;
}

void UMTPSFCombatComponent::SetMTPSFCameraRigAimMode_Implementation(const EMTPSFAimMode NewAimMode)
{
	AimMode = NewAimMode;
}

void UMTPSFCombatComponent::NotifyMTPSFCameraRigAppliedTopDownPreset_Implementation()
{
	InvalidateTopDownSpringArmBaseline();
}

void UMTPSFCombatComponent::RestoreTopDownSpringArmCameraToBaseline()
{
	if (bTopDownSpringArmBaselineCaptured && bTopDownRestoreSpringArmTransformWhenLeavingMode)
	{
		if (USpringArmComponent* Arm = ResolveTopDownCameraSpringArmForTopDown())
		{
			Arm->TargetArmLength = TopDownSpringArmBaselineArmLength;
			Arm->SetRelativeRotation(TopDownSpringArmBaselineRelativeRotation);
		}
	}

	TopDownOrbitAccumulatedYawDegrees = 0.0f;
	TopDownOrbitAccumulatedPitchDegrees = 0.0f;
	TopDownEdgeScrollSmoothedStrength = 0.0f;
	bTopDownSpringArmBaselineCaptured = false;
	CachedTopDownOrbitSpringArm = nullptr;
	CachedTopDownEdgeScrollSpringArm = nullptr;
}

void UMTPSFCombatComponent::ApplyTopDownCameraOrbitFromMouse()
{
	if (AimMode != EMTPSFAimMode::TopDownMouse || !bTopDownEnableCameraOrbitYaw)
	{
		return;
	}

	if (bTopDownOnlyUpdateForLocallyControlled && !IsTopDownLocallyControlledOwner())
	{
		return;
	}

	APlayerController* PC = ResolveTopDownPlayerController();
	if (!ShouldApplyTopDownCameraOrbit(PC))
	{
		return;
	}

	float DeltaX = 0.0f;
	float DeltaY = 0.0f;
	PC->GetInputMouseDelta(DeltaX, DeltaY);

	if (!FMath::IsNearlyZero(DeltaX))
	{
		TopDownOrbitAccumulatedYawDegrees += DeltaX * TopDownCameraOrbitYawSensitivity;
		TopDownOrbitAccumulatedYawDegrees = FRotator::NormalizeAxis(TopDownOrbitAccumulatedYawDegrees);
	}
}

USpringArmComponent* UMTPSFCombatComponent::ResolveTopDownEdgeScrollSpringArm()
{
	if (!TopDownEdgeScrollSpringArmTag.IsNone())
	{
		if (CachedTopDownEdgeScrollSpringArm.Get())
		{
			return CachedTopDownEdgeScrollSpringArm.Get();
		}

		AActor* OwnerActor = GetOwner();
		if (!OwnerActor)
		{
			return nullptr;
		}

		TArray<USpringArmComponent*> SpringArms;
		OwnerActor->GetComponents<USpringArmComponent>(SpringArms);
		for (USpringArmComponent* Arm : SpringArms)
		{
			if (Arm && Arm->ComponentHasTag(TopDownEdgeScrollSpringArmTag))
			{
				CachedTopDownEdgeScrollSpringArm = Arm;
				return Arm;
			}
		}

		return nullptr;
	}

	return ResolveTopDownOrbitSpringArm();
}

void UMTPSFCombatComponent::ApplyTopDownEdgeScrollCamera(const float DeltaTime)
{
	if (!bTopDownEnableEdgeScrollCamera)
	{
		TopDownEdgeScrollSmoothedStrength = 0.0f;
		return;
	}

	APlayerController* PC = ResolveTopDownPlayerController();
	if (!PC)
	{
		return;
	}

	int32 SizeX = 0;
	int32 SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	if (SizeX <= 1 || SizeY <= 1)
	{
		return;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!MTPSF_TryGetTopDownScreenPointer(PC, MouseX, MouseY))
	{
		return;
	}

	const float MaxX = FMath::Max(0.0f, float(SizeX - 1));
	const float MaxY = FMath::Max(0.0f, float(SizeY - 1));
	MouseX = FMath::Clamp(MouseX, 0.0f, MaxX);
	MouseY = FMath::Clamp(MouseY, 0.0f, MaxY);

	const float B = FMath::Max(1.0f, TopDownEdgeScrollBorderPixels);

	auto BandStrength = [B](const float DistanceFromOuterEdge) -> float
	{
		if (DistanceFromOuterEdge >= B)
		{
			return 0.0f;
		}
		return 1.0f - (DistanceFromOuterEdge / B);
	};

	float MaxStrength = 0.0f;
	MaxStrength = FMath::Max(MaxStrength, BandStrength(MouseX));
	MaxStrength = FMath::Max(MaxStrength, BandStrength(MaxX - MouseX));
	MaxStrength = FMath::Max(MaxStrength, BandStrength(MouseY));
	MaxStrength = FMath::Max(MaxStrength, BandStrength(MaxY - MouseY));

	const float InterpSpeed = FMath::Max(0.0f, TopDownEdgeScrollInterpSpeed);
	TopDownEdgeScrollSmoothedStrength = FMath::FInterpTo(
		TopDownEdgeScrollSmoothedStrength,
		MaxStrength,
		DeltaTime,
		InterpSpeed > KINDA_SMALL_NUMBER ? InterpSpeed : 10000.0f);
}
