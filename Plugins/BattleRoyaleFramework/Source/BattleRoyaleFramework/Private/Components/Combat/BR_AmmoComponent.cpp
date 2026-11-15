#include "Components/Combat/BR_AmmoComponent.h"
#include "Net/UnrealNetwork.h"

UBR_AmmoComponent::UBR_AmmoComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MagazineAmmo.SetNum(4);
}

bool UBR_AmmoComponent::ConsumeAmmo(EBR_WeaponSlot Slot, int32 Amount)
{
	if (!IsServer() || Slot == EBR_WeaponSlot::None)
	{
		return false;
	}
	const int32 Index = static_cast<int32>(Slot);
	if (!MagazineAmmo.IsValidIndex(Index) || MagazineAmmo[Index] < Amount)
	{
		return false;
	}
	MagazineAmmo[Index] -= Amount;
	return true;
}

void UBR_AmmoComponent::SetMagazine(EBR_WeaponSlot Slot, int32 Amount)
{
	if (!IsServer() || Slot == EBR_WeaponSlot::None)
	{
		return;
	}
	const int32 Index = static_cast<int32>(Slot);
	if (MagazineAmmo.IsValidIndex(Index))
	{
		MagazineAmmo[Index] = Amount;
	}
}

int32 UBR_AmmoComponent::GetAmmo(EBR_WeaponSlot Slot) const
{
	const int32 Index = static_cast<int32>(Slot);
	return MagazineAmmo.IsValidIndex(Index) ? MagazineAmmo[Index] : 0;
}

void UBR_AmmoComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_AmmoComponent, MagazineAmmo);
}
