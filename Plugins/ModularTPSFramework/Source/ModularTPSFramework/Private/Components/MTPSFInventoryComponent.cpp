#include "Components/MTPSFInventoryComponent.h"

#include "Components/MTPSFWeaponComponent.h"
#include "Data/MTPSFItemConfigRow.h"
#include "Engine/DataTable.h"
#include "Interfaces/MTPSFInventoryBridgeInterface.h"

UMTPSFInventoryComponent::UMTPSFInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMTPSFInventoryComponent::InitializeCoreComponent()
{
	Super::InitializeCoreComponent();
	InitializeInventory(Capacity);

	if (bAutoBindWeaponComponent && !WeaponComponent && GetOwner())
	{
		WeaponComponent = GetOwner()->FindComponentByClass<UMTPSFWeaponComponent>();
	}
}

void UMTPSFInventoryComponent::SetInventoryDependencies(UMTPSFWeaponComponent* InWeaponComponent)
{
	WeaponComponent = InWeaponComponent;
}

void UMTPSFInventoryComponent::InitializeInventory(const int32 InCapacity)
{
	Capacity = FMath::Max(1, InCapacity);
	Slots.SetNum(Capacity);

	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		Slots[i].SlotIndex = i;
		Slots[i].bLocked = false;
		NormalizeSlotStack(Slots[i]);
	}
}

bool UMTPSFInventoryComponent::ResolveItemConfig(const FName ItemId, FMTPSFItemConfigRow& OutConfig) const
{
	if (ItemId.IsNone())
	{
		return false;
	}

	UDataTable* ConfigTable = ItemConfigTable.LoadSynchronous();
	if (!ConfigTable)
	{
		return false;
	}

	constexpr TCHAR ContextText[] = TEXT("UMTPSFInventoryComponent::ResolveItemConfig");
	const FMTPSFItemConfigRow* Row = ConfigTable->FindRow<FMTPSFItemConfigRow>(ItemId, ContextText, false);
	if (!Row)
	{
		return false;
	}

	OutConfig = *Row;
	if (OutConfig.ItemId.IsNone())
	{
		OutConfig.ItemId = ItemId;
	}

	return true;
}

bool UMTPSFInventoryComponent::BuildStackFromItemId(const FName ItemId, const int32 Quantity, FMTPSFItemStack& OutStack) const
{
	OutStack = FMTPSFItemStack();
	if (ItemId.IsNone() || Quantity <= 0)
	{
		return false;
	}

	FMTPSFItemConfigRow Config;
	if (ResolveItemConfig(ItemId, Config))
	{
		OutStack.ItemId = Config.ItemId;
		OutStack.ItemType = Config.ItemType;
		OutStack.Quantity = Quantity;
		OutStack.MaxStackSize = FMath::Max(1, Config.bStackable ? Config.MaxStackSize : 1);
		OutStack.ItemTags = Config.ItemTags;
		return true;
	}

	OutStack.ItemId = ItemId;
	OutStack.ItemType = EMTPSFItemType::Generic;
	OutStack.Quantity = Quantity;
	OutStack.MaxStackSize = 1;
	return ItemConfigTable.IsNull();
}

bool UMTPSFInventoryComponent::TryFindCompatibleStackSlot(const FMTPSFItemStack& Stack, int32& OutSlotIndex) const
{
	OutSlotIndex = INDEX_NONE;

	for (const FMTPSFInventorySlot& Slot : Slots)
	{
		if (Slot.bLocked || Slot.Stack.ItemId != Stack.ItemId || Slot.Stack.Quantity <= 0)
		{
			continue;
		}

		const int32 Room = FMath::Max(0, Slot.Stack.MaxStackSize - Slot.Stack.Quantity);
		if (Room <= 0)
		{
			continue;
		}

		OutSlotIndex = Slot.SlotIndex;
		return true;
	}

	return false;
}

bool UMTPSFInventoryComponent::TryFindFirstEmptySlot(int32& OutSlotIndex) const
{
	OutSlotIndex = INDEX_NONE;

	for (const FMTPSFInventorySlot& Slot : Slots)
	{
		if (Slot.bLocked || Slot.Stack.Quantity > 0)
		{
			continue;
		}

		OutSlotIndex = Slot.SlotIndex;
		return true;
	}

	return false;
}

bool UMTPSFInventoryComponent::IsSlotValidForWrite(const int32 SlotIndex) const
{
	return Slots.IsValidIndex(SlotIndex) && !Slots[SlotIndex].bLocked;
}

