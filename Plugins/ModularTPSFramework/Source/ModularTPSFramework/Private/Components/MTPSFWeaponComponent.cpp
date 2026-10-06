#include "Components/MTPSFWeaponComponent.h"

#include "Actors/MTPSFWeaponBase.h"
#include "Components/MTPSFAssetLoaderComponent.h"
#include "Data/DA_WeaponAnimationSet.h"
#include "Data/DA_WeaponBehaviorConfig.h"
#include "Data/DA_WeaponEffectsConfig.h"
#include "Data/MTPSFWeaponConfigRow.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/MTPSFWeaponInteractionInterface.h"
#include "Net/UnrealNetwork.h"

UMTPSFWeaponComponent::UMTPSFWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMTPSFWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMTPSFWeaponComponent, ReplicatedLoadout);
}

EMTPSFWeaponSlot UMTPSFWeaponComponent::WeaponSlotFromByte(const uint8 SlotByte)
{
	switch (SlotByte)
	{
	case 1:
		return EMTPSFWeaponSlot::PrimaryB;
	case 2:
		return EMTPSFWeaponSlot::Secondary;
	default:
		return EMTPSFWeaponSlot::PrimaryA;
	}
}

uint8 UMTPSFWeaponComponent::WeaponSlotToByte(const EMTPSFWeaponSlot Slot)
{
	switch (Slot)
	{
	case EMTPSFWeaponSlot::PrimaryB:
		return 1;
	case EMTPSFWeaponSlot::Secondary:
		return 2;
	default:
		return 0;
	}
}

void UMTPSFWeaponComponent::PushReplicatedLoadoutFromLocalState()
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	ReplicatedLoadout.SlotPrimaryA = WeaponSlots.FindRef(EMTPSFWeaponSlot::PrimaryA);
	ReplicatedLoadout.SlotPrimaryA.SlotType = EMTPSFWeaponSlot::PrimaryA;
	ReplicatedLoadout.SlotPrimaryB = WeaponSlots.FindRef(EMTPSFWeaponSlot::PrimaryB);
	ReplicatedLoadout.SlotPrimaryB.SlotType = EMTPSFWeaponSlot::PrimaryB;
	ReplicatedLoadout.SlotSecondary = WeaponSlots.FindRef(EMTPSFWeaponSlot::Secondary);
	ReplicatedLoadout.SlotSecondary.SlotType = EMTPSFWeaponSlot::Secondary;
	ReplicatedLoadout.ActiveWeaponSlot = WeaponSlotToByte(ActiveSlot);
	ReplicatedLoadout.bHasActiveWeapon = bHasActiveWeapon;

	if (OwnerActor)
	{
		OwnerActor->ForceNetUpdate();
	}

	BroadcastActiveWeaponAmmoToHud();
}

void UMTPSFWeaponComponent::BroadcastActiveWeaponAmmoToHud()
{
	if (!bHasActiveWeapon)
	{
		OnActiveWeaponAmmoSummaryForHud.Broadcast(NAME_None, ActiveSlot, 0, 0, 0);
		OnActiveWeaponMagazineAmmoForHud.Broadcast(0, 0, NAME_None, ActiveSlot);
		OnActiveWeaponReserveAmmoForHud.Broadcast(0, NAME_None, ActiveSlot);
		return;
	}

	const FMTPSFWeaponSlotState* ActiveState = WeaponSlots.Find(ActiveSlot);
	if (!ActiveState || ActiveState->WeaponId.IsNone())
	{
		OnActiveWeaponAmmoSummaryForHud.Broadcast(NAME_None, ActiveSlot, 0, 0, 0);
		OnActiveWeaponMagazineAmmoForHud.Broadcast(0, 0, NAME_None, ActiveSlot);
		OnActiveWeaponReserveAmmoForHud.Broadcast(0, NAME_None, ActiveSlot);
		return;
	}

	int32 MagazineSize = 0;
	FMTPSFWeaponConfigRow Config;
	if (TryGetWeaponConfig(ActiveState->WeaponId, Config))
	{
		MagazineSize = FMath::Max(0, Config.MagazineSize);
	}

	const int32 Loaded = ActiveState->LoadedAmmo;
	const int32 Reserve = ActiveState->ReserveAmmo;
	const FName WeaponId = ActiveState->WeaponId;

	OnActiveWeaponAmmoSummaryForHud.Broadcast(WeaponId, ActiveSlot, Loaded, Reserve, MagazineSize);
	OnActiveWeaponMagazineAmmoForHud.Broadcast(Loaded, MagazineSize, WeaponId, ActiveSlot);
	OnActiveWeaponReserveAmmoForHud.Broadcast(Reserve, WeaponId, ActiveSlot);
}

