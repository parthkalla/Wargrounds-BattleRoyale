#include "Weapons/BR_ArsenalComponent.h"
#include "Items/BR_ItemTransforms.h"
#include "Weapons/BR_GunTypes.h"
#include "Weapons/BR_WeaponPickup.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimMontage.h"
#include "Animations/BR_LocomotionAnimInstance.h"
#include "Items/BR_BackpackComponent.h"
#include "Items/BR_ItemPickup.h"
#include "Items/BR_ItemTypes.h"
#include "AnimationRuntime.h"
#include "Camera/CameraTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "Audio/BR_Audio.h"
#include "TimerManager.h"
#include "Vehicles/BR_VehicleBase.h"
#include "Vehicles/BR_Aircraft.h"
#include "Vehicles/BR_Car.h"
#include "Game/BR_Fx.h"

namespace BRArsenal
{
	static USkeletalMeshComponent* VisualMesh(const ACharacter* Character)
	{
		if (!Character)
		{
			return nullptr;
		}
		for (UActorComponent* Component : const_cast<ACharacter*>(Character)->GetComponents())
		{
			if (USkeletalMeshComponent* Skeletal = Cast<USkeletalMeshComponent>(Component))
			{
				if (Skeletal->GetFName() == TEXT("ThirdPersonBody"))
				{
					return Skeletal;
				}
			}
		}
		return const_cast<ACharacter*>(Character)->GetMesh();
	}
	const TCHAR* MuzzleFlash = TEXT("/Game/Assets/Particles/Particles/P_Weapon_Fired.P_Weapon_Fired");
	const TCHAR* ImpactRock = TEXT("/Game/DEFINITIVE_FPS_KIT/Niagara_VFX/Niagara/Impact/Impact_Rock.Impact_Rock");
	const TCHAR* ImpactBlood = TEXT("/Game/DEFINITIVE_FPS_KIT/Niagara_VFX/Niagara/Impact/Impact_Blood.Impact_Blood");
	const TCHAR* BulletDecal = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Materials/Bullet_Impact_Decals/MI_Base_Bullet_Impact_Decal_Inst1.MI_Base_Bullet_Impact_Decal_Inst1");
	const TCHAR* ImpactSound = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Sound/Bullet_Impact_Sounds/Concrete/Concrete_Bullet_Hit_1.Concrete_Bullet_Hit_1");
	const TCHAR* DrySound = TEXT("/FPSAnimationPack/SFX/General/S_FireMode.S_FireMode");
	const TCHAR* PickupSound = TEXT("/FPSAnimationPack/SFX/General/S_Pickup.S_Pickup");
	const TCHAR* EquipSound = TEXT("/FPSAnimationPack/SFX/General/S_Equip.S_Equip");
	const TCHAR* AimInSound = TEXT("/FPSAnimationPack/SFX/General/S_Aim_In.S_Aim_In");
	const TCHAR* SuppressedRifle = TEXT("/Game/Assets/Audio/Wave_Fire_M4_Suppressor.Wave_Fire_M4_Suppressor");
	const TCHAR* SuppressedHeavy = TEXT("/Game/Assets/Audio/Wave_Fire_AK_Suppressor.Wave_Fire_AK_Suppressor");
	const TCHAR* SuppressedSniper = TEXT("/Game/Assets/Audio/Wave_Fire_AWM_Suppressor.Wave_Fire_AWM_Suppressor");

	template <typename T>
	T* Load(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	template <typename T>
	T* Load(const FSoftObjectPath& Path)
	{
		return Path.IsValid() ? Cast<T>(Path.TryLoad()) : nullptr;
	}

	FVector GroundBelow(UWorld* World, const FVector& From, const AActor* Ignore)
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRDropTrace), false, Ignore);
		if (World->LineTraceSingleByChannel(Hit, From + FVector(0.f, 0.f, 50.f), From - FVector(0.f, 0.f, 5000.f), ECC_Visibility, Params))
		{
			return Hit.ImpactPoint;
		}
		return From;
	}
}

UBR_ArsenalComponent::UBR_ArsenalComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetIsReplicatedByDefault(true);
	Slots.SetNum(NumSlots);
}

void UBR_ArsenalComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Slots.Num() != NumSlots)
	{
		Slots.SetNum(NumSlots);
	}
}

void UBR_ArsenalComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (WeaponMesh)
	{
		WeaponMesh->DestroyComponent();
		WeaponMesh = nullptr;
	}
	for (UStaticMeshComponent* Mesh : AttachMeshes)
	{
		if (Mesh)
		{
			Mesh->DestroyComponent();
		}
	}
	AttachMeshes.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimer);
	}
	Super::EndPlay(EndPlayReason);
}

ACharacter* UBR_ArsenalComponent::GetCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

bool UBR_ArsenalComponent::IsArmed() const
{
	return Slots.IsValidIndex(ActiveSlot) && !Slots[ActiveSlot].IsEmpty();
}

const FBR_GunSpec* UBR_ArsenalComponent::GetActiveSpec() const
{
	return IsArmed() ? BRGuns::Get(Slots[ActiveSlot].Gun) : nullptr;
}

bool UBR_ArsenalComponent::CanUseWeapon() const
{
	const ABR_Character* C = Cast<ABR_Character>(GetOwner());
	if (!IsArmed() || !C || C->GetAttachParentActor())
	{
		return false;
	}
	if (C->SkydiveComponent && C->SkydiveComponent->bIsSkydiving)
	{
		return false;
	}
	if (C->SwimComponent && C->SwimComponent->IsSwimming())
	{
		return false;
	}
	if (C->DamageReceiverComponent && C->DamageReceiverComponent->GetHealth() <= 0.f)
	{
		return false;
	}
	return true;
}

void UBR_ArsenalComponent::ServerUseVehicle_Implementation(ABR_VehicleBase* Vehicle)
{
	APawn* Pawn = GetOwningPawn();
	if (!Vehicle || !Pawn)
	{
		return;
	}
	if (Vehicle->Occupants.Contains(Pawn))
	{
		Vehicle->ExitSeat(Pawn);
	}
	else if (!Pawn->GetAttachParentActor() && FVector::Dist(Pawn->GetActorLocation(), Vehicle->GetActorLocation()) < 3000.f)
	{
		bAiming = false;
		Vehicle->TryEnter(Pawn);
	}
}

void UBR_ArsenalComponent::ServerUseCar_Implementation(ABR_Car* Car)
{
	APawn* Pawn = GetOwningPawn();
	if (Car && Pawn && !Pawn->GetAttachParentActor() && FVector::Dist(Pawn->GetActorLocation(), Car->GetActorLocation()) < 1500.f)
	{
		bAiming = false;
		Car->Enter(Pawn);
	}
}

float UBR_ArsenalComponent::GetReloadProgress() const
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	const UWorld* World = GetWorld();
	if (!bReloading || !Spec || !World || Spec->ReloadTime <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp(1.f - static_cast<float>(ReloadEndTime - World->GetTimeSeconds()) / Spec->ReloadTime, 0.f, 1.f);
}

float UBR_ArsenalComponent::GetTimeSinceHit() const
{
	const UWorld* World = GetWorld();
	return World ? static_cast<float>(World->GetTimeSeconds() - LastHitTime) : 100.f;
}

void UBR_ArsenalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetCharacter())
	{
		return;
	}
	const bool bLocal = IsLocallyControlled();
	if (bLocal)
	{
		TickLocalInput(DeltaTime);
	}
	UpdateMovementAndAnim(DeltaTime);
	UpdateWeaponMesh(DeltaTime);
	UpdateAttachments();
	UpdateHolsters();
	if (IsServer())
	{
		if (const UBR_BackpackComponent* Bag = GetOwner()->FindComponentByClass<UBR_BackpackComponent>())
		{
			for (FBR_GunSlot& Slot : Slots)
			{
				const FBR_GunSpec* Gun = BRGuns::Get(Slot.Gun);
				const int32 Want = Gun ? Bag->CountItem(BRItems::IndexOf(Gun->Ammo)) : 0;
				if (Slot.Reserve != Want)
				{
					Slot.Reserve = Want;
				}
			}
		}
	}
	if (bLocal && GetOwningPlayerController())
	{
		UpdateCamera(DeltaTime);
		FocusTimer -= DeltaTime;
		if (FocusTimer <= 0.f)
		{
			UpdateFocus();
			FocusTimer = 0.15f;
		}
	}

	float Base = 2.f;
	if (const FBR_GunSpec* Spec = GetActiveSpec())
	{
		Base = FMath::Lerp(Spec->HipSpread, Spec->AdsSpread, AdsAlpha);
		if (const UCharacterMovementComponent* Move = GetCharacter()->GetCharacterMovement())
		{
			if (Move->IsFalling())
			{
				Base *= 2.5f;
			}
			else if (Move->Velocity.Size2D() > 50.f)
			{
				Base *= IsAiming() ? 1.4f : 1.6f;
			}
			if (Move->IsCrouching())
			{
				Base *= 0.75f;
			}
		}
	}
	CurrentSpread = CurrentSpread < Base ? Base : FMath::FInterpTo(CurrentSpread, Base, DeltaTime, 5.f);
}