void UMTPSFInventoryComponent::NormalizeSlotStack(FMTPSFInventorySlot& Slot) const
{
	if (Slot.Stack.Quantity <= 0 || Slot.Stack.ItemId.IsNone())
	{
		Slot.Stack = FMTPSFItemStack();
		return;
	}

	Slot.Stack.MaxStackSize = FMath::Max(1, Slot.Stack.MaxStackSize);
	Slot.Stack.Quantity = FMath::Clamp(Slot.Stack.Quantity, 0, Slot.Stack.MaxStackSize);
}

void UMTPSFInventoryComponent::NotifySlotChanged(const int32 SlotIndex)
{
	if (!Slots.IsValidIndex(SlotIndex))
	{
		return;
	}

	OnInventorySlotUpdated.Broadcast(SlotIndex, Slots[SlotIndex].Stack);

	for (int32 Index = BridgeTargets.Num() - 1; Index >= 0; --Index)
	{
		UObject* Target = BridgeTargets[Index].Get();
		if (!Target)
		{
			BridgeTargets.RemoveAtSwap(Index);
			continue;
		}

		if (Target->GetClass()->ImplementsInterface(UMTPSFInventoryBridgeInterface::StaticClass()))
		{
			IMTPSFInventoryBridgeInterface::Execute_OnInventorySlotChanged(Target, SlotIndex, Slots[SlotIndex].Stack);
		}
	}
}

void UMTPSFInventoryComponent::NotifyInventoryChanged()
{
	OnInventoryChanged.Broadcast();
	BP_OnInventoryChanged();
}

bool UMTPSFInventoryComponent::CanAcceptStack(const FMTPSFItemStack& Stack) const
{
	if (Stack.ItemId.IsNone() || Stack.Quantity <= 0 || Stack.MaxStackSize <= 0)
	{
		return false;
	}

	for (const TWeakObjectPtr<UObject>& WeakTarget : BridgeTargets)
	{
		UObject* Target = WeakTarget.Get();
		if (!Target || !Target->GetClass()->ImplementsInterface(UMTPSFInventoryBridgeInterface::StaticClass()))
		{
			continue;
		}

		if (!IMTPSFInventoryBridgeInterface::Execute_CanAcceptItem(Target, Stack))
		{
			return false;
		}
	}

	return true;
}

void UMTPSFInventoryComponent::TryAutoAssignWeaponItem(const FMTPSFItemStack& Stack)
{
	if (!bAutoAssignWeaponItems || Stack.ItemId.IsNone())
	{
		return;
	}

	if (!WeaponComponent && bAutoBindWeaponComponent && GetOwner())
	{
		WeaponComponent = GetOwner()->FindComponentByClass<UMTPSFWeaponComponent>();
	}

	if (!WeaponComponent)
	{
		return;
	}

	FMTPSFItemConfigRow Config;
	if (!ResolveItemConfig(Stack.ItemId, Config) || Config.ItemType != EMTPSFItemType::Weapon || Config.LinkedWeaponId.IsNone())
	{
		return;
	}

	if (!WeaponComponent->TryAssignWeaponToSlot(Config.LinkedWeaponId, Config.PreferredWeaponSlot))
	{
		return;
	}

	if (bAutoEquipAddedWeaponItems || Config.bAutoEquipOnAdd)
	{
		WeaponComponent->EquipSlot(Config.PreferredWeaponSlot);
	}
}

