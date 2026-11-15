#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_BackpackComponent.generated.h"

class ABR_ItemPickup;
class UStaticMeshComponent;
enum class EBR_ItemKind : uint8;

USTRUCT(BlueprintType)
struct FBR_ItemStack
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	int32 Item = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	int32 Count = 0;
};

/**
 * PUBG-style inventory: weight-limited item stacks (ammo, heals, boosts) plus a worn backpack,
 * helmet and vest. Handles pickups, drops, timed item use, the boost meter and armour absorption.
 */
UCLASS(ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_BackpackComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_BackpackComponent(const FObjectInitializer& ObjectInitializer);
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	float GetCapacity() const;
	float GetWeight() const;
	int32 CountItem(int32 Item) const;
	/** How many units of Item still fit. */
	int32 RoomFor(int32 Item) const;
	/** Equipped level (0 = none). */
	int32 GetLevel(EBR_ItemKind Kind) const;
	/** 0..1 remaining durability of the helmet / vest. */
	float GetDurabilityFraction(EBR_ItemKind Kind) const;
	float GetBoost() const { return Boost; }
	bool IsUsingItem() const { return UsingItem != INDEX_NONE; }
	int32 GetUsingItem() const { return UsingItem; }
	/** 0..1 on this machine. */
	float GetUseProgress() const;
	ABR_ItemPickup* GetFocusedItem() const { return FocusedItem.Get(); }
	float GetFocusDistance() const { return FocusDistance; }

	bool IsInventoryOpen() const { return bInventoryOpen; }
	void SetInventoryOpen(bool bOpen) { bInventoryOpen = bOpen; }

	/** Local requests (routed to the server). */
	void RequestPickup(ABR_ItemPickup* Pickup);
	void RequestUse(int32 Item);
	void RequestDrop(int32 Item, int32 Count);
	void RequestDropEquipment(EBR_ItemKind Kind);
	void RequestCancelUse();

	/** Server: adds up to Count units; returns how many fitted. */
	int32 AddItem(int32 Item, int32 Count);
	/** Server: removes up to Count units; returns how many were removed. */
	int32 RemoveItem(int32 Item, int32 Count);
	/** Server: drops all items and worn equipment (death). */
	void DropEverything();
	/** Server: drops units at the owner's feet. */
	void DropItem(int32 Item, int32 Count);
	/** Server: equips a backpack / helmet / vest, dropping the one it replaces. */
	bool Equip(int32 Item, float Durability = -1.f);
	/** Server: armour soaks part of a hit and loses durability. Returns the damage that gets through. */
	float AbsorbDamage(float Damage, bool bHead);

	UPROPERTY(ReplicatedUsing = OnRep_Items, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	TArray<FBR_ItemStack> Items;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	int32 BackpackLevel = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	int32 HelmetLevel = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Equipment, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	int32 VestLevel = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	float HelmetDurability = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	float VestDurability = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	float Boost = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_UsingItem, BlueprintReadOnly, Category = "BattleRoyale|Backpack")
	int32 UsingItem = INDEX_NONE;

protected:
	UFUNCTION()
	void OnRep_Items();

	UFUNCTION()
	void OnRep_Equipment();

	UFUNCTION()
	void OnRep_UsingItem();

	UFUNCTION(Server, Reliable)
	void ServerPickup(ABR_ItemPickup* Pickup);

	UFUNCTION(Server, Reliable)
	void ServerUse(int32 Item);

	UFUNCTION(Server, Reliable)
	void ServerDrop(int32 Item, int32 Count);

	UFUNCTION(Server, Reliable)
	void ServerDropEquipment(uint8 Kind);

	UFUNCTION(Server, Reliable)
	void ServerCancelUse();

private:
	void UpdateFocus();
	void TickUse(float DeltaTime);
	void TickQuickUse();
	void TickBoost(float DeltaTime);
	void RefreshWornMeshes();
	bool CanUse(int32 Item) const;
	class UBR_DamageReceiverComponent* GetReceiver() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> WornMeshes;
	int32 WornLevels[3] = { 0, 0, 0 };
	/** Offsets and body mesh the worn props were placed for; a change re-places them. */
	FVector4f WornTuneApplied = FVector4f(0.f, 0.f, 0.f, 0.f);
	uint32 WornTuneVersion = 0;
	TWeakObjectPtr<const UObject> WornBodyAsset;

	TWeakObjectPtr<ABR_ItemPickup> FocusedItem;
	float FocusDistance = 1.e9f;
	float FocusTimer = 0.f;
	bool bInventoryOpen = false;

	double UseEndTime = 0.0;
	double LocalUseStart = 0.0;
	float UseDuration = 0.f;
	float BoostHealAccumulator = 0.f;
};