void UBR_ArsenalComponent::TickLocalInput(float DeltaTime)
{
	const APawn* Pawn = GetOwningPawn();
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		TickBotInput();
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::One)) { RequestEquip(ActiveSlot == 0 ? INDEX_NONE : 0); }
	if (PC->WasInputKeyJustPressed(EKeys::Two)) { RequestEquip(ActiveSlot == 1 ? INDEX_NONE : 1); }
	if (PC->WasInputKeyJustPressed(EKeys::Three)) { RequestEquip(ActiveSlot == PistolSlot ? INDEX_NONE : PistolSlot); }
	if (PC->WasInputKeyJustPressed(EKeys::X)) { RequestEquip(INDEX_NONE); }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) || PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		const int32 Step = PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) ? NumSlots - 1 : 1;
		for (int32 i = 1; i <= NumSlots; ++i)
		{
			const int32 S = ((ActiveSlot < 0 ? 0 : ActiveSlot) + Step * i) % NumSlots;
			if (!Slots[S].IsEmpty())
			{
				RequestEquip(S);
				break;
			}
		}
	}
	const bool bUseKey = PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::E);
	UBR_BackpackComponent* Bag = GetOwner()->FindComponentByClass<UBR_BackpackComponent>();
	ABR_ItemPickup* FocusedItem = Bag ? Bag->GetFocusedItem() : nullptr;
	const float GunFocusDistance = FocusedPickup.IsValid() ? static_cast<float>(FVector::Dist(FocusedPickup->GetActorLocation(), Pawn->GetActorLocation() - FVector(0.f, 0.f, 60.f))) : 1.e9f;
	if (bUseKey && FocusedItem && Bag->GetFocusDistance() < GunFocusDistance)
	{
		Bag->RequestPickup(FocusedItem);
	}
	else if (bUseKey && FocusedPickup.IsValid())
	{
		RequestPickup(FocusedPickup.Get());
	}
	else if (bUseKey)
	{
		ABR_VehicleBase* Vehicle = Cast<ABR_VehicleBase>(Pawn->GetAttachParentActor());
		if (!Vehicle)
		{
			Vehicle = ABR_Aircraft::FindEnterable(Pawn);
		}
		if (Vehicle)
		{
			if (GetOwner()->HasAuthority())
			{
				ServerUseVehicle_Implementation(Vehicle);
			}
			else
			{
				ServerUseVehicle(Vehicle);
			}
		}
		else if (ABR_Car* Car = ABR_Car::FindEnterable(Pawn))
		{
			if (GetOwner()->HasAuthority())
			{
				ServerUseCar_Implementation(Car);
			}
			else
			{
				ServerUseCar(Car);
			}
		}
	}
	if (PC->WasInputKeyJustPressed(EKeys::G))
	{
		RequestDrop();
	}
	if (PC->WasInputKeyJustPressed(EKeys::R))
	{
		RequestReload();
	}
	if (PC->WasInputKeyJustPressed(EKeys::B))
	{
		bPreferMagnified = !bPreferMagnified;
	}
	if (PC->WasInputKeyJustPressed(EKeys::V))
	{
		bIronSightMode = !bIronSightMode;
	}

	bool bWantAim = DebugAim >= 0 ? DebugAim > 0 : PC->IsInputKeyDown(EKeys::RightMouseButton);
	const bool bInventoryOpen = Bag && Bag->IsInventoryOpen();
	bWantAim = bWantAim && CanUseWeapon() && !bReloading && !bInventoryOpen;
	if (bWantAim != bAiming)
	{
		bAiming = bWantAim;
		if (!IsServer())
		{
			ServerSetAiming(bWantAim);
		}
		if (bWantAim)
		{
			if (ABR_Character* C = Cast<ABR_Character>(GetOwner()))
			{
				if (C->IsSprinting())
				{
					C->DebugSetSprint(false);
				}
			}
			BRFx::OwnerSound(this, BRArsenal::Load<USoundBase>(BRArsenal::AimInSound), 0.5f);
		}
	}

	const bool bTrigger = DebugTrigger >= 0 ? DebugTrigger > 0 : (PC->IsInputKeyDown(EKeys::LeftMouseButton) && !bInventoryOpen);
	if (!bTrigger)
	{
		bFiredThisPress = false;
	}
	else
	{
		TryFire();
	}
}

void UBR_ArsenalComponent::TickBotInput()
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn || !Pawn->GetController())
	{
		return;
	}
	const bool bWantAim = DebugAim > 0 && CanUseWeapon() && !bReloading;
	if (bWantAim != bAiming)
	{
		bAiming = bWantAim;
		if (bWantAim)
		{
			if (ABR_Character* C = Cast<ABR_Character>(GetOwner()))
			{
				if (C->IsSprinting())
				{
					C->DebugSetSprint(false);
				}
			}
		}
	}
	if (DebugTrigger > 0)
	{
		TryFire();
	}
	else
	{
		bFiredThisPress = false;
	}
}

void UBR_ArsenalComponent::DropEverything()
{
	const APawn* Pawn = GetOwningPawn();
	if (!IsServer() || !Pawn)
	{
		return;
	}
	for (int32 i = 0; i < NumSlots; ++i)
	{
		const FVector Offset = FRotator(0.f, i * 120.f + FMath::FRandRange(-20.f, 20.f), 0.f).Vector() * 110.f;
		DropSlotAt(i, Pawn->GetActorLocation() + Offset);
	}
	ActiveSlot = INDEX_NONE;
	OnRep_Loadout();
}

void UBR_ArsenalComponent::TraceShot(const FVector& Start, const FVector& Dir, float Range, FHitResult& OutHit, FVector& OutEnd) const
{
	UWorld* World = GetWorld();
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_Vehicle);
	Objects.AddObjectTypesToQuery(ECC_Destructible);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRShot), true, GetOwner());
	Params.bReturnPhysicalMaterial = false;

	const FVector To = Start + Dir * Range;
	FVector From = Start;
	OutHit = FHitResult();
	OutEnd = To;
	for (int32 Pass = 0; Pass < 4; ++Pass)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByObjectType(Hit, From, To, Objects, Params))
		{
			return;
		}
		ACharacter* Victim = Cast<ACharacter>(Hit.GetActor());
		if (Victim && Hit.GetComponent() == Victim->GetCapsuleComponent())
		{
			// The capsule is generous: confirm against the body, and fall back to the capsule when the mesh has no query collision.
			USkeletalMeshComponent* Body = Victim->GetMesh();
			FHitResult BodyHit;
			if (Body && Body->LineTraceComponent(BodyHit, Hit.ImpactPoint - Dir * 5.f, Hit.ImpactPoint + Dir * 120.f, FCollisionQueryParams(SCENE_QUERY_STAT(BRShotBody), true)))
			{
				OutHit = BodyHit;
				OutEnd = BodyHit.ImpactPoint;
				return;
			}
			const UCapsuleComponent* Capsule = Victim->GetCapsuleComponent();
			const float Top = static_cast<float>(Capsule->GetComponentLocation().Z) + Capsule->GetScaledCapsuleHalfHeight();
			OutHit = Hit;
			if (Hit.ImpactPoint.Z > Top - 26.f)
			{
				OutHit.BoneName = TEXT("head");
			}
			OutEnd = Hit.ImpactPoint;
			return;
		}
		OutHit = Hit;
		OutEnd = Hit.ImpactPoint;
		return;
	}
}

FVector UBR_ArsenalComponent::GetMuzzleLocation() const
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	if (Spec && WeaponMesh && WeaponMesh->IsVisible())
	{
		return WeaponMesh->GetComponentTransform().TransformPosition(Spec->MeshRotation.Quaternion().Inverse().RotateVector(Spec->MuzzlePoint));
	}
	const APawn* Pawn = GetOwningPawn();
	return Pawn ? Pawn->GetPawnViewLocation() : FVector::ZeroVector;
}

void UBR_ArsenalComponent::TryFire()
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	UWorld* World = GetWorld();
	APawn* Pawn = GetOwningPawn();
	AController* PC = Pawn ? Pawn->GetController() : nullptr;
	if (!Spec || !World || !PC || !CanUseWeapon())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (bReloading || Now < NextFireTime || Now < EquipEndTime)
	{
		return;
	}
	if (!Spec->bAutomatic && bFiredThisPress)
	{
		return;
	}
	FBR_GunSlot& Slot = Slots[ActiveSlot];
	if (Slot.Mag <= 0)
	{
		if (!bFiredThisPress)
		{
			BRAudio::PlayAt(this, BRArsenal::Load<USoundBase>(BRArsenal::DrySound), GetMuzzleLocation(), BRAudio::ECat::Foley, 1.f, 0.02f);
			if (Slot.Reserve > 0)
			{
				RequestReload();
			}
		}
		bFiredThisPress = true;
		return;
	}
	bFiredThisPress = true;
	NextFireTime = Now + 60.0 / FMath::Max(Spec->RPM, 1.f);
	LastFireTime = Now;
	if (Spec->bBoltAction)
	{
		BoltEndTime = NextFireTime;
	}

	FVector CamLoc;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);
	const FVector Dir = CamRot.Vector();
	if (Pawn->IsLocallyControlled())
	{
		// The shot leaves along the crosshair, so the body has to be facing it before the muzzle FX spawn.
		Pawn->SetActorRotation(FRotator(0.f, PC->GetControlRotation().Yaw, 0.f));
	}
	// Start level with the character so the trace can't hit things between the camera and the player.
	const float Ahead = static_cast<float>(FVector::DotProduct(Pawn->GetActorLocation() - CamLoc, Dir));
	const FVector Start = CamLoc + Dir * FMath::Max(Ahead, 0.f);
	const int32 Seed = FMath::Rand();

	if (IsServer())
	{
		ServerFire_Implementation(Start, Dir, Seed, CurrentSpread);
	}
	else
	{
		ServerFire(Start, Dir, Seed, CurrentSpread);
		Slot.Mag = FMath::Max(0, Slot.Mag - 1);
		FRandomStream Rng(Seed);
		const FVector Muzzle = GetMuzzleLocation();
		for (int32 P = 0; P < Spec->Pellets; ++P)
		{
			const FVector ShotDir = CurrentSpread > 0.01f ? Rng.VRandCone(Dir, FMath::DegreesToRadians(CurrentSpread)) : Dir;
			FHitResult Hit;
			FVector End;
			TraceShot(Start, ShotDir, Spec->Range, Hit, End);
			PlayShotFX(Muzzle, End, Cast<APawn>(Hit.GetActor()) != nullptr, Hit.bBlockingHit ? FVector(Hit.ImpactNormal) : FVector::ZeroVector, P == 0);
		}
	}

	FRotator Control = PC->GetControlRotation();
	const float RecoilScale = AttachmentRecoilScale();
	const float Kick = Spec->RecoilPitch * (bAiming ? 0.6f : 1.f) * RecoilScale;
	Control.Pitch += Kick;
	Control.Yaw += FMath::FRandRange(-Spec->RecoilYaw, Spec->RecoilYaw) * RecoilScale;
	PC->SetControlRotation(Control);
	CurrentSpread = FMath::Min(CurrentSpread + Spec->HipSpread * 0.2f, Spec->HipSpread * 2.5f);
}