void UMTPSFWeaponComponent::ApplyReplicatedLoadoutToLocalState(const bool bEmitEquipEvents)
{
	const FMTPSFReplicatedWeaponLoadout Previous = LastAppliedLoadoutForEvents;

	auto CopySlot = [](FMTPSFWeaponSlotState& Dest, const FMTPSFWeaponSlotState& Src, const EMTPSFWeaponSlot SlotType)
	{
		Dest = Src;
		Dest.SlotType = SlotType;
	};

	FMTPSFWeaponSlotState& SA = WeaponSlots.FindOrAdd(EMTPSFWeaponSlot::PrimaryA);
	FMTPSFWeaponSlotState& SB = WeaponSlots.FindOrAdd(EMTPSFWeaponSlot::PrimaryB);
	FMTPSFWeaponSlotState& SC = WeaponSlots.FindOrAdd(EMTPSFWeaponSlot::Secondary);
	CopySlot(SA, ReplicatedLoadout.SlotPrimaryA, EMTPSFWeaponSlot::PrimaryA);
	CopySlot(SB, ReplicatedLoadout.SlotPrimaryB, EMTPSFWeaponSlot::PrimaryB);
	CopySlot(SC, ReplicatedLoadout.SlotSecondary, EMTPSFWeaponSlot::Secondary);
	WeaponActorBySlot.FindOrAdd(EMTPSFWeaponSlot::PrimaryA);
	WeaponActorBySlot.FindOrAdd(EMTPSFWeaponSlot::PrimaryB);
	WeaponActorBySlot.FindOrAdd(EMTPSFWeaponSlot::Secondary);

	const EMTPSFWeaponSlot NewActiveSlot = WeaponSlotFromByte(ReplicatedLoadout.ActiveWeaponSlot);
	ActiveSlot = NewActiveSlot;
	bHasActiveWeapon = ReplicatedLoadout.bHasActiveWeapon;

	const bool bIdentityOrActiveChanged =
		Previous.bHasActiveWeapon != ReplicatedLoadout.bHasActiveWeapon || Previous.ActiveWeaponSlot != ReplicatedLoadout.ActiveWeaponSlot
		|| Previous.SlotPrimaryA.WeaponId != ReplicatedLoadout.SlotPrimaryA.WeaponId
		|| Previous.SlotPrimaryB.WeaponId != ReplicatedLoadout.SlotPrimaryB.WeaponId
		|| Previous.SlotSecondary.WeaponId != ReplicatedLoadout.SlotSecondary.WeaponId;

	const bool bAmmoOnly =
		!bIdentityOrActiveChanged
		&& (Previous.SlotPrimaryA.LoadedAmmo != ReplicatedLoadout.SlotPrimaryA.LoadedAmmo
			|| Previous.SlotPrimaryA.ReserveAmmo != ReplicatedLoadout.SlotPrimaryA.ReserveAmmo
			|| Previous.SlotPrimaryB.LoadedAmmo != ReplicatedLoadout.SlotPrimaryB.LoadedAmmo
			|| Previous.SlotPrimaryB.ReserveAmmo != ReplicatedLoadout.SlotPrimaryB.ReserveAmmo
			|| Previous.SlotSecondary.LoadedAmmo != ReplicatedLoadout.SlotSecondary.LoadedAmmo
			|| Previous.SlotSecondary.ReserveAmmo != ReplicatedLoadout.SlotSecondary.ReserveAmmo);

	if (bAmmoOnly)
	{
		LastAppliedLoadoutForEvents = ReplicatedLoadout;
		BroadcastActiveWeaponAmmoToHud();
		return;
	}

	auto ClearSlotActorIfIdNone = [this](const EMTPSFWeaponSlot SlotType, const FName WeaponId)
	{
		if (!WeaponId.IsNone())
		{
			return;
		}

		if (AMTPSFWeaponBase* Existing = GetWeaponActorForSlot(SlotType))
		{
			if (ActiveWeaponActor == Existing)
			{
				ActiveWeaponActor = nullptr;
			}
			Existing->Destroy();
			WeaponActorBySlot[SlotType] = nullptr;
		}
	};

	ClearSlotActorIfIdNone(EMTPSFWeaponSlot::PrimaryA, SA.WeaponId);
	ClearSlotActorIfIdNone(EMTPSFWeaponSlot::PrimaryB, SB.WeaponId);
	ClearSlotActorIfIdNone(EMTPSFWeaponSlot::Secondary, SC.WeaponId);

	auto EnsureForSlot = [this](const EMTPSFWeaponSlot SlotType, const FMTPSFWeaponSlotState& State) -> bool
	{
		if (State.WeaponId.IsNone())
		{
			return true;
		}

		FMTPSFWeaponConfigRow Config;
		if (!TryGetWeaponConfig(State.WeaponId, Config))
		{
			return false;
		}

		AMTPSFWeaponBase* SpawnedActor = nullptr;
		return EnsureWeaponActorForSlot(SlotType, Config, SpawnedActor);
	};

	EnsureForSlot(EMTPSFWeaponSlot::PrimaryA, SA);
	EnsureForSlot(EMTPSFWeaponSlot::PrimaryB, SB);
	EnsureForSlot(EMTPSFWeaponSlot::Secondary, SC);

	ActiveWeaponActor = nullptr;

	const auto HolsterNonActive = [this](const EMTPSFWeaponSlot SlotType)
	{
		if (!bHasActiveWeapon || ActiveSlot != SlotType)
		{
			if (AMTPSFWeaponBase* WeaponActor = GetWeaponActorForSlot(SlotType))
			{
				AttachWeaponActorToSlot(WeaponActor, SlotType, false);
			}
		}
	};

	HolsterNonActive(EMTPSFWeaponSlot::PrimaryA);
	HolsterNonActive(EMTPSFWeaponSlot::PrimaryB);
	HolsterNonActive(EMTPSFWeaponSlot::Secondary);

	if (bHasActiveWeapon)
	{
		FMTPSFWeaponSlotState* ActiveState = WeaponSlots.Find(ActiveSlot);
		if (ActiveState && !ActiveState->WeaponId.IsNone())
		{
			FMTPSFWeaponConfigRow Config;
			if (TryGetWeaponConfig(ActiveState->WeaponId, Config))
			{
				AMTPSFWeaponBase* EquippedActor = nullptr;
				if (EnsureWeaponActorForSlot(ActiveSlot, Config, EquippedActor) && EquippedActor)
				{
					if (EquippedActor->EquipToActor(GetOwner(), ActiveSlot, GetSocketForSlot(ActiveSlot, true)))
					{
						SetStowedVisibility(EquippedActor, true);
						ActiveWeaponActor = EquippedActor;
					}
				}
			}
		}
	}

	if (bEmitEquipEvents && bIdentityOrActiveChanged)
	{
		const FName PrevActiveId =
			Previous.bHasActiveWeapon ? (Previous.ActiveWeaponSlot == 0   ? Previous.SlotPrimaryA.WeaponId
				 : Previous.ActiveWeaponSlot == 1 ? Previous.SlotPrimaryB.WeaponId
												   : Previous.SlotSecondary.WeaponId)
									  : NAME_None;
		const FName NewActiveId =
			bHasActiveWeapon ? (WeaponSlotToByte(ActiveSlot) == 0   ? ReplicatedLoadout.SlotPrimaryA.WeaponId
					: WeaponSlotToByte(ActiveSlot) == 1 ? ReplicatedLoadout.SlotPrimaryB.WeaponId
														: ReplicatedLoadout.SlotSecondary.WeaponId)
							 : NAME_None;

		if (Previous.bHasActiveWeapon && (!bHasActiveWeapon || Previous.ActiveWeaponSlot != ReplicatedLoadout.ActiveWeaponSlot))
		{
			const EMTPSFWeaponSlot PrevSlot = WeaponSlotFromByte(Previous.ActiveWeaponSlot);
			if (!PrevActiveId.IsNone())
			{
				OnWeaponUnequippedFromSlot.Broadcast(PrevSlot, PrevActiveId);
			}
		}

		if (bHasActiveWeapon && (!Previous.bHasActiveWeapon || Previous.ActiveWeaponSlot != ReplicatedLoadout.ActiveWeaponSlot))
		{
			if (!NewActiveId.IsNone())
			{
				OnWeaponEquippedToSlot.Broadcast(ActiveSlot, NewActiveId);
				OnActiveWeaponChanged.Broadcast(ActiveSlot);
			}
		}

		for (const EMTPSFWeaponSlot SlotType : {EMTPSFWeaponSlot::PrimaryA, EMTPSFWeaponSlot::PrimaryB, EMTPSFWeaponSlot::Secondary})
		{
			const FName OldId = SlotType == EMTPSFWeaponSlot::PrimaryA	 ? Previous.SlotPrimaryA.WeaponId
				: SlotType == EMTPSFWeaponSlot::PrimaryB				 ? Previous.SlotPrimaryB.WeaponId
																	 : Previous.SlotSecondary.WeaponId;
			const FName NewId = SlotType == EMTPSFWeaponSlot::PrimaryA	 ? ReplicatedLoadout.SlotPrimaryA.WeaponId
				: SlotType == EMTPSFWeaponSlot::PrimaryB				 ? ReplicatedLoadout.SlotPrimaryB.WeaponId
																	 : ReplicatedLoadout.SlotSecondary.WeaponId;

			if (OldId != NewId)
			{
				OnWeaponSlotChanged.Broadcast(SlotType, NewId);
			}
		}
	}

	LastAppliedLoadoutForEvents = ReplicatedLoadout;
	BroadcastActiveWeaponAmmoToHud();
}

