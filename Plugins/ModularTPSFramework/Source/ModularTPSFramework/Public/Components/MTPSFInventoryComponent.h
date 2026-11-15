#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSFCoreComponentBase.h"
#include "Data/MTPSFItemConfigRow.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFInventoryComponent.generated.h"

class UDataTable;
class UMTPSFWeaponComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnInventorySlotUpdated, int32, SlotIndex, const FMTPSFItemStack&, NewStack);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnInventoryItemAdded, FName, ItemId, int32, Quantity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnInventoryItemRemoved, FName, ItemId, int32, Quantity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnInventoryItemConsumed, FName, ItemId, int32, Quantity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMTPSFOnInventoryChanged);

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFInventoryComponent : public UMTPSFCoreComponentBase
{
	GENERATED_BODY()

public:
	UMTPSFInventoryComponent();

	virtual void InitializeCoreComponent() override;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FMTPSFOnInventorySlotUpdated OnInventorySlotUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FMTPSFOnInventoryItemAdded OnInventoryItemAdded;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FMTPSFOnInventoryItemRemoved OnInventoryItemRemoved;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FMTPSFOnInventoryItemConsumed OnInventoryItemConsumed;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FMTPSFOnInventoryChanged OnInventoryChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 Capacity = 32;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Data")
	TSoftObjectPtr<UDataTable> ItemConfigTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Integration")
	bool bAutoBindWeaponComponent = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Integration")
	bool bAutoAssignWeaponItems = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Integration")
	bool bAutoEquipAddedWeaponItems = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FMTPSFInventorySlot> Slots;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void InitializeInventory(int32 InCapacity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetInventoryDependencies(UMTPSFWeaponComponent* InWeaponComponent);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(const FMTPSFItemStack& InStack, int32& OutRemainingQuantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItemById(FName ItemId, int32 Quantity, int32& OutRemainingQuantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemById(FName ItemId, int32 QuantityToRemove);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemFromSlot(int32 SlotIndex, int32 QuantityToRemove);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MoveItem(int32 FromSlot, int32 ToSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool SplitStack(int32 SourceSlotIndex, int32 TargetSlotIndex, int32 QuantityToSplit);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MergeStacks(int32 SourceSlotIndex, int32 TargetSlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool ConsumeItem(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool GetSlot(int32 SlotIndex, FMTPSFInventorySlot& OutSlot) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetItemCount(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasAtLeast(FName ItemId, int32 Quantity) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetFirstFreeSlotIndex() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool SetSlotLocked(int32 SlotIndex, bool bLocked);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearInventory();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Bridge")
	bool RegisterBridgeTarget(UObject* Target);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Bridge")
	void UnregisterBridgeTarget(UObject* Target);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Data")
	bool BuildStackFromItemId(FName ItemId, int32 Quantity, FMTPSFItemStack& OutStack) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Data")
	bool ResolveItemConfig(FName ItemId, FMTPSFItemConfigRow& OutConfig) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Weapons")
	bool TryAssignWeaponItemToWeaponComponent(int32 SlotIndex, EMTPSFWeaponSlot TargetWeaponSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Weapons")
	int32 TryAssignAllWeaponItemsToWeaponComponent();

	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void BP_OnItemConsumed(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void BP_OnInventoryChanged();

protected:
	void NotifySlotChanged(int32 SlotIndex);
	void NotifyInventoryChanged();
	bool CanAcceptStack(const FMTPSFItemStack& Stack) const;
	void TryAutoAssignWeaponItem(const FMTPSFItemStack& Stack);
	bool TryFindCompatibleStackSlot(const FMTPSFItemStack& Stack, int32& OutSlotIndex) const;
	bool TryFindFirstEmptySlot(int32& OutSlotIndex) const;
	bool IsSlotValidForWrite(int32 SlotIndex) const;
	void NormalizeSlotStack(FMTPSFInventorySlot& Slot) const;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Inventory|Integration")
	TObjectPtr<UMTPSFWeaponComponent> WeaponComponent = nullptr;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UObject>> BridgeTargets;
};