void UBR_ArsenalComponent::ServerFire_Implementation(FVector_NetQuantize Start, FVector_NetQuantizeNormal Dir, int32 Seed, float Spread)
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	UWorld* World = GetWorld();
	if (!Spec || !World || bReloading || !CanUseWeapon())
	{
		return;
	}
	FBR_GunSlot& Slot = Slots[ActiveSlot];
	if (Slot.Mag <= 0)
	{
		return;
	}
	--Slot.Mag;
	LastFireTime = World->GetTimeSeconds();

	Spread = FMath::Clamp(Spread, Spec->AdsSpread * 0.5f, Spec->HipSpread * 3.f);
	FRandomStream Rng(Seed);
	const FVector Muzzle = GetMuzzleLocation();
	const bool bLocalOwner = IsLocallyControlled();
	bool bAnyHit = false;
	bool bKill = false;
	for (int32 P = 0; P < Spec->Pellets; ++P)
	{
		const FVector ShotDir = Spread > 0.01f ? Rng.VRandCone(Dir, FMath::DegreesToRadians(Spread)) : FVector(Dir);
		FHitResult Hit;
		FVector End;
		TraceShot(Start, ShotDir, Spec->Range, Hit, End);

		bool bHitPawn = false;
		if (AActor* Target = Hit.GetActor())
		{
			if (UBR_DamageReceiverComponent* Receiver = Target->FindComponentByClass<UBR_DamageReceiverComponent>())
			{
				float Damage = Spec->Damage;
				const FString Bone = Hit.BoneName.ToString();
				const bool bHead = Bone.Contains(TEXT("head"), ESearchCase::IgnoreCase) || Bone.Contains(TEXT("neck"), ESearchCase::IgnoreCase);
				if (bHead)
				{
					Damage *= Spec->HeadshotMultiplier;
				}
				if (Spec->Class == EBR_GunClass::Shotgun || Spec->Class == EBR_GunClass::SMG)
				{
					const float Dist = static_cast<float>(FVector::Dist(Muzzle, End));
					Damage *= FMath::GetMappedRangeValueClamped(FVector2f(Spec->Range * 0.25f, Spec->Range), FVector2f(1.f, 0.35f), Dist);
				}
				if (UBR_BackpackComponent* TargetBag = Target->FindComponentByClass<UBR_BackpackComponent>())
				{
					Damage = TargetBag->AbsorbDamage(Damage, bHead);
				}
				const bool bWasAlive = Receiver->GetHealth() > 0.f;
				Receiver->NoteAttacker(GetOwningPawn());
				Receiver->ReceiveDamage(Damage, ShotDir, true);
				bKill |= bWasAlive && Receiver->GetHealth() <= 0.f;
				bAnyHit = true;
				bHitPawn = true;
			}
			else if (ABR_VehicleBase* Vehicle = Cast<ABR_VehicleBase>(Target))
			{
				Vehicle->ApplyVehicleDamage(Spec->Damage * 0.4f);
				bAnyHit = true;
			}
			else
			{
				bHitPawn = Target->IsA<APawn>();
			}
		}
		const FVector Normal = Hit.bBlockingHit ? FVector(Hit.ImpactNormal) : FVector::ZeroVector;
		if (bLocalOwner)
		{
			PlayShotFX(Muzzle, End, bHitPawn, Normal, P == 0);
		}
		MulticastShot(Muzzle, End, bHitPawn, Normal, P == 0);
	}
	if (bAnyHit)
	{
		if (bLocalOwner)
		{
			ClientHitConfirm_Implementation(bKill);
		}
		else
		{
			ClientHitConfirm(bKill);
		}
	}
}

void UBR_ArsenalComponent::MulticastShot_Implementation(FVector_NetQuantize Muzzle, FVector_NetQuantize End, bool bHitPawn, FVector_NetQuantizeNormal Normal, bool bTracer)
{
	if (IsLocallyControlled() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		LastFireTime = World->GetTimeSeconds();
	}
	PlayShotFX(Muzzle, End, bHitPawn, Normal, bTracer);
}

void UBR_ArsenalComponent::ClientHitConfirm_Implementation(bool bKill)
{
	if (UWorld* World = GetWorld())
	{
		LastHitTime = World->GetTimeSeconds();
	}
	bLastHitKill = bKill;
	BRAudio::HitConfirm(GetOwningPawn(), bKill);
}

void UBR_ArsenalComponent::PlayShotFX(const FVector& Muzzle, const FVector& End, bool bHitPawn, const FVector& Normal, bool bFirstPellet)
{
	UWorld* World = GetWorld();
	const FBR_GunSpec* Spec = GetActiveSpec();
	if (!World || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FVector Dir = (End - Muzzle).GetSafeNormal();
	if (bFirstPellet && Spec)
	{
		const ACharacter* Shooter = GetCharacter();
		if (UBR_LocomotionAnimInstance* Loco = Shooter && BRArsenal::VisualMesh(Shooter) ? Cast<UBR_LocomotionAnimInstance>(BRArsenal::VisualMesh(Shooter)->GetAnimInstance()) : nullptr)
		{
			Loco->FireKick = 1.f;
			Loco->FireKickDegrees = Spec->IsPistol() ? 6.f : (Spec->Class == EBR_GunClass::Sniper ? 8.f : (Spec->Class == EBR_GunClass::Shotgun ? 9.f : 3.5f));
		}
	}
	if (bFirstPellet)
	{
		const FBR_ItemSpec* MuzzleAttachment = BRItems::Get(GetFittedAttachment(EBR_AttachSlot::Muzzle));
		const bool bSuppressed = MuzzleAttachment && MuzzleAttachment->bSuppressor;
		UParticleSystem* Flash = bSuppressed ? nullptr : BRArsenal::Load<UParticleSystem>(BRArsenal::MuzzleFlash);
		if (Flash)
		{
			UGameplayStatics::SpawnEmitterAtLocation(World, Flash, FTransform(Dir.Rotation(), Muzzle, FVector(0.5f)), true);
		}
		if (Spec)
		{
			USoundBase* Shot = nullptr;
			if (bSuppressed)
			{
				const bool bLong = Spec->Class == EBR_GunClass::Sniper || Spec->Class == EBR_GunClass::DMR;
				Shot = BRArsenal::Load<USoundBase>(bLong ? BRArsenal::SuppressedSniper : (Spec->Ammo == TEXT("Ammo762") ? BRArsenal::SuppressedHeavy : BRArsenal::SuppressedRifle));
			}
			BRAudio::PlayAt(this, Shot ? Shot : BRArsenal::Load<USoundBase>(Spec->FireSound), Muzzle, BRAudio::ECat::Gun, bSuppressed ? 0.45f : 1.f, 0.025f);
		}
		PlayUpperBody(TEXT("MM_Rifle_Fire"), TEXT("MM_Pistol_Fire"), 0.f);
	}
	BRAudio::BulletPass(GetOwner(), Muzzle, End);
	if (FVector::DistSquared(Muzzle, End) > FMath::Square(250.f))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ABR_Tracer* Tracer = World->SpawnActor<ABR_Tracer>(ABR_Tracer::StaticClass(), FTransform(Muzzle), Params))
		{
			Tracer->Init(Muzzle, End);
		}
	}
	if (!Normal.IsNearlyZero())
	{
		const FRotator FacingOut = Normal.Rotation();
		if (UNiagaraSystem* Impact = BRArsenal::Load<UNiagaraSystem>(bHitPawn ? BRArsenal::ImpactBlood : BRArsenal::ImpactRock))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Impact, End, FacingOut, FVector(bHitPawn ? 1.f : 0.6f));
		}
		if (!bHitPawn)
		{
			if (UMaterialInterface* Decal = BRArsenal::Load<UMaterialInterface>(BRArsenal::BulletDecal))
			{
				UGameplayStatics::SpawnDecalAtLocation(World, Decal, FVector(4.f, 7.f, 7.f), End, (-Normal).Rotation(), 25.f);
			}
			if (bFirstPellet)
			{
				BRAudio::PlayAt(this, BRArsenal::Load<USoundBase>(BRArsenal::ImpactSound), End, BRAudio::ECat::Impact, 0.6f, 0.08f);
			}
		}
	}
}

void UBR_ArsenalComponent::PlayUpperBody(const TCHAR* RifleAnim, const TCHAR* PistolAnim, float Duration)
{
	PlayUpperBodyFor(GetActiveSpec(), RifleAnim, PistolAnim, Duration, false);
}