void UMTPSFWeaponComponent::OnRep_ReplicatedLoadout()
{
	ApplyReplicatedLoadoutToLocalState(true);
}

void UMTPSFWeaponComponent::Server_EquipSlot_Implementation(const uint8 SlotByte)
{
	EquipSlot_Internal(WeaponSlotFromByte(SlotByte));
}

bool UMTPSFWeaponComponent::Server_EquipSlot_Validate(const uint8 SlotByte)
{
	return SlotByte <= 2;
}

void UMTPSFWeaponComponent::Server_UnequipActiveWeapon_Implementation()
{
	UnequipActiveWeapon_Internal();
}

bool UMTPSFWeaponComponent::Server_UnequipActiveWeapon_Validate()
{
	return true;
}

void UMTPSFWeaponComponent::Server_TryAssignWeaponToSlot_Implementation(const FName WeaponId, const uint8 SlotByte)
{
	TryAssignWeaponToSlot_Internal(WeaponId, WeaponSlotFromByte(SlotByte));
}

bool UMTPSFWeaponComponent::Server_TryAssignWeaponToSlot_Validate(const FName WeaponId, const uint8 SlotByte)
{
	return SlotByte <= 2 && !WeaponId.IsNone();
}

void UMTPSFWeaponComponent::Server_RemoveWeaponFromSlot_Implementation(const uint8 SlotByte, const bool bDestroyActor)
{
	RemoveWeaponFromSlot_Internal(WeaponSlotFromByte(SlotByte), bDestroyActor);
}

bool UMTPSFWeaponComponent::Server_RemoveWeaponFromSlot_Validate(const uint8 SlotByte, const bool bDestroyActor)
{
	return SlotByte <= 2;
}

void UMTPSFWeaponComponent::Server_PickupWeaponFromGround_Implementation(
	AMTPSFWeaponBase* GroundWeaponActor,
	const uint8 SlotByte,
	const bool bAutoEquip,
	const bool bReplaceExisting)
{
	PickupWeaponFromGround_Internal(GroundWeaponActor, WeaponSlotFromByte(SlotByte), bAutoEquip, bReplaceExisting);
}

bool UMTPSFWeaponComponent::Server_PickupWeaponFromGround_Validate(
	AMTPSFWeaponBase* GroundWeaponActor,
	const uint8 SlotByte,
	const bool bAutoEquip,
	const bool bReplaceExisting)
{
	return SlotByte <= 2 && GroundWeaponActor != nullptr;
}

void UMTPSFWeaponComponent::Server_DropWeaponFromSlot_Implementation(
	const uint8 SlotByte,
	const FVector_NetQuantize Location,
	const FRotator Rotation,
	const bool bAutoEquipNextWeapon)
{
	const FTransform DropTransform(Rotation, FVector(Location));
	DropWeaponFromSlotToGround_Internal(WeaponSlotFromByte(SlotByte), DropTransform, bAutoEquipNextWeapon);
}

bool UMTPSFWeaponComponent::Server_DropWeaponFromSlot_Validate(
	const uint8 SlotByte,
	const FVector_NetQuantize Location,
	const FRotator Rotation,
	const bool bAutoEquipNextWeapon)
{
	return SlotByte <= 2;
}

void UMTPSFWeaponComponent::Server_CyclePrimaryWeapons_Implementation()
{
	CyclePrimaryWeapons_Internal();
}

bool UMTPSFWeaponComponent::Server_CyclePrimaryWeapons_Validate()
{
	return true;
}

void UMTPSFWeaponComponent::Server_SwitchToNextAvailableWeapon_Implementation()
{
	SwitchToNextAvailableWeapon_Internal();
}

bool UMTPSFWeaponComponent::Server_SwitchToNextAvailableWeapon_Validate()
{
	return true;
}

void UMTPSFWeaponComponent::InitializeCoreComponent()
{
	Super::InitializeCoreComponent();
	SetIsReplicated(true);
	InitializeDefaultSlots();
	CachedAssetLoader = GetOwner() ? GetOwner()->FindComponentByClass<UMTPSFAssetLoaderComponent>() : nullptr;

	if (AActor* OwnerActor = GetOwner(); OwnerActor && OwnerActor->HasAuthority())
	{
		PushReplicatedLoadoutFromLocalState();
	}
}

void UMTPSFWeaponComponent::EnsureRuntimeInitialized()
{
	if (!bCoreInitialized)
	{
		InitializeCoreComponent();
	}

	if (WeaponSlots.Num() == 0)
	{
		InitializeDefaultSlots();
	}

	if (!CachedAssetLoader && GetOwner())
	{
		CachedAssetLoader = GetOwner()->FindComponentByClass<UMTPSFAssetLoaderComponent>();
	}
}

void UMTPSFWeaponComponent::InitializeDefaultSlots()
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		for (const EMTPSFWeaponSlot SlotType : {EMTPSFWeaponSlot::PrimaryA, EMTPSFWeaponSlot::PrimaryB, EMTPSFWeaponSlot::Secondary})
		{
			FMTPSFWeaponSlotState NewState;
			NewState.SlotType = SlotType;
			WeaponSlots.FindOrAdd(SlotType) = NewState;
			WeaponActorBySlot.FindOrAdd(SlotType, nullptr);
		}

		return;
	}

	WeaponSlots.Reset();
	WeaponActorBySlot.Reset();

	for (const EMTPSFWeaponSlot SlotType : {EMTPSFWeaponSlot::PrimaryA, EMTPSFWeaponSlot::PrimaryB, EMTPSFWeaponSlot::Secondary})
	{
		FMTPSFWeaponSlotState NewState;
		NewState.SlotType = SlotType;
		WeaponSlots.Add(SlotType, NewState);
		WeaponActorBySlot.Add(SlotType, nullptr);
	}

	ActiveSlot = EMTPSFWeaponSlot::PrimaryA;
	bHasActiveWeapon = false;
	ActiveWeaponActor = nullptr;
}

bool UMTPSFWeaponComponent::TryGetWeaponConfig(const FName WeaponId, FMTPSFWeaponConfigRow& OutConfig) const
{
	if (WeaponId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): TryGetWeaponConfig failed because WeaponId is None."), *GetNameSafe(this));
		return false;
	}

	UDataTable* ConfigTable = WeaponConfigTable.LoadSynchronous();
	if (!ConfigTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): WeaponConfigTable is not assigned or could not be loaded."), *GetNameSafe(this));
		return false;
	}

	constexpr TCHAR ContextText[] = TEXT("UMTPSFWeaponComponent::TryGetWeaponConfig");
	const FMTPSFWeaponConfigRow* Row = ConfigTable->FindRow<FMTPSFWeaponConfigRow>(WeaponId, ContextText, false);
	if (Row)
	{
		OutConfig = *Row;
		if (OutConfig.WeaponId.IsNone())
		{
			OutConfig.WeaponId = WeaponId;
		}

		return true;
	}

	// Fallback: allow row names that differ from the WeaponId field value.
	TArray<FMTPSFWeaponConfigRow*> AllRows;
	ConfigTable->GetAllRows(ContextText, AllRows);
	for (const FMTPSFWeaponConfigRow* CandidateRow : AllRows)
	{
		if (CandidateRow && CandidateRow->WeaponId == WeaponId)
		{
			OutConfig = *CandidateRow;
			return true;
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("MTPSF Weapon (%s): WeaponId '%s' not found in table '%s' (neither row name nor WeaponId field)."),
		*GetNameSafe(this),
		*WeaponId.ToString(),
		*GetNameSafe(ConfigTable));
	return false;
}