bool UMTPSFInventoryComponent::AddItem(const FMTPSFItemStack& InStack, int32& OutRemainingQuantity)
{
	OutRemainingQuantity = InStack.Quantity;
	if (!CanAcceptStack(InStack))
	{
		return false;
	}

	if (Slots.Num() == 0)
	{
		InitializeInventory(Capacity);
	}

	int32 QuantityLeft = InStack.Quantity;
	int32 TotalAdded = 0;

	// Fill existing stacks first.
	while (QuantityLeft > 0)
	{
		int32 StackSlotIndex = INDEX_NONE;
		if (!TryFindCompatibleStackSlot(InStack, StackSlotIndex))
		{
			break;
		}

		FMTPSFInventorySlot& Slot = Slots[StackSlotIndex];
		const int32 Room = FMath::Max(0, Slot.Stack.MaxStackSize - Slot.Stack.Quantity);
		if (Room <= 0)
		{
			break;
		}

		const int32 Added = FMath::Min(Room, QuantityLeft);
		Slot.Stack.Quantity += Added;
		QuantityLeft -= Added;
		TotalAdded += Added;
		NormalizeSlotStack(Slot);
		NotifySlotChanged(StackSlotIndex);
	}

	// Then consume empty slots.
	while (QuantityLeft > 0)
	{
		int32 EmptySlotIndex = INDEX_NONE;
		if (!TryFindFirstEmptySlot(EmptySlotIndex))
		{
			break;
		}

		FMTPSFInventorySlot& Slot = Slots[EmptySlotIndex];
		Slot.Stack = InStack;
		Slot.Stack.Quantity = FMath::Min(Slot.Stack.MaxStackSize, QuantityLeft);
		QuantityLeft -= Slot.Stack.Quantity;
		TotalAdded += Slot.Stack.Quantity;
		NormalizeSlotStack(Slot);
		NotifySlotChanged(EmptySlotIndex);
	}

	OutRemainingQuantity = QuantityLeft;
	if (TotalAdded <= 0)
	{
		return false;
	}

	OnInventoryItemAdded.Broadcast(InStack.ItemId, TotalAdded);
	NotifyInventoryChanged();

	FMTPSFItemStack AddedStack = InStack;
	AddedStack.Quantity = TotalAdded;
	TryAutoAssignWeaponItem(AddedStack);
	return QuantityLeft == 0;
}

bool UMTPSFInventoryComponent::AddItemById(const FName ItemId, const int32 Quantity, int32& OutRemainingQuantity)
{
	FMTPSFItemStack Stack;
	if (!BuildStackFromItemId(ItemId, Quantity, Stack))
	{
		OutRemainingQuantity = Quantity;
		return false;
	}

	return AddItem(Stack, OutRemainingQuantity);
}

bool UMTPSFInventoryComponent::RemoveItemFromSlot(const int32 SlotIndex, const int32 QuantityToRemove)
{
	if (!IsSlotValidForWrite(SlotIndex) || QuantityToRemove <= 0)
	{
		return false;
	}

	FMTPSFInventorySlot& Slot = Slots[SlotIndex];
	if (Slot.Stack.Quantity <= 0 || Slot.Stack.ItemId.IsNone())
	{
		return false;
	}

	const FName ItemId = Slot.Stack.ItemId;
	const int32 Removed = FMath::Min(QuantityToRemove, Slot.Stack.Quantity);
	Slot.Stack.Quantity -= Removed;
	NormalizeSlotStack(Slot);
	NotifySlotChanged(SlotIndex);
	OnInventoryItemRemoved.Broadcast(ItemId, Removed);
	NotifyInventoryChanged();
	return Removed == QuantityToRemove;
}

bool UMTPSFInventoryComponent::RemoveItemById(const FName ItemId, const int32 QuantityToRemove)
{
	if (ItemId.IsNone() || QuantityToRemove <= 0)
	{
		return false;
	}

	int32 Remaining = QuantityToRemove;
	int32 RemovedTotal = 0;

	for (FMTPSFInventorySlot& Slot : Slots)
	{
		if (Slot.bLocked || Slot.Stack.ItemId != ItemId || Slot.Stack.Quantity <= 0)
		{
			continue;
		}

		const int32 Removed = FMath::Min(Slot.Stack.Quantity, Remaining);
		Slot.Stack.Quantity -= Removed;
		Remaining -= Removed;
		RemovedTotal += Removed;
		NormalizeSlotStack(Slot);
		NotifySlotChanged(Slot.SlotIndex);

		if (Remaining <= 0)
		{
			break;
		}
	}

	if (RemovedTotal > 0)
	{
		OnInventoryItemRemoved.Broadcast(ItemId, RemovedTotal);
		NotifyInventoryChanged();
	}

	return RemovedTotal >= QuantityToRemove;
}