void UBR_ArsenalComponent::PlayUpperBodyFor(const FBR_GunSpec* Spec, const TCHAR* RifleAnim, const TCHAR* PistolAnim, float Duration, bool bReverse)
{
	const ACharacter* C = GetCharacter();
	UBR_LocomotionAnimInstance* Anim = C && BRArsenal::VisualMesh(const_cast<ACharacter*>(C)) ? Cast<UBR_LocomotionAnimInstance>(BRArsenal::VisualMesh(const_cast<ACharacter*>(C))->GetAnimInstance()) : nullptr;
	if (!Spec || !Anim)
	{
		return;
	}
	const TCHAR* Name = Spec->IsPistol() ? PistolAnim : RifleAnim;
	const FString Path = FString::Printf(TEXT("/Game/BR_Anims/%s/%s_UEFN.%s_UEFN"), Spec->IsPistol() ? TEXT("Pistol") : TEXT("Rifle"), Name, Name);
	UAnimSequenceBase* Seq = BRArsenal::Load<UAnimSequenceBase>(*Path);
	if (!Seq)
	{
		// Retargeted third-person weapon actions are the primary source now.
		// These assets were generated under Content/Retarget for the Manny
		// target skeleton; the old BR_Anims/Female clips remain fallbacks.
		const FString Requested(Name);
		FString RetargetName;
		if (Requested.Contains(TEXT("Fire")))
		{
			RetargetName = Spec->IsPistol() ? TEXT("AM_UE5_X18_Fire") : TEXT("AM_UE5_L96X_Fire");
		}
		else if (Requested.Contains(TEXT("Reload")))
		{
			RetargetName = Spec->IsPistol() ? TEXT("AM_UE5_X18_Reload_Tac") : TEXT("AM_UE5_MGX5_Reload_Tac");
		}
		else if (Requested.Contains(TEXT("Equip")) && !Requested.Contains(TEXT("UnEquip")))
		{
			RetargetName = Spec->IsPistol() ? TEXT("UE5_A_FP_Pistol_Equip") : TEXT("UE5_A_FP_Rifle_Equip");
		}
		else if (Requested.Contains(TEXT("UnEquip")))
		{
			RetargetName = Spec->IsPistol() ? TEXT("UE5_A_FP_Pistol_Unequip") : TEXT("UE5_A_FP_Rifle_Unequip");
		}
		if (!RetargetName.IsEmpty())
		{
			const FString RetargetPath = FString::Printf(TEXT("/Game/Retarget/RE_Anims/%s.%s"), *RetargetName, *RetargetName);
			Seq = BRArsenal::Load<UAnimSequenceBase>(*RetargetPath);
			if (Seq)
			{
				UE_LOG(LogTemp, Log, TEXT("BR Arsenal: using retargeted third-person action %s"), *RetargetPath);
			}
		}
	}
	if (!Seq)
	{
		// Third-person fallback clips shipped with the restored project.  This
		// keeps weapon actions visible even when the original BR_Anims package
		// is not present.
		FString FallbackName = TEXT("AS_Stand_Equip");
		const FString Requested(Name);
		if (Requested.Contains(TEXT("Fire")))
		{
			FallbackName = TEXT("AS_Rifle_Stand_Fire");
		}
		else if (Requested.Contains(TEXT("Reload")))
		{
			FallbackName = TEXT("AS_Rifle_Stand_Reload");
		}
		else if (Requested.Contains(TEXT("UnEquip")))
		{
			FallbackName = TEXT("AS_Stand_UnEquip");
		}
		const FString FallbackPath = FString::Printf(TEXT("/Game/Assets/Animations/Humans/Female/%s/%s.%s"),
			(Requested.Contains(TEXT("Fire")) || Requested.Contains(TEXT("Reload"))) ? TEXT("Rifle") : TEXT("Special"), *FallbackName, *FallbackName);
		Seq = BRArsenal::Load<UAnimSequenceBase>(*FallbackPath);
		if (Seq)
		{
			UE_LOG(LogTemp, Log, TEXT("BR Arsenal: using third-person fallback %s for %s"), *FallbackPath, *Path);
		}
	}
	if (!Seq)
	{
		return;
	}
	const float Rate = Duration > 0.f ? Seq->GetPlayLength() / Duration : 1.f;
	if (!bReverse)
	{
		Anim->PlaySlotAnimationAsDynamicMontage(Seq, Anim->UpperBodySlotName, 0.08f, 0.2f, Rate, 1);
		return;
	}
	// Auto blend-out would fire instantly when starting at the end, so the reversed clip holds its first frame until stopped.
	if (UAnimMontage* Montage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(Seq, Anim->UpperBodySlotName, 0.08f, 0.15f, 1.f, 1))
	{
		Montage->bEnableAutoBlendOut = false;
		Anim->Montage_Play(Montage, -Rate, EMontagePlayReturnType::MontageLength, Montage->GetPlayLength() - 0.01f);
		HolsterMontage = Montage;
	}
}

void UBR_ArsenalComponent::UpdateFocus()
{
	FocusedPickup = nullptr;
	const APawn* Pawn = GetOwningPawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		return;
	}
	float Best = ABR_WeaponPickup::PickupRange;
	for (TActorIterator<ABR_WeaponPickup> It(World); It; ++It)
	{
		const float D = static_cast<float>(FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation() - FVector(0.f, 0.f, 60.f)));
		if (D < Best)
		{
			Best = D;
			FocusedPickup = *It;
		}
	}
}

void UBR_ArsenalComponent::UpdateMovementAndAnim(float DeltaTime)
{
	ACharacter* C = GetCharacter();
	UWorld* World = GetWorld();
	const FBR_GunSpec* Spec = GetActiveSpec();
	const bool bUse = CanUseWeapon();
	const ABR_Character* BRChar = Cast<ABR_Character>(C);
	const bool bRecentFire = World && World->GetTimeSeconds() - LastFireTime < 1.5;
	const bool bSprinting = BRChar && BRChar->IsSprinting();
	const bool bStrafe = bUse && World && (bAiming || bRecentFire || !bSprinting);
	UCharacterMovementComponent* Move = C->GetCharacterMovement();

	bool bBack = false;
	bool bSide = false;
	if (Move && Move->IsMovingOnGround())
	{
		if (C->IsLocallyControlled() || C->HasAuthority())
		{
			const FVector Accel = Move->GetCurrentAcceleration().GetSafeNormal2D();
			const FVector Fwd = FRotator(0.f, C->GetControlRotation().Yaw, 0.f).Vector();
			const float Dot = Accel.IsNearlyZero() ? 1.f : static_cast<float>(FVector::DotProduct(Accel, Fwd));
			bBack = Dot < (bBackpedal ? -0.15f : -0.4f);
			bSide = !bBack && (bStrafe || bForceFaceCamera) && Dot < (bStrafeSide ? 0.6f : 0.45f);
		}
		else
		{
			const FVector Vel = Move->Velocity.GetSafeNormal2D();
			bBack = Move->Velocity.Size2D() > 40.f && FVector::DotProduct(Vel, C->GetActorForwardVector()) < -0.35f;
		}
	}
	bBackpedal = bBack;
	bStrafeSide = bSide;
	if (ABR_Character* BRC = Cast<ABR_Character>(C))
	{
		BRC->SetBackpedal(bBack);
		BRC->SetStrafeSide(bSide);
	}

	if (UBR_LocomotionAnimInstance* Anim = BRArsenal::VisualMesh(C) ? Cast<UBR_LocomotionAnimInstance>(BRArsenal::VisualMesh(C)->GetAnimInstance()) : nullptr)
	{
		const FBR_GunSpec* OutSpec = HolsterOutGun != INDEX_NONE ? BRGuns::Get(HolsterOutGun) : nullptr;
		Anim->ArmedType = OutSpec ? OutSpec->ArmedAnimType() : (bUse && Spec ? Spec->ArmedAnimType() : 0);
		Anim->bWantsStrafe = bStrafe;
		Anim->bBackpedal = bBack;
	}
	const bool bFaceCamera = bStrafe || bBack || bForceFaceCamera;
	if (Move && (bFaceCamera != bStrafeApplied || (bFaceCamera && Move->bOrientRotationToMovement)))
	{
		Move->bUseControllerDesiredRotation = bFaceCamera;
		Move->bOrientRotationToMovement = !bFaceCamera;
		Move->RotationRate.Yaw = bFaceCamera ? 900.f : 500.f;
		bStrafeApplied = bFaceCamera;
	}
}

