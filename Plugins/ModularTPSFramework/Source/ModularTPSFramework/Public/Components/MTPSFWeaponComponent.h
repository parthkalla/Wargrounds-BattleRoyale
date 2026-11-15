#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSFCoreComponentBase.h"
#include "Data/MTPSFTypes.h"
#include "Net/UnrealNetwork.h"
#include "MTPSFWeaponComponent.generated.h"

class AMTPSFWeaponBase;
class UDA_WeaponAnimationSet;
class UDA_WeaponBehaviorConfig;
class UDA_WeaponEffectsConfig;
class UDataTable;
class UMTPSFAssetLoaderComponent;
struct FMTPSFWeaponConfigRow;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnWeaponSlotChanged, EMTPSFWeaponSlot, Slot, FName, WeaponId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnActiveWeaponChanged, EMTPSFWeaponSlot, NewActiveSlot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnWeaponEquippedToSlot, EMTPSFWeaponSlot, Slot, FName, WeaponId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnWeaponUnequippedFromSlot, EMTPSFWeaponSlot, Slot, FName, WeaponId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMTPSFOnGroundWeaponPickedUp, FName, WeaponId, EMTPSFWeaponSlot, Slot, AMTPSFWeaponBase*, WeaponActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FMTPSFOnGroundWeaponDropped, FName, WeaponId, EMTPSFWeaponSlot, Slot, AMTPSFWeaponBase*, WeaponActor, FVector, DropLocation);