bool UMTPSFWeaponComponent::IsConfigCompatibleWithSlot(const FMTPSFWeaponConfigRow& Config, const EMTPSFWeaponSlot TargetSlot) const
{
	const bool bIsSecondaryWeapon = Config.SecondaryType != EMTPSFSecondaryWeaponType::None;

	if (TargetSlot == EMTPSFWeaponSlot::Secondary)
	{
		// The secondary slot is reserved for pistol/knife-style entries only.
		return bIsSecondaryWeapon;
	}

	// Primary slots must not contain secondary-typed weapons.
	return !bIsSecondaryWeapon;
}

bool UMTPSFWeaponComponent::CanAssignWeaponToSlot(const FName WeaponId, const EMTPSFWeaponSlot TargetSlot) const
{
	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(WeaponId, Config))
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): CanAssignWeaponToSlot failed. Config not found for WeaponId '%s'."), *GetNameSafe(this), *WeaponId.ToString());
		return false;
	}

	if (!IsConfigCompatibleWithSlot(Config, TargetSlot))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MTPSF Weapon (%s): Slot incompatibility. WeaponId '%s' SecondaryType=%d cannot be assigned to slot %d."),
			*GetNameSafe(this),
			*WeaponId.ToString(),
			static_cast<int32>(Config.SecondaryType),
			static_cast<int32>(TargetSlot));
		return false;
	}

	if (AActor* OwnerActor = GetOwner())
	{
		if (OwnerActor->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
		{
			return IMTPSFWeaponInteractionInterface::Execute_CanEquipWeapon(OwnerActor, WeaponId, TargetSlot);
		}
	}

	return true;
}

void UMTPSFWeaponComponent::ApplyWeaponConfigToState(const FMTPSFWeaponConfigRow& Config, FMTPSFWeaponSlotState& InOutState) const
{
	InOutState.WeaponId = Config.WeaponId;
	InOutState.SecondaryType = Config.SecondaryType;
	InOutState.LoadedAmmo = Config.MagazineSize;
	InOutState.ReserveAmmo = Config.MaxReserveAmmo;
}

FName UMTPSFWeaponComponent::GetSocketForSlot(const EMTPSFWeaponSlot SlotType, const bool bEquipNow) const
{
	if (bEquipNow)
	{
		return EquippedSocketName;
	}

	switch (SlotType)
	{
	case EMTPSFWeaponSlot::PrimaryA:
		return PrimaryAHolsterSocket;
	case EMTPSFWeaponSlot::PrimaryB:
		return PrimaryBHolsterSocket;
	case EMTPSFWeaponSlot::Secondary:
		return SecondaryHolsterSocket;
	default:
		return NAME_None;
	}
}

void UMTPSFWeaponComponent::SetStowedVisibility(AMTPSFWeaponBase* WeaponActor, const bool bIsEquipped) const
{
	if (!WeaponActor)
	{
		return;
	}

	const bool bHideActor = !bIsEquipped && bHideStowedWeapons;
	WeaponActor->SetActorHiddenInGame(bHideActor);
	WeaponActor->SetActorEnableCollision(false);
}

bool UMTPSFWeaponComponent::AttachWeaponActorToSlot(AMTPSFWeaponBase* WeaponActor, const EMTPSFWeaponSlot SlotType, const bool bEquipNow)
{
	if (!WeaponActor || !GetOwner())
	{
		return false;
	}

	const FName SocketName = GetSocketForSlot(SlotType, bEquipNow);
	if (!WeaponActor->AttachToOwnerSocket(GetOwner(), SocketName))
	{
		return false;
	}

	if (bEquipNow)
	{
		WeaponActor->CurrentSlot = SlotType;
	}

	SetStowedVisibility(WeaponActor, bEquipNow);
	return true;
}

bool UMTPSFWeaponComponent::EnsureWeaponActorForSlot(const EMTPSFWeaponSlot SlotType, const FMTPSFWeaponConfigRow& Config, AMTPSFWeaponBase*& OutWeaponActor)
{
	OutWeaponActor = GetWeaponActorForSlot(SlotType);
	if (OutWeaponActor && OutWeaponActor->WeaponId == Config.WeaponId)
	{
		return true;
	}

	if (OutWeaponActor)
	{
		if (ActiveWeaponActor == OutWeaponActor)
		{
			ActiveWeaponActor = nullptr;
			bHasActiveWeapon = false;
		}

		OutWeaponActor->Destroy();
		OutWeaponActor = nullptr;
		WeaponActorBySlot[SlotType] = nullptr;
	}

	if (Config.WeaponActorClass.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): WeaponActorClass is empty for WeaponId '%s'."), *GetNameSafe(this), *Config.WeaponId.ToString());
		return false;
	}

	UClass* LoadedClass = Config.WeaponActorClass.LoadSynchronous();
	if (!LoadedClass || !LoadedClass->IsChildOf(AMTPSFWeaponBase::StaticClass()))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MTPSF Weapon (%s): WeaponActorClass '%s' is invalid. It must inherit from MTPSFWeaponBase for WeaponId '%s'."),
			*GetNameSafe(this),
			*GetNameSafe(LoadedClass),
			*Config.WeaponId.ToString());
		return false;
	}

	UWorld* World = GetWorld();
	if (!World || !GetOwner())
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): Missing World or Owner while spawning WeaponId '%s'."), *GetNameSafe(this), *Config.WeaponId.ToString());
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Cast<APawn>(GetOwner());
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	OutWeaponActor = World->SpawnActor<AMTPSFWeaponBase>(LoadedClass, FTransform::Identity, SpawnParams);
	if (!OutWeaponActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): SpawnActor failed for WeaponId '%s' class '%s'."), *GetNameSafe(this), *Config.WeaponId.ToString(), *GetNameSafe(LoadedClass));
		return false;
	}

	OutWeaponActor->InitializeFromConfigRow(Config);
	WeaponActorBySlot[SlotType] = OutWeaponActor;
	return AttachWeaponActorToSlot(OutWeaponActor, SlotType, false);
}

bool UMTPSFWeaponComponent::TryAssignWeaponToSlot(const FName WeaponId, const EMTPSFWeaponSlot TargetSlot)
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_TryAssignWeaponToSlot(WeaponId, WeaponSlotToByte(TargetSlot));
		return true;
	}

	return TryAssignWeaponToSlot_Internal(WeaponId, TargetSlot);
}