void UBR_ArsenalComponent::RefreshWeaponMesh()
{
	ACharacter* C = GetCharacter();
	const FBR_GunSpec* Spec = GetActiveSpec();
	MeshGun = Spec ? Slots[ActiveSlot].Gun : INDEX_NONE;
	bGripRelativeValid = false;
	if (!Spec || !C || !BRArsenal::VisualMesh(C))
	{
		if (WeaponMesh)
		{
			WeaponMesh->SetVisibility(false);
		}
		return;
	}
	if (!WeaponMesh)
	{
		WeaponMesh = NewObject<USkeletalMeshComponent>(C, TEXT("HeldWeapon"));
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WeaponMesh->SetGenerateOverlapEvents(false);
		WeaponMesh->bNoSkeletonUpdate = true;
		WeaponMesh->RegisterComponent();
		WeaponMesh->AttachToComponent(BRArsenal::VisualMesh(C), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	}
	WeaponMesh->SetSkeletalMesh(BRArsenal::Load<USkeletalMesh>(Spec->Mesh));
	WeaponMesh->SetVisibility(true);

	if (UWorld* World = GetWorld())
	{
		EquipEndTime = World->GetTimeSeconds() + 0.45;
		RevealTime = World->GetTimeSeconds() + 0.12;
	}
	PlayUpperBody(TEXT("MM_Rifle_Equip"), TEXT("MM_Pistol_Equip"), 0.6f);
	BRFx::OwnerSound(this, BRArsenal::Load<USoundBase>(BRArsenal::EquipSound), 0.7f);
}

static TAutoConsoleVariable<int32> CVarBRHandIK(TEXT("BR.HandIK"), 1, TEXT("Left hand IK onto the weapon foregrip"));
static TAutoConsoleVariable<int32> CVarBRDebugGrip(TEXT("BR.DebugGrip"), 0, TEXT("Draw the foregrip target (yellow) and left palm (cyan)"));

void UBR_ArsenalComponent::UpdateWeaponMesh(float DeltaTime)
{
	ACharacter* C = GetCharacter();
	const FBR_GunSpec* ActiveSpec = GetActiveSpec();
	const int32 WantGun = ActiveSpec ? Slots[ActiveSlot].Gun : INDEX_NONE;
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (WantGun != MeshGun)
	{
		if (HolsterOutGun == INDEX_NONE && MeshGun != INDEX_NONE && WeaponMesh && WeaponMesh->IsVisible())
		{
			// Put the old gun away first (equip clip played backwards), then draw the new one.
			HolsterOutGun = MeshGun;
			HolsterOutEnd = Now + 0.3;
			PlayUpperBodyFor(BRGuns::Get(MeshGun), TEXT("MM_Rifle_Equip"), TEXT("MM_Pistol_Equip"), 0.35f, true);
		}
		if (HolsterOutGun == INDEX_NONE || Now >= HolsterOutEnd)
		{
			if (HolsterMontage)
			{
				if (UAnimInstance* HolsterAnim = C && BRArsenal::VisualMesh(C) ? BRArsenal::VisualMesh(C)->GetAnimInstance() : nullptr)
				{
					HolsterAnim->Montage_Stop(0.15f, HolsterMontage);
				}
				HolsterMontage = nullptr;
			}
			HolsterOutGun = INDEX_NONE;
			RefreshWeaponMesh();
		}
	}
	const FBR_GunSpec* Spec = HolsterOutGun != INDEX_NONE ? BRGuns::Get(HolsterOutGun) : ActiveSpec;
	UBR_LocomotionAnimInstance* Loco = C && BRArsenal::VisualMesh(C) ? Cast<UBR_LocomotionAnimInstance>(BRArsenal::VisualMesh(C)->GetAnimInstance()) : nullptr;
	if (Loco)
	{
		Loco->HandIKAlpha = FMath::FInterpConstantTo(Loco->HandIKAlpha, 0.f, DeltaTime, 6.f);
		Loco->FireKick = FMath::FInterpTo(Loco->FireKick, 0.f, DeltaTime, 12.f);
	}
	if (!WeaponMesh || !C || !BRArsenal::VisualMesh(C))
	{
		return;
	}
	const bool bShow = Spec && (HolsterOutGun != INDEX_NONE || CanUseWeapon()) && Now >= RevealTime;
	if (WeaponMesh->IsVisible() != bShow)
	{
		WeaponMesh->SetVisibility(bShow);
	}
	if (!bShow)
	{
		if (Loco)
		{
			Loco->HandIKAlpha = 0.f;
		}
		return;
	}

	USkeletalMeshComponent* Body = BRArsenal::VisualMesh(C);
	const bool bBusy = bReloading || Now < EquipEndTime || HolsterOutGun != INDEX_NONE;
	if (!bBusy || !bGripRelativeValid)
	{
		const FTransform HandR = Body->GetSocketTransform(TEXT("hand_r"));
		const FVector PalmR = Body->GetSocketLocation(TEXT("palm_r_Socket"));
		FVector PalmL = Body->GetSocketLocation(TEXT("palm_l_Socket"));
		if (Loco && Loco->HandIKOut.IsValid() && Loco->HandIKOut->bValid)
		{
			const FTransform SocketRel = Body->GetSocketTransform(TEXT("palm_l_Socket"), RTS_ParentBoneSpace);
			PalmL = Body->GetComponentTransform().TransformPosition(Loco->HandIKOut->PreHandL.TransformPosition(SocketRel.GetLocation()));
		}
		FVector Fwd = Spec->IsPistol() ? C->GetBaseAimRotation().Vector() : PalmL - PalmR;
		if (Fwd.SizeSquared() < 100.f)
		{
			Fwd = C->GetBaseAimRotation().Vector();
		}
		Fwd.Normalize();
		if (IronAlpha > 0.01f)
		{
			Fwd = FMath::Lerp(Fwd, C->GetBaseAimRotation().Vector(), IronAlpha).GetSafeNormal();
		}
		const FVector Up = FMath::Abs(Fwd.Z) > 0.95f ? C->GetActorForwardVector() : FVector::UpVector;
		const FQuat Frame = FRotationMatrix::MakeFromXZ(Fwd, Up).ToQuat();
		const FTransform Canonical(Frame, PalmR - Frame.RotateVector(Spec->GripPoint));
		const FTransform Target = FTransform(Spec->MeshRotation) * UBR_ItemTransforms::GunInHandFor(Spec->Id) * Canonical;
		const FTransform NewRelative = Target.GetRelativeTransform(HandR);
		if (!bGripRelativeValid)
		{
			GripRelative = NewRelative;
			bGripRelativeValid = true;
		}
		else
		{
			GripRelative.BlendWith(NewRelative, IronAlpha > 0.01f ? 1.f : FMath::Clamp(DeltaTime * 18.f, 0.f, 1.f));
		}
	}
	WeaponMesh->SetRelativeTransform(GripRelative);
	if (Loco && bGripRelativeValid)
	{
		const FVector PalmOffset = Body->GetSocketTransform(TEXT("palm_l_Socket"), RTS_ParentBoneSpace).GetLocation();
		Loco->HandIKTarget = GripRelative.TransformPosition(Spec->MeshRotation.UnrotateVector(Spec->SupportPoint));
		Loco->HandIKOffset = PalmOffset;
		const float Want = (bBusy || CVarBRHandIK.GetValueOnGameThread() == 0) ? 0.f : 1.f;
		if (CVarBRDebugGrip.GetValueOnGameThread() != 0)
		{
			const FTransform HandRW = Body->GetSocketTransform(TEXT("hand_r"));
			DrawDebugSphere(GetWorld(), HandRW.TransformPosition(Loco->HandIKTarget), 1.5f, 8, FColor::Yellow, false, -1.f, SDPG_Foreground);
			DrawDebugSphere(GetWorld(), Body->GetSocketLocation(TEXT("palm_l_Socket")), 1.2f, 8, FColor::Cyan, false, -1.f, SDPG_Foreground);
		}
		Loco->HandIKAlpha = FMath::FInterpTo(Loco->HandIKAlpha, Want, DeltaTime, 12.f);
	}
}

void UBR_ArsenalComponent::UpdateCamera(float DeltaTime)
{
	ABR_Character* C = Cast<ABR_Character>(GetOwner());
	if (!C || !C->FollowCamera || !C->CameraBoom)
	{
		return;
	}
	if (!bCameraCached)
	{
		DefaultFov = C->FollowCamera->FieldOfView;
		DefaultSocketOffset = C->CameraBoom->SocketOffset;
		bCameraCached = true;
	}
	const bool bUse = CanUseWeapon();
	AdsAlpha = FMath::FInterpTo(AdsAlpha, IsAiming() ? 1.f : 0.f, DeltaTime, 12.f);
	ArmedCameraAlpha = FMath::FInterpTo(ArmedCameraAlpha, bUse ? 1.f : 0.f, DeltaTime, 6.f);
	const FBR_GunSpec* Spec = GetActiveSpec();
	IronAlpha = FMath::FInterpTo(IronAlpha, (bIronSightMode && IsAiming() && Spec) ? 1.f : 0.f, DeltaTime, 14.f);
	float AdsFov = Spec ? Spec->AdsFov : DefaultFov;
	const FBR_ItemSpec* Optic = bIronSightMode ? BRItems::Get(GetFittedAttachment(EBR_AttachSlot::Sight)) : nullptr;
	if (Optic && Optic->ScopeFov > 0.f)
	{
		AdsFov = Optic->ScopeFov;
	}
	C->FollowCamera->SetFieldOfView(FMath::Lerp(DefaultFov, AdsFov, AdsAlpha));
	const FVector Shoulder(0.f, 55.f, 50.f);
	const FVector Ads(140.f, 80.f, 62.f);
	C->CameraBoom->SocketOffset = DefaultSocketOffset + FMath::Lerp(FVector::ZeroVector, FMath::Lerp(Shoulder, Ads, AdsAlpha * (1.f - IronAlpha)), ArmedCameraAlpha);

	// Looking down the sights, the owner's own arms, head and gear sit between the eye and the sight.
	const bool bHideBody = IronAlpha > 0.4f;
	if (bHideBody != bHeadHidden && BRArsenal::VisualMesh(C))
	{
		TInlineComponentArray<UMeshComponent*> Meshes(C);
		for (UMeshComponent* M : Meshes)
		{
			if (M != WeaponMesh && !AttachMeshes.Contains(M))
			{
				M->SetOwnerNoSee(bHideBody);
			}
		}
		bHeadHidden = bHideBody;
	}

	// A magnified scope is drawn as a HUD overlay; the gun would only block it.
	const bool bHideGun = IronAlpha > 0.85f && Optic && Optic->ScopeFov > 0.f;
	if (bHideGun != bScopeHidden && WeaponMesh)
	{
		WeaponMesh->SetOwnerNoSee(bHideGun);
		for (UStaticMeshComponent* M : AttachMeshes)
		{
			if (M)
			{
				M->SetOwnerNoSee(bHideGun);
			}
		}
		bScopeHidden = bHideGun;
	}
}

int32 UBR_ArsenalComponent::GetFittedAttachment(EBR_AttachSlot Slot) const
{
	return GetFittedAttachmentForSlot(ActiveSlot, Slot);
}

int32 UBR_ArsenalComponent::GetFittedAttachmentForSlot(int32 GunSlot, EBR_AttachSlot Slot) const
{
	if (!Slots.IsValidIndex(GunSlot))
	{
		return INDEX_NONE;
	}
	const FBR_GunSpec* Spec = BRGuns::Get(Slots[GunSlot].Gun);
	if (!Spec)
	{
		return INDEX_NONE;
	}
	const FBR_GunSlot& Loadout = Slots[GunSlot];
	switch (Slot)
	{
	case EBR_AttachSlot::Sight: return Loadout.SightAttachment;
	case EBR_AttachSlot::Muzzle: return Loadout.MuzzleAttachment;
	case EBR_AttachSlot::Grip: return Loadout.GripAttachment;
	default: return INDEX_NONE;
	}
}

void UBR_ArsenalComponent::RequestAttachFromInventory(int32 GunSlot, int32 Item, EBR_AttachSlot Slot)
{
	if (IsServer())
	{
		ServerAttachFromInventory_Implementation(GunSlot, Item, static_cast<uint8>(Slot));
	}
	else
	{
		ServerAttachFromInventory(GunSlot, Item, static_cast<uint8>(Slot));
	}
}

void UBR_ArsenalComponent::RequestDetachAttachment(int32 GunSlot, EBR_AttachSlot Slot)
{
	if (IsServer())
	{
		ServerDetachAttachment_Implementation(GunSlot, static_cast<uint8>(Slot));
	}
	else
	{
		ServerDetachAttachment(GunSlot, static_cast<uint8>(Slot));
	}
}

void UBR_ArsenalComponent::ServerAttachFromInventory_Implementation(int32 GunSlot, int32 Item, uint8 AttachSlot)
{
	if (!Slots.IsValidIndex(GunSlot) || AttachSlot >= static_cast<uint8>(EBR_AttachSlot::Num))
	{
		return;
	}
	UBR_BackpackComponent* Bag = GetOwner() ? GetOwner()->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
	const FBR_ItemSpec* ItemSpec = BRItems::Get(Item);
	const FBR_GunSpec* GunSpec = BRGuns::Get(Slots[GunSlot].Gun);
	const EBR_AttachSlot Slot = static_cast<EBR_AttachSlot>(AttachSlot);
	if (!Bag || !ItemSpec || !GunSpec || !ItemSpec->IsAttachment() || ItemSpec->AttachSlot != Slot || Bag->CountItem(Item) <= 0)
	{
		return;
	}
	if ((Slot == EBR_AttachSlot::Sight && !GunSpec->TakesSight()) || (Slot == EBR_AttachSlot::Muzzle && !GunSpec->TakesMuzzle()) || (Slot == EBR_AttachSlot::Grip && !GunSpec->TakesGrip()))
	{
		return;
	}
	FBR_GunSlot& Loadout = Slots[GunSlot];
	int32* Existing = Slot == EBR_AttachSlot::Sight ? &Loadout.SightAttachment : (Slot == EBR_AttachSlot::Muzzle ? &Loadout.MuzzleAttachment : &Loadout.GripAttachment);
	if (*Existing != INDEX_NONE)
	{
		Bag->AddItem(*Existing, 1);
	}
	Bag->RemoveItem(Item, 1);
	*Existing = Item;
	OnRep_Loadout();
}

void UBR_ArsenalComponent::ServerDetachAttachment_Implementation(int32 GunSlot, uint8 AttachSlot)
{
	if (!Slots.IsValidIndex(GunSlot) || AttachSlot >= static_cast<uint8>(EBR_AttachSlot::Num))
	{
		return;
	}
	UBR_BackpackComponent* Bag = GetOwner() ? GetOwner()->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
	FBR_GunSlot& Loadout = Slots[GunSlot];
	int32* Existing = AttachSlot == static_cast<uint8>(EBR_AttachSlot::Sight) ? &Loadout.SightAttachment : (AttachSlot == static_cast<uint8>(EBR_AttachSlot::Muzzle) ? &Loadout.MuzzleAttachment : &Loadout.GripAttachment);
	if (Bag && *Existing != INDEX_NONE && Bag->RoomFor(*Existing) > 0)
	{
		Bag->AddItem(*Existing, 1);
		*Existing = INDEX_NONE;
		OnRep_Loadout();
	}
}

int32 UBR_ArsenalComponent::GetOpticReticle() const
{
	const FBR_ItemSpec* Optic = BRItems::Get(GetFittedAttachment(EBR_AttachSlot::Sight));
	return Optic ? (Optic->ScopeFov > 0.f ? 2 : 1) : 0;
}

float UBR_ArsenalComponent::AttachmentRecoilScale() const
{
	float Scale = 1.f;
	for (const EBR_AttachSlot Slot : { EBR_AttachSlot::Muzzle, EBR_AttachSlot::Grip })
	{
		if (const FBR_ItemSpec* Attachment = BRItems::Get(GetFittedAttachment(Slot)))
		{
			Scale *= Attachment->RecoilScale;
		}
	}
	return Scale;
}

void UBR_ArsenalComponent::UpdateAttachments()
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	const bool bShow = Spec && WeaponMesh && WeaponMesh->IsVisible() && HolsterOutGun == INDEX_NONE;
	const int32 NumAttach = static_cast<int32>(EBR_AttachSlot::Num);
	if (AttachMeshes.Num() != NumAttach)
	{
		AttachMeshes.SetNum(NumAttach);
	}
	for (int32 i = 0; i < NumAttach; ++i)
	{
		const EBR_AttachSlot Slot = static_cast<EBR_AttachSlot>(i);
		const int32 Item = bShow ? GetFittedAttachment(Slot) : INDEX_NONE;
		const FBR_ItemSpec* Attachment = BRItems::Get(Item);
		UStaticMeshComponent* Mesh = AttachMeshes[i];
		if (!Attachment)
		{
			if (Mesh && Mesh->IsVisible())
			{
				Mesh->SetVisibility(false);
			}
			AttachShown[i] = INDEX_NONE;
			continue;
		}
		if (!Mesh)
		{
			Mesh = NewObject<UStaticMeshComponent>(GetOwner(), *FString::Printf(TEXT("GunAttachment%d"), i));
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->RegisterComponent();
			Mesh->AttachToComponent(WeaponMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			Mesh->SetOwnerNoSee(bScopeHidden);
			AttachMeshes[i] = Mesh;
		}
		if (AttachShown[i] != Item || AttachShownGun != MeshGun)
		{
			Mesh->SetStaticMesh(BRArsenal::Load<UStaticMesh>(Attachment->Mesh));
			const FVector Point = Slot == EBR_AttachSlot::Sight ? Spec->OpticPoint
				: (Slot == EBR_AttachSlot::Muzzle ? Spec->MuzzlePoint : Spec->SupportPoint + FVector(0.f, 0.f, -1.5f));
			const FQuat ToMesh = Spec->MeshRotation.Quaternion().Inverse();
			Mesh->SetRelativeTransform(UBR_ItemTransforms::AttachmentFor(Attachment->Id) * FTransform(FQuat::Identity, Point) * FTransform(ToMesh));
			AttachShown[i] = Item;
		}
		if (!Mesh->IsVisible())
		{
			Mesh->SetVisibility(true);
		}
	}
	AttachShownGun = MeshGun;
}

bool UBR_ArsenalComponent::ComputeSightView(FVector& OutLocation) const
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	if (!Spec || !WeaponMesh || !WeaponMesh->IsVisible())
	{
		return false;
	}
	const FTransform& T = WeaponMesh->GetComponentTransform();
	const FQuat Frame = T.GetRotation() * Spec->MeshRotation.Quaternion().Inverse();
	FVector SightPoint = Spec->SightPoint;
	if (const FBR_ItemSpec* Optic = BRItems::Get(GetFittedAttachment(EBR_AttachSlot::Sight)))
	{
		SightPoint = Spec->OpticPoint + FVector(0.f, 0.f, Optic->LensHeight);
	}
	OutLocation = T.GetLocation() + Frame.RotateVector(SightPoint);
	return true;
}