bool UMTPSFInventoryComponent::MoveItem(const int32 FromSlot, const int32 ToSlot)
{
	if (!IsSlotValidForWrite(FromSlot) || !IsSlotValidForWrite(ToSlot) || FromSlot == ToSlot)
	{
		return false;
	}

	FMTPSFInventorySlot& Source = Slots[FromSlot];
	FMTPSFInventorySlot& Target = Slots[ToSlot];

	if (Source.Stack.Quantity <= 0)
	{
		return false;
	}

	// Auto-merge if possible, otherwise swap.
	if (Target.Stack.ItemId == Source.Stack.ItemId && Target.Stack.Quantity > 0 && Target.Stack.MaxStackSize == Source.Stack.MaxStackSize)
	{
		const int32 Room = FMath::Max(0, Target.Stack.MaxStackSize - Target.Stack.Quantity);
		if (Room > 0)
		{
			const int32 Transfer = FMath::Min(Room, Source.Stack.Quantity);
			Target.Stack.Quantity += Transfer;
			Source.Stack.Quantity -= Transfer;
			NormalizeSlotStack(Target);
			NormalizeSlotStack(Source);
			NotifySlotChanged(FromSlot);
			NotifySlotChanged(ToSlot);
			NotifyInventoryChanged();
			return true;
		}
	}

	Swap(Source.Stack, Target.Stack);
	NormalizeSlotStack(Source);
	NormalizeSlotStack(Target);
	NotifySlotChanged(FromSlot);
	NotifySlotChanged(ToSlot);
	NotifyInventoryChanged();
	return true;
}

bool UMTPSFInventoryComponent::SplitStack(const int32 SourceSlotIndex, const int32 TargetSlotIndex, const int32 QuantityToSplit)
{
	if (!IsSlotValidForWrite(SourceSlotIndex) || !IsSlotValidForWrite(TargetSlotIndex) || SourceSlotIndex == TargetSlotIndex || QuantityToSplit <= 0)
	{
		return false;
	}

	FMTPSFInventorySlot& Source = Slots[SourceSlotIndex];
	FMTPSFInventorySlot& Target = Slots[TargetSlotIndex];

	if (Source.Stack.Quantity <= QuantityToSplit || Source.Stack.ItemId.IsNone())
	{
		return false;
	}

	if (Target.Stack.Quantity > 0)
	{
		if (Target.Stack.ItemId != Source.Stack.ItemId || Target.Stack.MaxStackSize != Source.Stack.MaxStackSize)
		{
			return false;
		}

		const int32 Room = FMath::Max(0, Target.Stack.MaxStackSize - Target.Stack.Quantity);
		if (Room <= 0)
		{
			return false;
		}

		const int32 Transfer = FMath::Min(Room, QuantityToSplit);
		Target.Stack.Quantity += Transfer;
		Source.Stack.Quantity -= Transfer;
	}
	else
	{
		Target.Stack = Source.Stack;
		Target.Stack.Quantity = QuantityToSplit;
		Source.Stack.Quantity -= QuantityToSplit;
	}

	NormalizeSlotStack(Source);
	NormalizeSlotStack(Target);
	NotifySlotChanged(SourceSlotIndex);
	NotifySlotChanged(TargetSlotIndex);
	NotifyInventoryChanged();
	return true;
}

bool UMTPSFInventoryComponent::MergeStacks(const int32 SourceSlotIndex, const int32 TargetSlotIndex)
{
	if (!IsSlotValidForWrite(SourceSlotIndex) || !IsSlotValidForWrite(TargetSlotIndex) || SourceSlotIndex == TargetSlotIndex)
	{
		return false;
	}

	FMTPSFInventorySlot& Source = Slots[SourceSlotIndex];
	FMTPSFInventorySlot& Target = Slots[TargetSlotIndex];

	if (Source.Stack.Quantity <= 0 || Target.Stack.Quantity <= 0 || Source.Stack.ItemId.IsNone() || Target.Stack.ItemId.IsNone())
	{
		return false;
	}

	if (Source.Stack.ItemId != Target.Stack.ItemId || Source.Stack.MaxStackSize != Target.Stack.MaxStackSize)
	{
		return false;
	}

	const int32 Room = FMath::Max(0, Target.Stack.MaxStackSize - Target.Stack.Quantity);
	if (Room <= 0)
	{
		return false;
	}

	const int32 Transfer = FMath::Min(Room, Source.Stack.Quantity);
	Target.Stack.Quantity += Transfer;
	Source.Stack.Quantity -= Transfer;
	NormalizeSlotStack(Source);
	NormalizeSlotStack(Target);

	NotifySlotChanged(SourceSlotIndex);
	NotifySlotChanged(TargetSlotIndex);
	NotifyInventoryChanged();
	return true;
}

bool UMTPSFInventoryComponent::ConsumeItem(const FName ItemId, const int32 Quantity)
{
	const bool bRemoved = RemoveItemById(ItemId, Quantity);
	if (bRemoved)
	{
		OnInventoryItemConsumed.Broadcast(ItemId, Quantity);
		BP_OnItemConsumed(ItemId, Quantity);
	}

	return bRemoved;
}

