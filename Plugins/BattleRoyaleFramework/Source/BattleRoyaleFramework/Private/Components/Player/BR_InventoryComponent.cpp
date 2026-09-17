#include "Components/Player/BR_InventoryComponent.h"
#include "Actors/BR_LootPickup.h"
#include "Components/Combat/BR_WeaponComponent.h"
#include "Components/Player/BR_PowerComponent.h"
#include "Data/DA_BR_LootItem.h"
#include "Data/DA_BR_WeaponStats.h"
#include "Game/BR_PlayerState.h"

UBR_InventoryComponent::UBR_InventoryComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_InventoryComponent::TryPickup(ALootPickup* Pickup)
{
	if (IsServer())
	{
		ServerRequestPickup_Implementation(Pickup);
	}
	else if (IsLocallyControlled())
	{
		ServerRequestPickup(Pickup);
	}
}

void UBR_InventoryComponent::ServerRequestPickup_Implementation(ALootPickup* Pickup)
{
	if (!Pickup || !Pickup->LootItem)
	{
		return;
	}

	UDA_BR_LootItem* Item = Pickup->LootItem;
	if (!Pickup->TryClaim(GetOwningPawn()))
	{
		return;
	}

	if (Item->LootType == EBR_LootType::Weapon)
	{
		if (UBR_WeaponComponent* Weapon = GetOwner()->FindComponentByClass<UBR_WeaponComponent>())
		{
			if (UDA_BR_WeaponStats* Stats = Item->WeaponStats.LoadSynchronous())
			{
				Weapon->EquipWeapon(Stats, Stats->PreferredSlot);
			}
		}
	}
	else if (Item->LootType == EBR_LootType::Power)
	{
		if (UBR_PowerComponent* Power = GetOwner()->FindComponentByClass<UBR_PowerComponent>())
		{
			Power->GrantPower(Item->PowerType);
		}
		if (ABR_PlayerState* PS = Cast<ABR_PlayerState>(GetOwningPlayerState()))
		{
			PS->EquippedPower = Item->PowerType;
		}
	}

	ClientNotifyPickup(Item);
}

bool UBR_InventoryComponent::ServerRequestPickup_Validate(ALootPickup* Pickup)
{
	return true;
}

void UBR_InventoryComponent::ClientNotifyPickup_Implementation(UDA_BR_LootItem* Item)
{
}
