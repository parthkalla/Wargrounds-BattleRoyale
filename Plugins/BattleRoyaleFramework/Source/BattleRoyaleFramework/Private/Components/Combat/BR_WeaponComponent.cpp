#include "Components/Combat/BR_WeaponComponent.h"
#include "Components/Combat/BR_AmmoComponent.h"
#include "Components/Combat/BR_FireComponent.h"
#include "Data/DA_BR_WeaponStats.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UBR_WeaponComponent::UBR_WeaponComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	EquippedWeapons.SetNum(4);
}

void UBR_WeaponComponent::EquipWeapon(UDA_BR_WeaponStats* Stats, EBR_WeaponSlot Slot)
{
	if (!IsServer() || !Stats || Slot == EBR_WeaponSlot::None)
	{
		return;
	}
	const int32 Index = static_cast<int32>(Slot);
	if (EquippedWeapons.IsValidIndex(Index))
	{
		EquippedWeapons[Index] = Stats;
		ActiveSlot = Slot;
		if (UBR_AmmoComponent* Ammo = GetOwner()->FindComponentByClass<UBR_AmmoComponent>())
		{
			Ammo->SetMagazine(Slot, Stats->MagazineSize);
		}
	}
}

void UBR_WeaponComponent::StartFire()
{
	if (IsServer())
	{
		ServerStartFire_Implementation();
	}
	else if (IsLocallyControlled())
	{
		ServerStartFire();
	}
}

void UBR_WeaponComponent::StopFire()
{
	if (IsServer())
	{
		ServerStopFire_Implementation();
	}
	else if (IsLocallyControlled())
	{
		ServerStopFire();
	}
}

void UBR_WeaponComponent::StartReload()
{
	if (IsServer())
	{
		ServerStartReload_Implementation();
	}
	else if (IsLocallyControlled())
	{
		ServerStartReload();
	}
}

void UBR_WeaponComponent::ServerStartFire_Implementation()
{
	if (bIsReloading || !GetActiveWeapon())
	{
		return;
	}
	bIsFiring = true;
	if (UBR_FireComponent* Fire = GetOwner()->FindComponentByClass<UBR_FireComponent>())
	{
		Fire->BeginFire(ActiveSlot, GetActiveWeapon());
	}
}

bool UBR_WeaponComponent::ServerStartFire_Validate() { return true; }

void UBR_WeaponComponent::ServerStopFire_Implementation()
{
	bIsFiring = false;
	if (UBR_FireComponent* Fire = GetOwner()->FindComponentByClass<UBR_FireComponent>())
	{
		Fire->EndFire();
	}
}

bool UBR_WeaponComponent::ServerStopFire_Validate() { return true; }

void UBR_WeaponComponent::ServerStartReload_Implementation()
{
	UDA_BR_WeaponStats* Stats = GetActiveWeapon();
	if (!Stats || bIsReloading)
	{
		return;
	}
	bIsReloading = true;
	if (UWorld* World = GetWorld())
	{
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([this, Stats]()
		{
			if (UBR_AmmoComponent* Ammo = GetOwner()->FindComponentByClass<UBR_AmmoComponent>())
			{
				Ammo->SetMagazine(ActiveSlot, Stats->MagazineSize);
			}
			bIsReloading = false;
		}), Stats->ReloadDuration, false);
	}
}

bool UBR_WeaponComponent::ServerStartReload_Validate() { return true; }

UDA_BR_WeaponStats* UBR_WeaponComponent::GetActiveWeapon() const
{
	const int32 Index = static_cast<int32>(ActiveSlot);
	return EquippedWeapons.IsValidIndex(Index) ? EquippedWeapons[Index] : nullptr;
}

void UBR_WeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_WeaponComponent, EquippedWeapons);
	DOREPLIFETIME(UBR_WeaponComponent, ActiveSlot);
	DOREPLIFETIME(UBR_WeaponComponent, bIsFiring);
	DOREPLIFETIME(UBR_WeaponComponent, bIsReloading);
}