bool UMTPSFInventoryComponent::GetSlot(const int32 SlotIndex, FMTPSFInventorySlot& OutSlot) const
{
	if (!Slots.IsValidIndex(SlotIndex))
	{
		return false;
	}

	OutSlot = Slots[SlotIndex];
	return true;
}

int32 UMTPSFInventoryComponent::GetItemCount(const FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return 0;
	}

	int32 Total = 0;
	for (const FMTPSFInventorySlot& Slot : Slots)
	{
		if (Slot.Stack.ItemId == ItemId && Slot.Stack.Quantity > 0)
		{
			Total += Slot.Stack.Quantity;
		}
	}

	return Total;
}

bool UMTPSFInventoryComponent::HasAtLeast(const FName ItemId, const int32 Quantity) const
{
	return Quantity > 0 && GetItemCount(ItemId) >= Quantity;
}

int32 UMTPSFInventoryComponent::GetFirstFreeSlotIndex() const
{
	int32 Index = INDEX_NONE;
	TryFindFirstEmptySlot(Index);
	return Index;
}

bool UMTPSFInventoryComponent::SetSlotLocked(const int32 SlotIndex, const bool bLocked)
{
	if (!Slots.IsValidIndex(SlotIndex))
	{
		return false;
	}

	Slots[SlotIndex].bLocked = bLocked;
	return true;
}

void UMTPSFInventoryComponent::ClearInventory()
{
	for (FMTPSFInventorySlot& Slot : Slots)
	{
		if (Slot.bLocked)
		{
			continue;
		}

		Slot.Stack = FMTPSFItemStack();
		NotifySlotChanged(Slot.SlotIndex);
	}

	NotifyInventoryChanged();
}

bool UMTPSFInventoryComponent::RegisterBridgeTarget(UObject* Target)
{
	if (!Target || !Target->GetClass()->ImplementsInterface(UMTPSFInventoryBridgeInterface::StaticClass()))
	{
		return false;
	}

	for (const TWeakObjectPtr<UObject>& ExistingTarget : BridgeTargets)
	{
		if (ExistingTarget.Get() == Target)
		{
			return true;
		}
	}

	BridgeTargets.Add(Target);
	return true;
}

void UMTPSFInventoryComponent::UnregisterBridgeTarget(UObject* Target)
{
	if (!Target)
	{
		return;
	}

	BridgeTargets.RemoveAll([Target](const TWeakObjectPtr<UObject>& Candidate)
	{
		return Candidate.Get() == Target;
	});
}

bool UMTPSFInventoryComponent::TryAssignWeaponItemToWeaponComponent(const int32 SlotIndex, const EMTPSFWeaponSlot TargetWeaponSlot)
{
	if (!Slots.IsValidIndex(SlotIndex) || !WeaponComponent)
	{
		return false;
	}

	const FMTPSFInventorySlot& InventorySlot = Slots[SlotIndex];
	if (InventorySlot.Stack.Quantity <= 0 || InventorySlot.Stack.ItemId.IsNone())
	{
		return false;
	}

	FMTPSFItemConfigRow Config;
	if (!ResolveItemConfig(InventorySlot.Stack.ItemId, Config))
	{
		return false;
	}

	if (Config.ItemType != EMTPSFItemType::Weapon || Config.LinkedWeaponId.IsNone())
	{
		return false;
	}

	return WeaponComponent->TryAssignWeaponToSlot(Config.LinkedWeaponId, TargetWeaponSlot);
}

int32 UMTPSFInventoryComponent::TryAssignAllWeaponItemsToWeaponComponent()
{
	if (!WeaponComponent)
	{
		return 0;
	}

	int32 AssignedCount = 0;
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		const FMTPSFInventorySlot& InventorySlot = Slots[SlotIndex];
		if (InventorySlot.Stack.Quantity <= 0 || InventorySlot.Stack.ItemId.IsNone())
		{
			continue;
		}

		FMTPSFItemConfigRow Config;
		if (!ResolveItemConfig(InventorySlot.Stack.ItemId, Config))
		{
			continue;
		}

		if (Config.ItemType == EMTPSFItemType::Weapon && !Config.LinkedWeaponId.IsNone())
		{
			if (WeaponComponent->TryAssignWeaponToSlot(Config.LinkedWeaponId, Config.PreferredWeaponSlot))
			{
				++AssignedCount;
			}
		}
	}

	return AssignedCount;
}