bool UMTPSFWeaponComponent::TryAssignWeaponToSlot_Internal(const FName WeaponId, const EMTPSFWeaponSlot TargetSlot)
{
	EnsureRuntimeInitialized();

	if (!CanAssignWeaponToSlot(WeaponId, TargetSlot))
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): TryAssignWeaponToSlot denied for WeaponId '%s' slot %d."), *GetNameSafe(this), *WeaponId.ToString(), static_cast<int32>(TargetSlot));
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(WeaponId, Config))
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): TryAssignWeaponToSlot failed to resolve config for WeaponId '%s'."), *GetNameSafe(this), *WeaponId.ToString());
		return false;
	}

	FMTPSFWeaponSlotState PreviousState;
	const bool bHadPreviousState = GetWeaponStateForSlot(TargetSlot, PreviousState);

	FMTPSFWeaponSlotState& SlotState = WeaponSlots.FindOrAdd(TargetSlot);
	SlotState.SlotType = TargetSlot;
	ApplyWeaponConfigToState(Config, SlotState);

	AMTPSFWeaponBase* SpawnedActor = nullptr;
	if (!EnsureWeaponActorForSlot(TargetSlot, Config, SpawnedActor))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MTPSF Weapon (%s): TryAssignWeaponToSlot failed while ensuring actor for WeaponId '%s' on slot %d."),
			*GetNameSafe(this),
			*WeaponId.ToString(),
			static_cast<int32>(TargetSlot));
		if (bHadPreviousState)
		{
			SlotState = PreviousState;
		}
		else
		{
			SlotState = FMTPSFWeaponSlotState();
			SlotState.SlotType = TargetSlot;
		}

		return false;
	}

	OnWeaponSlotChanged.Broadcast(TargetSlot, SlotState.WeaponId);

	// Auto-equip first assigned weapon so character always has a valid active context.
	if (!bHasActiveWeapon)
	{
		const bool bResult = EquipSlot_Internal(TargetSlot);
		PushReplicatedLoadoutFromLocalState();
		return bResult;
	}

	// Refresh active actor if we replaced the currently active slot's weapon.
	if (ActiveSlot == TargetSlot)
	{
		const bool bResult = EquipSlot_Internal(TargetSlot);
		PushReplicatedLoadoutFromLocalState();
		return bResult;
	}

	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::TryAssignWeaponToDefaultSlot(const FName WeaponId)
{
	EnsureRuntimeInitialized();

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(WeaponId, Config))
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): TryAssignWeaponToDefaultSlot failed. Unknown WeaponId '%s'."), *GetNameSafe(this), *WeaponId.ToString());
		return false;
	}

	return TryAssignWeaponToSlot(WeaponId, Config.DefaultSlot);
}

bool UMTPSFWeaponComponent::RemoveWeaponFromSlot(const EMTPSFWeaponSlot TargetSlot, const bool bDestroyActor)
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_RemoveWeaponFromSlot(WeaponSlotToByte(TargetSlot), bDestroyActor);
		return true;
	}

	return RemoveWeaponFromSlot_Internal(TargetSlot, bDestroyActor);
}

bool UMTPSFWeaponComponent::RemoveWeaponFromSlot_Internal(const EMTPSFWeaponSlot TargetSlot, const bool bDestroyActor)
{
	EnsureRuntimeInitialized();

	FMTPSFWeaponSlotState* SlotState = WeaponSlots.Find(TargetSlot);
	if (!SlotState)
	{
		return false;
	}

	if (bHasActiveWeapon && ActiveSlot == TargetSlot)
	{
		UnequipActiveWeapon_Internal();
	}

	if (AMTPSFWeaponBase* ExistingActor = GetWeaponActorForSlot(TargetSlot))
	{
		if (bDestroyActor)
		{
			ExistingActor->Destroy();
		}
		else
		{
			ExistingActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			ExistingActor->SetOwner(nullptr);
			ExistingActor->SetActorHiddenInGame(true);
			ExistingActor->SetActorEnableCollision(false);
		}

		WeaponActorBySlot[TargetSlot] = nullptr;
	}

	*SlotState = FMTPSFWeaponSlotState();
	SlotState->SlotType = TargetSlot;
	OnWeaponSlotChanged.Broadcast(TargetSlot, NAME_None);
	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::PickupWeaponFromGround(AMTPSFWeaponBase* GroundWeaponActor, const EMTPSFWeaponSlot TargetSlot, const bool bAutoEquip, const bool bReplaceExistingWeaponInSlot)
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		if (!GroundWeaponActor)
		{
			return false;
		}

		Server_PickupWeaponFromGround(GroundWeaponActor, WeaponSlotToByte(TargetSlot), bAutoEquip, bReplaceExistingWeaponInSlot);
		return true;
	}

	return PickupWeaponFromGround_Internal(GroundWeaponActor, TargetSlot, bAutoEquip, bReplaceExistingWeaponInSlot);
}

bool UMTPSFWeaponComponent::PickupWeaponFromGround_Internal(
	AMTPSFWeaponBase* GroundWeaponActor,
	const EMTPSFWeaponSlot TargetSlot,
	const bool bAutoEquip,
	const bool bReplaceExistingWeaponInSlot)
{
	EnsureRuntimeInitialized();

	if (!GroundWeaponActor)
	{
		return false;
	}

	const FName GroundWeaponId = GroundWeaponActor->WeaponId;
	if (GroundWeaponId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): PickupWeaponFromGround failed because ground actor has no WeaponId."), *GetNameSafe(this));
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(GroundWeaponId, Config))
	{
		return false;
	}

	if (!IsConfigCompatibleWithSlot(Config, TargetSlot))
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): PickupWeaponFromGround slot incompatibility for WeaponId '%s'."), *GetNameSafe(this), *GroundWeaponId.ToString());
		return false;
	}

	if (HasWeaponInSlot(TargetSlot))
	{
		if (!bReplaceExistingWeaponInSlot)
		{
			return false;
		}

		const FTransform ReplacementDropTransform = GroundWeaponActor->GetActorTransform();
		if (!DropWeaponFromSlotToGround_Internal(TargetSlot, ReplacementDropTransform, false))
		{
			return false;
		}
	}

	// Ensure this actor is not still mapped in another slot.
	for (TPair<EMTPSFWeaponSlot, TObjectPtr<AMTPSFWeaponBase>>& Pair : WeaponActorBySlot)
	{
		if (Pair.Value.Get() == GroundWeaponActor)
		{
			if (FMTPSFWeaponSlotState* ExistingState = WeaponSlots.Find(Pair.Key))
			{
				*ExistingState = FMTPSFWeaponSlotState();
				ExistingState->SlotType = Pair.Key;
				OnWeaponSlotChanged.Broadcast(Pair.Key, NAME_None);
			}
			Pair.Value = nullptr;
		}
	}

	FMTPSFWeaponSlotState& TargetState = WeaponSlots.FindOrAdd(TargetSlot);
	TargetState.SlotType = TargetSlot;
	ApplyWeaponConfigToState(Config, TargetState);

	GroundWeaponActor->InitializeFromConfigRow(Config);
	WeaponActorBySlot.FindOrAdd(TargetSlot) = GroundWeaponActor;

	if (!AttachWeaponActorToSlot(GroundWeaponActor, TargetSlot, false))
	{
		WeaponActorBySlot[TargetSlot] = nullptr;
		TargetState = FMTPSFWeaponSlotState();
		TargetState.SlotType = TargetSlot;
		return false;
	}

	OnWeaponSlotChanged.Broadcast(TargetSlot, TargetState.WeaponId);
	OnGroundWeaponPickedUp.Broadcast(TargetState.WeaponId, TargetSlot, GroundWeaponActor);
	BP_OnGroundWeaponPickedUp(TargetState.WeaponId, TargetSlot, GroundWeaponActor);

	if (bAutoEquip)
	{
		const bool bResult = EquipSlot_Internal(TargetSlot);
		PushReplicatedLoadoutFromLocalState();
		return bResult;
	}

	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::PickupWeaponFromGroundDefaultSlot(AMTPSFWeaponBase* GroundWeaponActor, const bool bAutoEquip, const bool bReplaceExistingWeaponInSlot)
{
	EnsureRuntimeInitialized();

	if (!GroundWeaponActor || GroundWeaponActor->WeaponId.IsNone())
	{
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(GroundWeaponActor->WeaponId, Config))
	{
		return false;
	}

	return PickupWeaponFromGround(GroundWeaponActor, Config.DefaultSlot, bAutoEquip, bReplaceExistingWeaponInSlot);
}