void UBR_ArsenalComponent::ModifyView(FMinimalViewInfo& View) const
{
	FVector Sight;
	if (IronAlpha <= 0.001f || !ComputeSightView(Sight))
	{
		return;
	}
	const FBR_GunSpec* Spec = GetActiveSpec();
	const FBR_ItemSpec* Optic = BRItems::Get(GetFittedAttachment(EBR_AttachSlot::Sight));
	const FVector Eye = Sight - View.Rotation.Vector() * (Optic ? Optic->EyeRelief : Spec->EyeRelief);
	View.Location = FMath::Lerp(View.Location, Eye, IronAlpha);
	View.PerspectiveNearClipPlane = 3.f;
}

namespace BRArsenal
{
	/** Where a stowed gun sits: rifles slung across the back from spine_03, the pistol on the right thigh. */
	static bool HolsterTransform(const USkeletalMeshComponent* Body, int32 Slot, const FBR_GunSpec& Spec, float BackOffset, FName& OutBone, FTransform& OutRelative)
	{
		const USkeletalMesh* Asset = Body->GetSkeletalMeshAsset();
		if (!Asset)
		{
			return false;
		}
		const bool bPistol = Spec.IsPistol();
		OutBone = bPistol ? FName(TEXT("thigh_r")) : FName(TEXT("spine_03"));
		const int32 BoneIndex = Body->GetBoneIndex(OutBone);
		if (BoneIndex == INDEX_NONE)
		{
			return false;
		}
		// Reference pose, not the live one: the offset is baked once, and a skydive or aim pose at that moment would skew it.
		const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
		FTransform BoneCS = FTransform::Identity;
		for (int32 B = BoneIndex; B != INDEX_NONE; B = Ref.GetParentIndex(B))
		{
			BoneCS = BoneCS * Ref.GetRefBonePose()[B];
		}
		// Actor space: X forward, Y right, Z up.
		const FTransform BodyToActor(FRotator(0.f, -90.f, 0.f), Body->GetRelativeLocation());
		const FTransform BoneActor = BoneCS * BodyToActor;
		FVector Barrel;
		FVector Top;
		FVector Centre;
		FVector CentreCanonical;
		if (bPistol)
		{
			Barrel = FVector(0.15f, 0.f, -1.f);
			Top = FVector(1.f, 0.f, 0.f);
			Centre = BoneActor.GetLocation() + FVector(0.f, 14.f, -16.f);
			CentreCanonical = FVector(Spec.MuzzlePoint.X * 0.4f, 0.f, -3.f);
		}
		else
		{
			const float Side = Slot == 0 ? 1.f : -1.f;
			Barrel = FVector(-0.12f, 0.55f * Side, 0.85f);
			Top = FVector(0.f, -0.85f * Side, 0.55f);
			Centre = BoneActor.GetLocation() + FVector((Slot == 0 ? -17.f : -21.f) - BackOffset, 0.f, 6.f);
			CentreCanonical = FVector(Spec.MuzzlePoint.X * 0.3f, 0.f, 0.f);
		}
		const FQuat Frame = FRotationMatrix::MakeFromXZ(Barrel.GetSafeNormal(), Top).ToQuat();
		const FTransform Canonical(Frame, Centre - Frame.RotateVector(CentreCanonical));
		const FTransform Target = FTransform(Spec.MeshRotation) * UBR_ItemTransforms::GunHolsteredFor(Spec.Id) * Canonical;
		OutRelative = Target.GetRelativeTransform(BoneActor);
		return true;
	}
}