/** Active weapon or ammo changed — one event for full HUD refresh (weapon id, slot, loaded, reserve, mag size). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(
	FMTPSFOnActiveWeaponAmmoSummaryForHud,
	FName,
	WeaponId,
	EMTPSFWeaponSlot,
	ActiveSlot,
	int32,
	LoadedAmmo,
	int32,
	ReserveAmmo,
	int32,
	MagazineSize);

/** Magazine ammo: loaded count + magazine size from weapon row. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FMTPSFOnActiveWeaponMagazineAmmoForHud,
	int32,
	LoadedAmmo,
	int32,
	MagazineSize,
	FName,
	WeaponId,
	EMTPSFWeaponSlot,
	ActiveSlot);

/** Reserve ammo (pool left for reloads). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMTPSFOnActiveWeaponReserveAmmoForHud, int32, ReserveAmmo, FName, WeaponId, EMTPSFWeaponSlot, ActiveSlot);

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFWeaponComponent : public UMTPSFCoreComponentBase
{
	GENERATED_BODY()

public:
	UMTPSFWeaponComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void InitializeCoreComponent() override;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FMTPSFOnWeaponSlotChanged OnWeaponSlotChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FMTPSFOnActiveWeaponChanged OnActiveWeaponChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FMTPSFOnWeaponEquippedToSlot OnWeaponEquippedToSlot;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FMTPSFOnWeaponUnequippedFromSlot OnWeaponUnequippedFromSlot;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Ground")
	FMTPSFOnGroundWeaponPickedUp OnGroundWeaponPickedUp;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Ground")
	FMTPSFOnGroundWeaponDropped OnGroundWeaponDropped;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|HUD|Ammo")
	FMTPSFOnActiveWeaponAmmoSummaryForHud OnActiveWeaponAmmoSummaryForHud;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|HUD|Ammo")
	FMTPSFOnActiveWeaponMagazineAmmoForHud OnActiveWeaponMagazineAmmoForHud;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|HUD|Ammo")
	FMTPSFOnActiveWeaponReserveAmmoForHud OnActiveWeaponReserveAmmoForHud;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Data")
	TSoftObjectPtr<UDataTable> WeaponConfigTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName EquippedSocketName = TEXT("hand_r_socket");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName PrimaryAHolsterSocket = TEXT("spine_primary_a");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName PrimaryBHolsterSocket = TEXT("spine_primary_b");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName SecondaryHolsterSocket = TEXT("thigh_secondary");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Visual")
	bool bHideStowedWeapons = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|State")
	TMap<EMTPSFWeaponSlot, FMTPSFWeaponSlotState> WeaponSlots;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|State")
	TMap<EMTPSFWeaponSlot, TObjectPtr<AMTPSFWeaponBase>> WeaponActorBySlot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|State")
	EMTPSFWeaponSlot ActiveSlot = EMTPSFWeaponSlot::PrimaryA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|State")
	bool bHasActiveWeapon = false;

	/** Authoritative loadout replicated to all clients (attachments, ammo, active slot). */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ReplicatedLoadout, Category = "Weapon|Net")
	FMTPSFReplicatedWeaponLoadout ReplicatedLoadout;

	UFUNCTION()
	void OnRep_ReplicatedLoadout();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void InitializeDefaultSlots();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool TryAssignWeaponToSlot(FName WeaponId, EMTPSFWeaponSlot TargetSlot);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool TryAssignWeaponToDefaultSlot(FName WeaponId);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool RemoveWeaponFromSlot(EMTPSFWeaponSlot TargetSlot, bool bDestroyActor = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ground")
	bool PickupWeaponFromGround(AMTPSFWeaponBase* GroundWeaponActor, EMTPSFWeaponSlot TargetSlot, bool bAutoEquip = true, bool bReplaceExistingWeaponInSlot = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ground")
	bool PickupWeaponFromGroundDefaultSlot(AMTPSFWeaponBase* GroundWeaponActor, bool bAutoEquip = true, bool bReplaceExistingWeaponInSlot = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ground")
	bool DropWeaponFromSlotToGround(EMTPSFWeaponSlot SlotToDrop, const FTransform& DropTransform, bool bAutoEquipNextWeapon = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ground")
	bool DropActiveWeaponToGround(const FTransform& DropTransform, bool bAutoEquipNextWeapon = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ground")
	bool DropActiveWeaponInFront(float ForwardDistance = 100.0f, float UpOffset = 20.0f, bool bAutoEquipNextWeapon = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool EquipSlot(EMTPSFWeaponSlot NewSlot);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool EquipPrimaryA();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool EquipPrimaryB();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool EquipSecondaryWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool CyclePrimaryWeapons();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool SwitchToNextAvailableWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool UnequipActiveWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool CanAssignWeaponToSlot(FName WeaponId, EMTPSFWeaponSlot TargetSlot) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool GetWeaponStateForSlot(EMTPSFWeaponSlot Slot, FMTPSFWeaponSlotState& OutState) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool GetActiveWeaponState(FMTPSFWeaponSlotState& OutState) const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	AMTPSFWeaponBase* GetWeaponActorForSlot(EMTPSFWeaponSlot Slot) const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	AMTPSFWeaponBase* GetActiveWeaponActor() const { return ActiveWeaponActor; }

	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	bool GetActiveWeaponId(FName& OutWeaponId) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	bool GetActiveWeaponBehaviorConfig(UDA_WeaponBehaviorConfig*& OutBehaviorConfig) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	bool GetActiveWeaponAnimationSet(UDA_WeaponAnimationSet*& OutAnimationSet) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	bool GetActiveWeaponEffectsConfig(UDA_WeaponEffectsConfig*& OutEffectsConfig) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	bool CanConsumeAmmoForActiveWeapon(int32 AmmoRequired) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	bool ConsumeAmmoForActiveWeapon(int32 AmmoRequired, int32& OutRemainingLoadedAmmo);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	bool ReloadActiveWeapon(int32& OutNewLoadedAmmo, int32& OutNewReserveAmmo);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Assets")
	bool PreloadWeaponDataAssetsAsync(FName WeaponId);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void BP_OnPreEquipWeapon(FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void BP_OnPostEquipWeapon(FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void BP_OnPreUnequipWeapon(FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void BP_OnPostUnequipWeapon(FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Ground")
	void BP_OnGroundWeaponPickedUp(FName WeaponId, EMTPSFWeaponSlot Slot, AMTPSFWeaponBase* WeaponActor);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Ground")
	void BP_OnGroundWeaponDropped(FName WeaponId, EMTPSFWeaponSlot Slot, AMTPSFWeaponBase* WeaponActor, FVector DropLocation);

protected:
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_EquipSlot(uint8 SlotByte);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_UnequipActiveWeapon();

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_TryAssignWeaponToSlot(FName WeaponId, uint8 SlotByte);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_RemoveWeaponFromSlot(uint8 SlotByte, bool bDestroyActor);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PickupWeaponFromGround(AMTPSFWeaponBase* GroundWeaponActor, uint8 SlotByte, bool bAutoEquip, bool bReplaceExisting);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_DropWeaponFromSlot(uint8 SlotByte, FVector_NetQuantize Location, FRotator Rotation, bool bAutoEquipNextWeapon);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_CyclePrimaryWeapons();

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SwitchToNextAvailableWeapon();

	void EnsureRuntimeInitialized();
	void PushReplicatedLoadoutFromLocalState();
	void ApplyReplicatedLoadoutToLocalState(bool bEmitEquipEvents);
	void BroadcastActiveWeaponAmmoToHud();
	static EMTPSFWeaponSlot WeaponSlotFromByte(uint8 SlotByte);
	static uint8 WeaponSlotToByte(EMTPSFWeaponSlot Slot);

	bool EquipSlot_Internal(EMTPSFWeaponSlot NewSlot);
	bool UnequipActiveWeapon_Internal();
	bool TryAssignWeaponToSlot_Internal(FName WeaponId, EMTPSFWeaponSlot TargetSlot);
	bool RemoveWeaponFromSlot_Internal(EMTPSFWeaponSlot TargetSlot, bool bDestroyActor);
	bool PickupWeaponFromGround_Internal(AMTPSFWeaponBase* GroundWeaponActor, EMTPSFWeaponSlot TargetSlot, bool bAutoEquip, bool bReplaceExistingWeaponInSlot);
	bool DropWeaponFromSlotToGround_Internal(EMTPSFWeaponSlot SlotToDrop, const FTransform& DropTransform, bool bAutoEquipNextWeapon);
	bool CyclePrimaryWeapons_Internal();
	bool SwitchToNextAvailableWeapon_Internal();

	UPROPERTY(Transient)
	FMTPSFReplicatedWeaponLoadout LastAppliedLoadoutForEvents;

	bool TryGetWeaponConfig(FName WeaponId, FMTPSFWeaponConfigRow& OutConfig) const;
	bool IsConfigCompatibleWithSlot(const FMTPSFWeaponConfigRow& Config, EMTPSFWeaponSlot TargetSlot) const;
	bool EnsureWeaponActorForSlot(EMTPSFWeaponSlot SlotType, const FMTPSFWeaponConfigRow& Config, AMTPSFWeaponBase*& OutWeaponActor);
	bool AttachWeaponActorToSlot(AMTPSFWeaponBase* WeaponActor, EMTPSFWeaponSlot SlotType, bool bEquipNow);
	FName GetSocketForSlot(EMTPSFWeaponSlot SlotType, bool bEquipNow) const;
	void ApplyWeaponConfigToState(const FMTPSFWeaponConfigRow& Config, FMTPSFWeaponSlotState& InOutState) const;
	bool HasWeaponInSlot(EMTPSFWeaponSlot SlotType) const;
	void SetStowedVisibility(AMTPSFWeaponBase* WeaponActor, bool bIsEquipped) const;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Weapon|State")
	TObjectPtr<AMTPSFWeaponBase> ActiveWeaponActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMTPSFAssetLoaderComponent> CachedAssetLoader = nullptr;
};