bool UMTPSFWeaponComponent::DropWeaponFromSlotToGround(const EMTPSFWeaponSlot SlotToDrop, const FTransform& DropTransform, const bool bAutoEquipNextWeapon)
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_DropWeaponFromSlot(WeaponSlotToByte(SlotToDrop), FVector_NetQuantize(DropTransform.GetLocation()), DropTransform.Rotator(), bAutoEquipNextWeapon);
		return true;
	}

	return DropWeaponFromSlotToGround_Internal(SlotToDrop, DropTransform, bAutoEquipNextWeapon);
}

bool UMTPSFWeaponComponent::DropWeaponFromSlotToGround_Internal(const EMTPSFWeaponSlot SlotToDrop, const FTransform& DropTransform, const bool bAutoEquipNextWeapon)
{
	EnsureRuntimeInitialized();

	FMTPSFWeaponSlotState* SlotState = WeaponSlots.Find(SlotToDrop);
	if (!SlotState || SlotState->WeaponId.IsNone())
	{
		return false;
	}

	AMTPSFWeaponBase* WeaponActor = GetWeaponActorForSlot(SlotToDrop);
	if (!WeaponActor)
	{
		return false;
	}

	const FName DroppedWeaponId = SlotState->WeaponId;
	const bool bWasActive = bHasActiveWeapon && ActiveSlot == SlotToDrop;

	if (bWasActive)
	{
		BP_OnPreUnequipWeapon(DroppedWeaponId, SlotToDrop);
		OnWeaponUnequippedFromSlot.Broadcast(SlotToDrop, DroppedWeaponId);
		BP_OnPostUnequipWeapon(DroppedWeaponId, SlotToDrop);

		if (AActor* OwnerActor = GetOwner())
		{
			if (OwnerActor->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
			{
				IMTPSFWeaponInteractionInterface::Execute_OnWeaponUnequipped(OwnerActor, DroppedWeaponId, SlotToDrop);
			}
		}
	}

	WeaponActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	WeaponActor->SetActorTransform(DropTransform);
	WeaponActor->SetOwner(nullptr);
	WeaponActor->SetActorHiddenInGame(false);
	WeaponActor->SetActorEnableCollision(true);

	WeaponActorBySlot[SlotToDrop] = nullptr;
	*SlotState = FMTPSFWeaponSlotState();
	SlotState->SlotType = SlotToDrop;

	if (bWasActive)
	{
		bHasActiveWeapon = false;
		ActiveWeaponActor = nullptr;
	}

	OnWeaponSlotChanged.Broadcast(SlotToDrop, NAME_None);
	OnGroundWeaponDropped.Broadcast(DroppedWeaponId, SlotToDrop, WeaponActor, DropTransform.GetLocation());
	BP_OnGroundWeaponDropped(DroppedWeaponId, SlotToDrop, WeaponActor, DropTransform.GetLocation());

	if (bWasActive && bAutoEquipNextWeapon)
	{
		SwitchToNextAvailableWeapon_Internal();
	}

	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::DropActiveWeaponToGround(const FTransform& DropTransform, const bool bAutoEquipNextWeapon)
{
	EnsureRuntimeInitialized();

	if (!bHasActiveWeapon)
	{
		return false;
	}

	return DropWeaponFromSlotToGround(ActiveSlot, DropTransform, bAutoEquipNextWeapon);
}

bool UMTPSFWeaponComponent::DropActiveWeaponInFront(const float ForwardDistance, const float UpOffset, const bool bAutoEquipNextWeapon)
{
	EnsureRuntimeInitialized();

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return false;
	}

	const FVector DropLocation = OwnerActor->GetActorLocation() + (OwnerActor->GetActorForwardVector() * ForwardDistance) + FVector(0.0f, 0.0f, UpOffset);
	const FRotator DropRotation = OwnerActor->GetActorRotation();
	const FTransform DropTransform(DropRotation, DropLocation);
	return DropActiveWeaponToGround(DropTransform, bAutoEquipNextWeapon);
}

bool UMTPSFWeaponComponent::EquipSlot(const EMTPSFWeaponSlot NewSlot)
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_EquipSlot(WeaponSlotToByte(NewSlot));
		return true;
	}

	return EquipSlot_Internal(NewSlot);
}