void UBR_ArsenalComponent::UpdateHolsters()
{
	ACharacter* C = GetCharacter();
	USkeletalMeshComponent* Body = C ? BRArsenal::VisualMesh(C) : nullptr;
	if (!Body || !Body->GetSkeletalMeshAsset())
	{
		return;
	}
	if (HolsterMeshes.Num() != NumSlots)
	{
		HolsterMeshes.SetNum(NumSlots);
	}
	const bool bHeld = WeaponMesh && WeaponMesh->IsVisible();
	const UBR_BackpackComponent* Bag = GetOwner()->FindComponentByClass<UBR_BackpackComponent>();
	const int32 BagLevel = Bag ? Bag->BackpackLevel : 0;
	if (BagLevel != HolsterBagLevel || ItemTuneVersion != UBR_ItemTransforms::GetVersion())
	{
		HolsterBagLevel = BagLevel;
		if (ItemTuneVersion != UBR_ItemTransforms::GetVersion())
		{
			ItemTuneVersion = UBR_ItemTransforms::GetVersion();
			AttachShownGun = INDEX_NONE;
		}
		for (int32& G : HolsterGun)
		{
			G = INDEX_NONE;
		}
	}
	for (int32 S = 0; S < NumSlots; ++S)
	{
		const int32 Gun = Slots.IsValidIndex(S) ? Slots[S].Gun : INDEX_NONE;
		const FBR_GunSpec* Spec = BRGuns::Get(Gun);
		TObjectPtr<USkeletalMeshComponent>& Mesh = HolsterMeshes[S];
		if (!Spec || (S == ActiveSlot && bHeld) || (bHeld && HolsterOutGun != INDEX_NONE && Gun == HolsterOutGun))
		{
			if (Mesh && Mesh->IsVisible())
			{
				Mesh->SetVisibility(false);
			}
			continue;
		}
		if (!Mesh)
		{
			Mesh = NewObject<USkeletalMeshComponent>(C);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->bNoSkeletonUpdate = true;
			Mesh->RegisterComponent();
			HolsterGun[S] = INDEX_NONE;
		}
		if (HolsterGun[S] != Gun)
		{
			FName Bone;
			FTransform Relative;
			if (!BRArsenal::HolsterTransform(Body, S, *Spec, BagLevel > 0 ? 13.f : 0.f, Bone, Relative))
			{
				continue;
			}
			Mesh->SetSkeletalMesh(BRArsenal::Load<USkeletalMesh>(Spec->Mesh));
			Mesh->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bone);
			Mesh->SetRelativeTransform(Relative);
			HolsterGun[S] = Gun;
		}
		if (!Mesh->IsVisible())
		{
			Mesh->SetVisibility(true);
		}
	}
}

void UBR_ArsenalComponent::GiveGun(int32 GunIndex, int32 Mag, int32 Reserve, bool bEquip)
{
	const FBR_GunSpec* Spec = BRGuns::Get(GunIndex);
	if (!IsServer() || !Spec)
	{
		return;
	}
	Mag = Mag < 0 ? Spec->MagSize : Mag;
	Reserve = Reserve < 0 ? Spec->ReserveOnPickup() : Reserve;

	for (int32 S = 0; S < NumSlots; ++S)
	{
		if (Slots[S].Gun == GunIndex)
		{
			Slots[S].Reserve = StashAmmo(*Spec, Mag + Reserve, Slots[S].Reserve);
			if (bEquip)
			{
				ActiveSlot = S;
			}
			return;
		}
	}

	int32 Target = PistolSlot;
	if (!Spec->IsPistol())
	{
		Target = Slots[0].IsEmpty() ? 0 : (Slots[1].IsEmpty() ? 1 : (ActiveSlot == 1 ? 1 : 0));
	}
	if (!Slots[Target].IsEmpty())
	{
		const APawn* Pawn = GetOwningPawn();
		DropSlotAt(Target, Pawn ? Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 90.f : FVector::ZeroVector);
	}
	if (ActiveSlot == Target && bReloading)
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
		bReloading = false;
	}
	Slots[Target].Gun = GunIndex;
	Slots[Target].Mag = Mag;
	Slots[Target].Reserve = StashAmmo(*Spec, Reserve, 0);
	if (bEquip || ActiveSlot == INDEX_NONE)
	{
		ActiveSlot = Target;
	}
}

int32 UBR_ArsenalComponent::StashAmmo(const FBR_GunSpec& Spec, int32 Rounds, int32 LegacyReserve)
{
	UBR_BackpackComponent* Bag = GetOwner()->FindComponentByClass<UBR_BackpackComponent>();
	if (!Bag)
	{
		return LegacyReserve + Rounds;
	}
	const int32 Ammo = BRItems::IndexOf(Spec.Ammo);
	const int32 Added = Bag->AddItem(Ammo, Rounds);
	if (Rounds > Added)
	{
		if (const APawn* Pawn = GetOwningPawn())
		{
			ABR_ItemPickup::SpawnDrop(GetWorld(), Ammo, Rounds - Added, Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 70.f, GetOwner());
		}
	}
	return Bag->CountItem(Ammo);
}

void UBR_ArsenalComponent::DropSlotAt(int32 Slot, const FVector& Location)
{
	UWorld* World = GetWorld();
	if (!World || !Slots.IsValidIndex(Slot) || Slots[Slot].IsEmpty())
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Ground = BRArsenal::GroundBelow(World, Location, GetOwner());
	if (ABR_WeaponPickup* Pickup = World->SpawnActor<ABR_WeaponPickup>(ABR_WeaponPickup::StaticClass(), FTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Ground), Params))
	{
		Pickup->InitPickup(Slots[Slot].Gun, Slots[Slot].Mag, GetOwner()->FindComponentByClass<UBR_BackpackComponent>() ? 0 : Slots[Slot].Reserve);
	}
	Slots[Slot] = FBR_GunSlot();
}

void UBR_ArsenalComponent::RequestPickup(ABR_WeaponPickup* Pickup)
{
	if (!Pickup)
	{
		return;
	}
	BRFx::OwnerSound(this, BRArsenal::Load<USoundBase>(BRArsenal::PickupSound), 0.8f);
	if (IsServer())
	{
		ServerPickup_Implementation(Pickup);
	}
	else
	{
		ServerPickup(Pickup);
	}
}

void UBR_ArsenalComponent::ServerPickup_Implementation(ABR_WeaponPickup* Pickup)
{
	if (!Pickup)
	{
		return;
	}
	const int32 Gun = Pickup->GetGunIndex();
	const int32 Mag = Pickup->GetMag();
	const int32 Reserve = Pickup->GetReserve();
	if (Pickup->TryClaim(GetOwningPawn()))
	{
		GiveGun(Gun, Mag, Reserve, true);
	}
}

void UBR_ArsenalComponent::RequestEquip(int32 Slot)
{
	if (IsServer())
	{
		ServerEquip_Implementation(Slot);
	}
	else
	{
		ServerEquip(Slot);
	}
}

void UBR_ArsenalComponent::ServerEquip_Implementation(int32 Slot)
{
	if (Slot != INDEX_NONE && (!Slots.IsValidIndex(Slot) || Slots[Slot].IsEmpty()))
	{
		return;
	}
	if (bReloading)
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
		bReloading = false;
	}
	ActiveSlot = Slot;
}

void UBR_ArsenalComponent::RequestReload()
{
	if (IsServer())
	{
		ServerReload_Implementation();
	}
	else
	{
		ServerReload();
	}
}

void UBR_ArsenalComponent::ServerReload_Implementation()
{
	const FBR_GunSpec* Spec = GetActiveSpec();
	if (!Spec || bReloading || !CanUseWeapon())
	{
		return;
	}
	const FBR_GunSlot& Slot = Slots[ActiveSlot];
	if (Slot.Mag >= Spec->MagSize || Slot.Reserve <= 0)
	{
		return;
	}
	bReloading = true;
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, FTimerDelegate::CreateUObject(this, &UBR_ArsenalComponent::FinishReload), Spec->ReloadTime, false);
	MulticastReload(Spec->ReloadTime);
}

void UBR_ArsenalComponent::MulticastReload_Implementation(float Duration)
{
	if (UWorld* World = GetWorld())
	{
		ReloadEndTime = World->GetTimeSeconds() + Duration;
	}
	PlayUpperBody(TEXT("MM_Rifle_Reload"), TEXT("MM_Pistol_Reload"), Duration);
	if (const FBR_GunSpec* Spec = GetActiveSpec())
	{
		if (const APawn* Pawn = GetOwningPawn())
		{
			BRAudio::PlayAt(this, BRArsenal::Load<USoundBase>(Spec->ReloadSound), Pawn->GetActorLocation(), BRAudio::ECat::Foley, 1.f, 0.f);
		}
	}
}

void UBR_ArsenalComponent::FinishReload()
{
	if (!bReloading)
	{
		return;
	}
	bReloading = false;
	const FBR_GunSpec* Spec = GetActiveSpec();
	if (!Spec)
	{
		return;
	}
	FBR_GunSlot& Slot = Slots[ActiveSlot];
	const int32 Take = FMath::Min(Spec->MagSize - Slot.Mag, Slot.Reserve);
	Slot.Mag += Take;
	Slot.Reserve -= Take;
	if (UBR_BackpackComponent* Bag = GetOwner()->FindComponentByClass<UBR_BackpackComponent>())
	{
		if (IsServer())
		{
			Bag->RemoveItem(BRItems::IndexOf(Spec->Ammo), Take);
		}
	}
}

void UBR_ArsenalComponent::RequestDrop()
{
	if (IsServer())
	{
		ServerDrop_Implementation();
	}
	else
	{
		ServerDrop();
	}
}

void UBR_ArsenalComponent::RequestDropSlot(int32 Slot)
{
	if (IsServer())
	{
		ServerDropSlot_Implementation(Slot);
	}
	else
	{
		ServerDropSlot(Slot);
	}
}

void UBR_ArsenalComponent::ServerDropSlot_Implementation(int32 Slot)
{
	if (!Slots.IsValidIndex(Slot) || Slots[Slot].IsEmpty())
	{
		return;
	}
	if (Slot == ActiveSlot)
	{
		ServerDrop_Implementation();
		return;
	}
	const APawn* Pawn = GetOwningPawn();
	DropSlotAt(Slot, Pawn ? Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 90.f : FVector::ZeroVector);
}

void UBR_ArsenalComponent::ServerDrop_Implementation()
{
	if (!IsArmed())
	{
		return;
	}
	if (bReloading)
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
		bReloading = false;
	}
	const APawn* Pawn = GetOwningPawn();
	DropSlotAt(ActiveSlot, Pawn ? Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 90.f : FVector::ZeroVector);
	ActiveSlot = INDEX_NONE;
	for (int32 S = 0; S < NumSlots; ++S)
	{
		if (!Slots[S].IsEmpty())
		{
			ActiveSlot = S;
			break;
		}
	}
}

void UBR_ArsenalComponent::ServerSetAiming_Implementation(bool bNewAiming)
{
	bAiming = bNewAiming;
}

void UBR_ArsenalComponent::OnRep_Loadout()
{
}

void UBR_ArsenalComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_ArsenalComponent, Slots);
	DOREPLIFETIME(UBR_ArsenalComponent, ActiveSlot);
	DOREPLIFETIME_CONDITION(UBR_ArsenalComponent, bAiming, COND_SkipOwner);
	DOREPLIFETIME(UBR_ArsenalComponent, bReloading);
}

