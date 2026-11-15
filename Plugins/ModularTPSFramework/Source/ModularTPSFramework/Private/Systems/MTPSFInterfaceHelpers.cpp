#include "Systems/MTPSFInterfaceHelpers.h"

#include "Interfaces/MTPSFDamageReceiverInterface.h"
#include "Interfaces/MTPSFInventoryBridgeInterface.h"
#include "Interfaces/MTPSFWeaponInteractionInterface.h"

bool UMTPSFInterfaceHelpers::CanActorEquipWeapon(UObject* Target, const FName WeaponId, const EMTPSFWeaponSlot DesiredSlot)
{
	if (!Target || !Target->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
	{
		return false;
	}

	return IMTPSFWeaponInteractionInterface::Execute_CanEquipWeapon(Target, WeaponId, DesiredSlot);
}

void UMTPSFInterfaceHelpers::NotifyWeaponEquipped(UObject* Target, const FName WeaponId, const EMTPSFWeaponSlot Slot)
{
	if (!Target || !Target->GetClass()->ImplementsInterface(UMTPSFWeaponInteractionInterface::StaticClass()))
	{
		return;
	}

	IMTPSFWeaponInteractionInterface::Execute_OnWeaponEquipped(Target, WeaponId, Slot);
}

float UMTPSFInterfaceHelpers::ApplyWeaponDamage(UObject* Target, const float Damage, const FHitResult& HitInfo, AActor* InstigatorActor, const FName DamageTypeId, bool& bApplied)
{
	bApplied = false;

	if (!Target || !Target->GetClass()->ImplementsInterface(UMTPSFDamageReceiverInterface::StaticClass()))
	{
		return 0.0f;
	}

	if (!IMTPSFDamageReceiverInterface::Execute_CanReceiveWeaponDamage(Target, DamageTypeId))
	{
		return 0.0f;
	}

	bApplied = true;
	return IMTPSFDamageReceiverInterface::Execute_ReceiveWeaponDamage(Target, Damage, HitInfo, InstigatorActor, DamageTypeId);
}

bool UMTPSFInterfaceHelpers::RequestInventoryConsume(UObject* Target, const FName ItemId, const int32 Quantity)
{
	if (!Target || !Target->GetClass()->ImplementsInterface(UMTPSFInventoryBridgeInterface::StaticClass()))
	{
		return false;
	}

	return IMTPSFInventoryBridgeInterface::Execute_RequestConsumeItem(Target, ItemId, Quantity);
}