bool UMTPSFWeaponComponent::EquipSlot_Internal(const EMTPSFWeaponSlot NewSlot)
{
	EnsureRuntimeInitialized();

	FMTPSFWeaponSlotState* NewState = WeaponSlots.Find(NewSlot);
	if (!NewState || NewState->WeaponId.IsNone())
	{
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(NewState->WeaponId, Config))
	{
		return false;
	}

	AMTPSFWeaponBase* NewWeaponActor = nullptr;
	if (!EnsureWeaponActorForSlot(NewSlot, Config, NewWeaponActor) || !NewWeaponActor)
	{
		return false;
	}

	if (bHasActiveWeapon && ActiveSlot == NewSlot && ActiveWeaponActor == NewWeaponActor)
	{
		PushReplicatedLoadoutFromLocalState();
		return true;
	}

	if (bHasActiveWeapon && ActiveWeaponActor && ActiveSlot != NewSlot)
	{
		if (FMTPSFWeaponSlotState* PreviousState = WeaponSlots.Find(ActiveSlot))
		{
			BP_OnPreUnequipWeapon(PreviousState->WeaponId, ActiveSlot);
			AttachWeaponActorToSlot(ActiveWeaponActor, ActiveSlot, false);
			OnWeaponUnequippedFromSlot.Broadcast(ActiveSlot, PreviousState->WeaponId);
			BP_OnPostUnequipWeapon(PreviousState->WeaponId, ActiveSlot);

			if (AActor* OwnerActor = GetOwner())
			{
				if (OwnerActor->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
				{
					IMTPSFWeaponInteractionInterface::Execute_OnWeaponUnequipped(OwnerActor, PreviousState->WeaponId, ActiveSlot);
				}
			}
		}
	}

	BP_OnPreEquipWeapon(NewState->WeaponId, NewSlot);
	if (!NewWeaponActor->EquipToActor(GetOwner(), NewSlot, GetSocketForSlot(NewSlot, true)))
	{
		return false;
	}

	SetStowedVisibility(NewWeaponActor, true);
	ActiveSlot = NewSlot;
	ActiveWeaponActor = NewWeaponActor;
	bHasActiveWeapon = true;

	OnWeaponEquippedToSlot.Broadcast(NewSlot, NewState->WeaponId);
	OnActiveWeaponChanged.Broadcast(NewSlot);
	BP_OnPostEquipWeapon(NewState->WeaponId, NewSlot);

	if (AActor* OwnerActor = GetOwner())
	{
		if (OwnerActor->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
		{
			IMTPSFWeaponInteractionInterface::Execute_OnWeaponEquipped(OwnerActor, NewState->WeaponId, NewSlot);
		}
	}

	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::EquipPrimaryA()
{
	EnsureRuntimeInitialized();
	return EquipSlot(EMTPSFWeaponSlot::PrimaryA);
}

bool UMTPSFWeaponComponent::EquipPrimaryB()
{
	EnsureRuntimeInitialized();
	return EquipSlot(EMTPSFWeaponSlot::PrimaryB);
}

bool UMTPSFWeaponComponent::EquipSecondaryWeapon()
{
	EnsureRuntimeInitialized();
	return EquipSlot(EMTPSFWeaponSlot::Secondary);
}

bool UMTPSFWeaponComponent::HasWeaponInSlot(const EMTPSFWeaponSlot SlotType) const
{
	if (const FMTPSFWeaponSlotState* SlotState = WeaponSlots.Find(SlotType))
	{
		return !SlotState->WeaponId.IsNone();
	}

	return false;
}

bool UMTPSFWeaponComponent::CyclePrimaryWeapons()
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_CyclePrimaryWeapons();
		return true;
	}

	return CyclePrimaryWeapons_Internal();
}

bool UMTPSFWeaponComponent::CyclePrimaryWeapons_Internal()
{
	EnsureRuntimeInitialized();

	const EMTPSFWeaponSlot PreferredNext = (ActiveSlot == EMTPSFWeaponSlot::PrimaryA) ? EMTPSFWeaponSlot::PrimaryB : EMTPSFWeaponSlot::PrimaryA;
	const EMTPSFWeaponSlot Fallback = (PreferredNext == EMTPSFWeaponSlot::PrimaryA) ? EMTPSFWeaponSlot::PrimaryB : EMTPSFWeaponSlot::PrimaryA;

	if (HasWeaponInSlot(PreferredNext) && EquipSlot_Internal(PreferredNext))
	{
		return true;
	}

	if (HasWeaponInSlot(Fallback))
	{
		return EquipSlot_Internal(Fallback);
	}

	return false;
}

bool UMTPSFWeaponComponent::SwitchToNextAvailableWeapon()
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_SwitchToNextAvailableWeapon();
		return true;
	}

	return SwitchToNextAvailableWeapon_Internal();
}

bool UMTPSFWeaponComponent::SwitchToNextAvailableWeapon_Internal()
{
	EnsureRuntimeInitialized();

	const TArray<EMTPSFWeaponSlot> OrderedSlots = {EMTPSFWeaponSlot::PrimaryA, EMTPSFWeaponSlot::PrimaryB, EMTPSFWeaponSlot::Secondary};
	int32 StartIndex = OrderedSlots.IndexOfByKey(ActiveSlot);
	if (StartIndex == INDEX_NONE)
	{
		StartIndex = 0;
	}

	for (int32 Step = 1; Step <= OrderedSlots.Num(); ++Step)
	{
		const EMTPSFWeaponSlot CandidateSlot = OrderedSlots[(StartIndex + Step) % OrderedSlots.Num()];
		if (HasWeaponInSlot(CandidateSlot) && EquipSlot_Internal(CandidateSlot))
		{
			return true;
		}
	}

	return false;
}

bool UMTPSFWeaponComponent::UnequipActiveWeapon()
{
	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		Server_UnequipActiveWeapon();
		return true;
	}

	return UnequipActiveWeapon_Internal();
}