// ---------------------------------------------------------------------------------------------

namespace BRArsenalDebug
{
	UBR_ArsenalComponent* LocalArsenal(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		return Pawn ? Pawn->FindComponentByClass<UBR_ArsenalComponent>() : nullptr;
	}

	int32 ParseGun(const FString& Arg)
	{
		if (Arg.IsNumeric())
		{
			return FCString::Atoi(*Arg);
		}
		return BRGuns::IndexOf(FName(*Arg.ToUpper()));
	}

	void GiveGun(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ArsenalComponent* Arsenal = LocalArsenal(World))
		{
			for (const FString& Arg : Args)
			{
				Arsenal->GiveGun(ParseGun(Arg));
			}
		}
	}

	void Equip(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ArsenalComponent* Arsenal = LocalArsenal(World))
		{
			Arsenal->RequestEquip(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : INDEX_NONE);
		}
	}

	void Trigger(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ArsenalComponent* Arsenal = LocalArsenal(World))
		{
			Arsenal->DebugSetTrigger(Args.Num() > 0 && Args[0] != TEXT("x") ? FCString::Atoi(*Args[0]) : -1);
		}
	}

	void Aim(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ArsenalComponent* Arsenal = LocalArsenal(World))
		{
			Arsenal->DebugSetAim(Args.Num() > 0 && Args[0] != TEXT("x") ? FCString::Atoi(*Args[0]) : -1);
		}
	}

	void IronSights(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ArsenalComponent* Arsenal = LocalArsenal(World))
		{
			Arsenal->DebugSetIronSights(Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0);
		}
	}
	static FAutoConsoleCommandWithWorldAndArgs IronCmd(TEXT("BR.IronSights"), TEXT("BR.IronSights 1|0"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&IronSights));

	void Reload(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ArsenalComponent* Arsenal = LocalArsenal(World))
		{
			Arsenal->RequestReload();
		}
	}

	/** Every gun laid out in canonical orientation in front of the player, grip (green) and muzzle (red) marked. */
	void Lineup(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			return;
		}
		const bool bPickups = Args.Num() > 0 && Args[0] == TEXT("pickups");
		const int32 Single = Args.Num() > 0 && !bPickups ? BRGuns::IndexOf(FName(*Args[0])) : INDEX_NONE;
		if (Single != INDEX_NONE)
		{
			const FBR_GunSpec& G = BRGuns::All()[Single];
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector At = Pawn->GetActorLocation() + FVector(0.f, 0.f, 150.f);
			ABR_WeaponPickup* Pickup = World->SpawnActor<ABR_WeaponPickup>(ABR_WeaponPickup::StaticClass(), FTransform(FRotator(0.f, Pawn->GetActorRotation().Yaw, 0.f), At), Params);
			USkeletalMeshComponent* Mesh = Pickup ? Pickup->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
			if (Mesh)
			{
				Pickup->InitPickup(Single, 0, 0);
				Pickup->SetActorTickEnabled(false);
				Mesh->SetRelativeRotation(G.MeshRotation);
				Mesh->SetRelativeLocation(FVector::ZeroVector);
				const FTransform T = Mesh->GetComponentTransform();
				const FQuat ToMesh = G.MeshRotation.Quaternion().Inverse();
				auto P = [&](const FVector& Canonical) { return T.TransformPosition(ToMesh.RotateVector(Canonical)); };
				DrawDebugSphere(World, P(G.GripPoint), 0.8f, 8, FColor::Green, true, 120.f);
				DrawDebugSphere(World, P(G.MuzzlePoint), 0.8f, 8, FColor::Red, true, 120.f);
				DrawDebugSphere(World, P(G.SightPoint), 0.8f, 8, FColor::Blue, true, 120.f);
				DrawDebugSphere(World, P(G.SupportPoint), 0.8f, 8, FColor::Yellow, true, 120.f);
				DrawDebugLine(World, P(G.SightPoint - FVector(G.EyeRelief, 0.f, 0.f)), P(G.SightPoint + FVector(80.f, 0.f, 0.f)), FColor::Cyan, true, 120.f, 0, 0.2f);
				for (int32 X = -30; X <= 90; X += 10)
				{
					DrawDebugLine(World, P(FVector(X, 0.f, -12.f)), P(FVector(X, 0.f, X % 50 == 0 ? -18.f : -14.f)), FColor::White, true, 120.f, 0, 0.2f);
				}
				for (int32 Z = -10; Z <= 20; Z += 5)
				{
					DrawDebugLine(World, P(FVector(-32.f, 0.f, Z)), P(FVector(Z % 10 == 0 ? -38.f : -35.f, 0.f, Z)), FColor::White, true, 120.f, 0, 0.2f);
				}
			}
			return;
		}
		const FVector Origin = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 700.f;
		const FVector Side = Pawn->GetActorRightVector();
		const TArray<FBR_GunSpec>& Guns = BRGuns::All();
		const int32 Rows = (Guns.Num() + 1) / 2;
		for (int32 i = 0; i < Guns.Num(); ++i)
		{
			const int32 Col = i / Rows;
			const int32 Row = i % Rows;
			const FVector At = bPickups
				? BRArsenal::GroundBelow(World, Origin + Side * ((i - Guns.Num() * 0.5f) * 60.f), Pawn)
				: Origin + Side * ((Col - 0.5f) * 150.f) + FVector(0.f, 0.f, 380.f - Row * 32.f);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ABR_WeaponPickup* Pickup = World->SpawnActor<ABR_WeaponPickup>(ABR_WeaponPickup::StaticClass(),
				FTransform(FRotator(0.f, Pawn->GetActorRotation().Yaw + 90.f, 0.f), At), Params);
			if (!Pickup)
			{
				continue;
			}
			Pickup->InitPickup(i, Guns[i].MagSize, Guns[i].ReserveOnPickup());
			if (bPickups)
			{
				continue;
			}
			if (USkeletalMeshComponent* Mesh = Pickup->FindComponentByClass<USkeletalMeshComponent>())
			{
				Mesh->SetRelativeRotation(Guns[i].MeshRotation);
				Mesh->SetRelativeLocation(FVector::ZeroVector);
				DrawDebugString(World, Pickup->GetActorLocation() - Pickup->GetActorForwardVector() * 60.f, Guns[i].Id.ToString(), nullptr, FColor::Yellow, 120.f, true, 1.2f);
				const FTransform T = Mesh->GetComponentTransform();
				const FQuat ToMesh = Guns[i].MeshRotation.Quaternion().Inverse();
				DrawDebugSphere(World, T.TransformPosition(ToMesh.RotateVector(Guns[i].GripPoint)), 2.5f, 8, FColor::Green, true, 120.f);
				DrawDebugSphere(World, T.TransformPosition(ToMesh.RotateVector(Guns[i].MuzzlePoint)), 2.5f, 8, FColor::Red, true, 120.f);
			}
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs GiveCmd(TEXT("BR.GiveGun"), TEXT("BR.GiveGun <id|index>..."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveGun));
	static FAutoConsoleCommandWithWorldAndArgs EquipCmd(TEXT("BR.EquipSlot"), TEXT("BR.EquipSlot <0|1|2|-1>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Equip));
	static FAutoConsoleCommandWithWorldAndArgs TriggerCmd(TEXT("BR.DebugTrigger"), TEXT("BR.DebugTrigger 1|0|x"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Trigger));
	static FAutoConsoleCommandWithWorldAndArgs AimCmd(TEXT("BR.DebugAim"), TEXT("BR.DebugAim 1|0|x"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Aim));
	static FAutoConsoleCommandWithWorldAndArgs ReloadCmd(TEXT("BR.DebugReload"), TEXT("BR.DebugReload"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Reload));
	void TeleportGround(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || Args.Num() < 2)
		{
			return;
		}
		const FVector Top(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]), 60000.f);
		const FVector Ground = BRArsenal::GroundBelow(World, Top, Pawn);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRTeleport), true, Pawn);
		const FVector Spot = World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.f, 0.f, 120000.f), ECC_Visibility, Params) ? Hit.ImpactPoint : Ground;
		Pawn->TeleportTo(Spot + FVector(0.f, 0.f, 120.f), Pawn->GetActorRotation());
	}

	void DebugBones(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		ACharacter* Char = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		USkeletalMeshComponent* Mesh = Char ? BRArsenal::VisualMesh(Char) : nullptr;
		if (!Mesh)
		{
			return;
		}
		static const TCHAR* Names[] = { TEXT("root"), TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("neck_01"), TEXT("head"), TEXT("clavicle_r"), TEXT("hand_r"), TEXT("hand_l"), TEXT("foot_l") };
		for (const TCHAR* Name : Names)
		{
			const int32 Index = Mesh->GetBoneIndex(Name);
			if (Index == INDEX_NONE)
			{
				continue;
			}
			const FTransform CS = Mesh->GetBoneTransform(Index, FTransform::Identity);
			const FTransform Local = Mesh->GetBoneSpaceTransforms().IsValidIndex(Index) ? Mesh->GetBoneSpaceTransforms()[Index] : FTransform::Identity;
			UE_LOG(LogTemp, Display, TEXT("[BRBones] %s cs %s scale %s | local t %s r %s s %s"), Name, *CS.GetLocation().ToString(), *CS.GetScale3D().ToString(),
				*Local.GetLocation().ToString(), *Local.Rotator().ToString(), *Local.GetScale3D().ToString());
		}
		if (UAnimInstance* Anim = Mesh->GetAnimInstance())
		{
			UE_LOG(LogTemp, Display, TEXT("[BRBones] anim %s"), *Anim->GetClass()->GetName());
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs BonesCmd(TEXT("BR.DebugBones"), TEXT("Log main bone transforms of the local pawn"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebugBones));
	static FAutoConsoleCommandWithWorldAndArgs TeleportGroundCmd(TEXT("BR.TeleportGround"), TEXT("BR.TeleportGround X Y"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TeleportGround));
	static FAutoConsoleCommandWithWorldAndArgs LineupCmd(TEXT("BR.GunLineup"), TEXT("BR.GunLineup [pickups]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Lineup));
}