bool UMTPSFWeaponComponent::UnequipActiveWeapon_Internal()
{
	EnsureRuntimeInitialized();

	if (!bHasActiveWeapon)
	{
		return false;
	}

	FMTPSFWeaponSlotState* ActiveState = WeaponSlots.Find(ActiveSlot);
	if (!ActiveState || ActiveState->WeaponId.IsNone())
	{
		bHasActiveWeapon = false;
		ActiveWeaponActor = nullptr;
		PushReplicatedLoadoutFromLocalState();
		return false;
	}

	BP_OnPreUnequipWeapon(ActiveState->WeaponId, ActiveSlot);

	if (ActiveWeaponActor)
	{
		AttachWeaponActorToSlot(ActiveWeaponActor, ActiveSlot, false);
	}

	OnWeaponUnequippedFromSlot.Broadcast(ActiveSlot, ActiveState->WeaponId);
	BP_OnPostUnequipWeapon(ActiveState->WeaponId, ActiveSlot);

	if (AActor* OwnerActor = GetOwner())
	{
		if (OwnerActor->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
		{
			IMTPSFWeaponInteractionInterface::Execute_OnWeaponUnequipped(OwnerActor, ActiveState->WeaponId, ActiveSlot);
		}
	}

	bHasActiveWeapon = false;
	ActiveWeaponActor = nullptr;
	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::GetWeaponStateForSlot(const EMTPSFWeaponSlot Slot, FMTPSFWeaponSlotState& OutState) const
{
	if (const FMTPSFWeaponSlotState* SlotState = WeaponSlots.Find(Slot))
	{
		OutState = *SlotState;
		return true;
	}

	return false;
}

bool UMTPSFWeaponComponent::GetActiveWeaponState(FMTPSFWeaponSlotState& OutState) const
{
	if (!bHasActiveWeapon)
	{
		return false;
	}

	return GetWeaponStateForSlot(ActiveSlot, OutState);
}

bool UMTPSFWeaponComponent::GetActiveWeaponId(FName& OutWeaponId) const
{
	OutWeaponId = NAME_None;

	FMTPSFWeaponSlotState ActiveState;
	if (!GetActiveWeaponState(ActiveState))
	{
		return false;
	}

	OutWeaponId = ActiveState.WeaponId;
	return !OutWeaponId.IsNone();
}

bool UMTPSFWeaponComponent::GetActiveWeaponBehaviorConfig(UDA_WeaponBehaviorConfig*& OutBehaviorConfig) const
{
	OutBehaviorConfig = nullptr;

	if (!bHasActiveWeapon)
	{
		return false;
	}

	if (const AMTPSFWeaponBase* ActiveActor = GetActiveWeaponActor())
	{
		if (!ActiveActor->BehaviorConfig.IsNull())
		{
			OutBehaviorConfig = ActiveActor->BehaviorConfig.LoadSynchronous();
			if (OutBehaviorConfig)
			{
				return true;
			}
		}
	}

	FMTPSFWeaponSlotState ActiveState;
	if (!GetActiveWeaponState(ActiveState))
	{
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(ActiveState.WeaponId, Config) || Config.BehaviorConfig.IsNull())
	{
		return false;
	}

	OutBehaviorConfig = Config.BehaviorConfig.LoadSynchronous();
	return OutBehaviorConfig != nullptr;
}

bool UMTPSFWeaponComponent::GetActiveWeaponAnimationSet(UDA_WeaponAnimationSet*& OutAnimationSet) const
{
	OutAnimationSet = nullptr;

	if (!bHasActiveWeapon)
	{
		return false;
	}

	if (const AMTPSFWeaponBase* ActiveActor = GetActiveWeaponActor())
	{
		if (!ActiveActor->AnimationSet.IsNull())
		{
			OutAnimationSet = ActiveActor->AnimationSet.LoadSynchronous();
			if (OutAnimationSet)
			{
				return true;
			}
		}
	}

	FMTPSFWeaponSlotState ActiveState;
	if (!GetActiveWeaponState(ActiveState))
	{
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(ActiveState.WeaponId, Config) || Config.AnimationSet.IsNull())
	{
		return false;
	}

	OutAnimationSet = Config.AnimationSet.LoadSynchronous();
	return OutAnimationSet != nullptr;
}

bool UMTPSFWeaponComponent::GetActiveWeaponEffectsConfig(UDA_WeaponEffectsConfig*& OutEffectsConfig) const
{
	OutEffectsConfig = nullptr;

	if (!bHasActiveWeapon)
	{
		return false;
	}

	if (const AMTPSFWeaponBase* ActiveActor = GetActiveWeaponActor())
	{
		if (!ActiveActor->EffectsConfig.IsNull())
		{
			OutEffectsConfig = ActiveActor->EffectsConfig.LoadSynchronous();
			if (OutEffectsConfig)
			{
				return true;
			}
		}
	}

	FMTPSFWeaponSlotState ActiveState;
	if (!GetActiveWeaponState(ActiveState))
	{
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(ActiveState.WeaponId, Config) || Config.EffectsConfig.IsNull())
	{
		return false;
	}

	OutEffectsConfig = Config.EffectsConfig.LoadSynchronous();
	return OutEffectsConfig != nullptr;
}

bool UMTPSFWeaponComponent::CanConsumeAmmoForActiveWeapon(const int32 AmmoRequired) const
{
	if (AmmoRequired <= 0)
	{
		return true;
	}

	FMTPSFWeaponSlotState ActiveState;
	if (!GetActiveWeaponState(ActiveState))
	{
		return false;
	}

	return ActiveState.LoadedAmmo >= AmmoRequired;
}

bool UMTPSFWeaponComponent::ConsumeAmmoForActiveWeapon(const int32 AmmoRequired, int32& OutRemainingLoadedAmmo)
{
	EnsureRuntimeInitialized();

	OutRemainingLoadedAmmo = 0;

	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		return false;
	}

	if (AmmoRequired <= 0)
	{
		return false;
	}

	FMTPSFWeaponSlotState* ActiveState = WeaponSlots.Find(ActiveSlot);
	if (!ActiveState || ActiveState->WeaponId.IsNone())
	{
		return false;
	}

	if (ActiveState->LoadedAmmo < AmmoRequired)
	{
		OutRemainingLoadedAmmo = ActiveState->LoadedAmmo;
		return false;
	}

	ActiveState->LoadedAmmo -= AmmoRequired;
	OutRemainingLoadedAmmo = ActiveState->LoadedAmmo;
	PushReplicatedLoadoutFromLocalState();
	return true;
}

bool UMTPSFWeaponComponent::ReloadActiveWeapon(int32& OutNewLoadedAmmo, int32& OutNewReserveAmmo)
{
	EnsureRuntimeInitialized();

	OutNewLoadedAmmo = 0;
	OutNewReserveAmmo = 0;

	if (AActor* OwnerActor = GetOwner(); OwnerActor && !OwnerActor->HasAuthority())
	{
		return false;
	}

	FMTPSFWeaponSlotState* ActiveState = WeaponSlots.Find(ActiveSlot);
	if (!ActiveState || ActiveState->WeaponId.IsNone())
	{
		return false;
	}

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(ActiveState->WeaponId, Config))
	{
		return false;
	}

	const int32 MagSize = FMath::Max(0, Config.MagazineSize);
	const int32 Missing = FMath::Max(0, MagSize - ActiveState->LoadedAmmo);
	if (Missing <= 0 || ActiveState->ReserveAmmo <= 0)
	{
		OutNewLoadedAmmo = ActiveState->LoadedAmmo;
		OutNewReserveAmmo = ActiveState->ReserveAmmo;
		return false;
	}

	const int32 TransferAmmo = FMath::Min(Missing, ActiveState->ReserveAmmo);
	ActiveState->LoadedAmmo += TransferAmmo;
	ActiveState->ReserveAmmo -= TransferAmmo;

	OutNewLoadedAmmo = ActiveState->LoadedAmmo;
	OutNewReserveAmmo = ActiveState->ReserveAmmo;
	PushReplicatedLoadoutFromLocalState();
	return true;
}

AMTPSFWeaponBase* UMTPSFWeaponComponent::GetWeaponActorForSlot(const EMTPSFWeaponSlot Slot) const
{
	if (TObjectPtr<AMTPSFWeaponBase> const* FoundActor = WeaponActorBySlot.Find(Slot))
	{
		return FoundActor->Get();
	}

	return nullptr;
}

bool UMTPSFWeaponComponent::PreloadWeaponDataAssetsAsync(const FName WeaponId)
{
	EnsureRuntimeInitialized();

	FMTPSFWeaponConfigRow Config;
	if (!TryGetWeaponConfig(WeaponId, Config))
	{
		return false;
	}

	if (!CachedAssetLoader && GetOwner())
	{
		CachedAssetLoader = GetOwner()->FindComponentByClass<UMTPSFAssetLoaderComponent>();
	}

	if (!CachedAssetLoader)
	{
		return false;
	}

	bool bRequestedAny = false;

	if (!Config.BehaviorConfig.IsNull())
	{
		bRequestedAny |= CachedAssetLoader->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(Config.BehaviorConfig.ToSoftObjectPath()), true);
	}

	if (!Config.AnimationSet.IsNull())
	{
		bRequestedAny |= CachedAssetLoader->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(Config.AnimationSet.ToSoftObjectPath()), true);
	}

	if (!Config.EffectsConfig.IsNull())
	{
		bRequestedAny |= CachedAssetLoader->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(Config.EffectsConfig.ToSoftObjectPath()), true);
	}

	if (!Config.AttachmentSet.IsNull())
	{
		bRequestedAny |= CachedAssetLoader->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(Config.AttachmentSet.ToSoftObjectPath()), true);
	}

	return bRequestedAny;
}
