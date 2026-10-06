#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_ArsenalComponent.generated.h"

class ABR_WeaponPickup;
class UAnimMontage;
class ABR_VehicleBase;
class ABR_Car;
class USkeletalMeshComponent;
class UStaticMeshComponent;
struct FBR_GunSpec;
enum class EBR_AttachSlot : uint8;

USTRUCT(BlueprintType)
struct FBR_GunSlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	int32 Gun = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	int32 Mag = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	int32 Reserve = 0;

	/** Explicit per-gun attachment loadout. INDEX_NONE means the slot is empty. */
	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Arsenal|Attachments")
	int32 SightAttachment = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Arsenal|Attachments")
	int32 MuzzleAttachment = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Arsenal|Attachments")
	int32 GripAttachment = INDEX_NONE;

	bool IsEmpty() const { return Gun == INDEX_NONE; }
};

/**
 * Guns carried by a player: two primary slots and a pistol slot. Handles input, hitscan firing,
 * reloads, aiming (camera + strafe locomotion), the held weapon mesh, pickups and drops.
 */
UCLASS(ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_ArsenalComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_ArsenalComponent(const FObjectInitializer& ObjectInitializer);
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 NumSlots = 3;
	static constexpr int32 PistolSlot = 2;

	bool IsArmed() const;
	/** Armed and free to use the gun (not swimming, skydiving or in a vehicle). */
	bool CanUseWeapon() const;
	const FBR_GunSpec* GetActiveSpec() const;
	const FBR_GunSlot& GetSlot(int32 Index) const { return Slots[Index]; }
	int32 GetActiveSlot() const { return ActiveSlot; }
	bool IsAiming() const { return bAiming && CanUseWeapon(); }
	bool IsReloading() const { return bReloading; }
	/** 0..1 progress of the running reload on this machine. */
	float GetReloadProgress() const;
	float GetSpreadDegrees() const { return CurrentSpread; }
	float GetAdsAlpha() const { return AdsAlpha; }
	float GetTimeSinceHit() const;
	bool WasLastHitKill() const { return bLastHitKill; }
	ABR_WeaponPickup* GetFocusedPickup() const { return FocusedPickup.Get(); }
	/** Local preference: aim down the iron sights (true) or over the shoulder (false). Toggled with V. */
	bool UsesIronSights() const { return bIronSightMode; }
	float GetIronAlpha() const { return IronAlpha; }
	/** Called from the owner's CalcCamera: moves the view onto the sight line while iron-sight aiming. */
	void ModifyView(struct FMinimalViewInfo& View) const;
	void DebugSetIronSights(bool bIron) { bIronSightMode = bIron; }
	/** Keeps the body facing the camera (e.g. while a throwable is out). */
	void SetForceFaceCamera(bool bFace) { bForceFaceCamera = bFace; }
	/** Item index of the attachment fitted to the held gun, or INDEX_NONE. Carried attachments fit automatically. */
	int32 GetFittedAttachment(EBR_AttachSlot Slot) const;
	int32 GetFittedAttachmentForSlot(int32 GunSlot, EBR_AttachSlot Slot) const;
	void RequestAttachFromInventory(int32 GunSlot, int32 Item, EBR_AttachSlot Slot);
	void RequestDetachAttachment(int32 GunSlot, EBR_AttachSlot Slot);
	/** Reticle to draw while looking down the sights: 0 iron sights, 1 holographic, 2 magnified scope. */
	int32 GetOpticReticle() const;

	/** Server: adds a gun, replacing (and dropping) the active primary when both are full. */
	void GiveGun(int32 GunIndex, int32 Mag = -1, int32 Reserve = -1, bool bEquip = true);

	void RequestPickup(ABR_WeaponPickup* Pickup);
	/** -1 holsters. */
	void RequestEquip(int32 Slot);
	void RequestReload();
	void RequestDrop();
	void RequestDropSlot(int32 Slot);
	/** Server: drops every carried gun around the owner (death). */
	void DropEverything();

	/** Scripted captures: hold the trigger / aim without input. */
	void DebugSetTrigger(int32 Mode) { DebugTrigger = Mode; }
	void DebugSetAim(int32 Mode) { DebugAim = Mode; }

	UPROPERTY(ReplicatedUsing = OnRep_Loadout, BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	TArray<FBR_GunSlot> Slots;

	UPROPERTY(ReplicatedUsing = OnRep_Loadout, BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	int32 ActiveSlot = INDEX_NONE;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	bool bAiming = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Arsenal")
	bool bReloading = false;

protected:
	UFUNCTION()
	void OnRep_Loadout();

	UFUNCTION(Server, Reliable)
	void ServerPickup(ABR_WeaponPickup* Pickup);

	UFUNCTION(Server, Reliable)
	void ServerEquip(int32 Slot);

	UFUNCTION(Server, Reliable)
	void ServerReload();

	UFUNCTION(Server, Reliable)
	void ServerDrop();

	UFUNCTION(Server, Reliable)
	void ServerDropSlot(int32 Slot);

	UFUNCTION(Server, Reliable)
	void ServerAttachFromInventory(int32 GunSlot, int32 Item, uint8 AttachSlot);

	UFUNCTION(Server, Reliable)
	void ServerDetachAttachment(int32 GunSlot, uint8 AttachSlot);

	UFUNCTION(Server, Reliable)
	void ServerUseVehicle(ABR_VehicleBase* Vehicle);

	UFUNCTION(Server, Reliable)
	void ServerUseCar(ABR_Car* Car);

	UFUNCTION(Server, Unreliable)
	void ServerSetAiming(bool bNewAiming);

	UFUNCTION(Server, Reliable)
	void ServerFire(FVector_NetQuantize Start, FVector_NetQuantizeNormal Dir, int32 Seed, float Spread);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShot(FVector_NetQuantize Muzzle, FVector_NetQuantize End, bool bHitPawn, FVector_NetQuantizeNormal Normal, bool bTracer);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastReload(float Duration);

	UFUNCTION(Client, Unreliable)
	void ClientHitConfirm(bool bKill);

private:
	void TickLocalInput(float DeltaTime);
	/** Pawns without a player controller (bots) drive aim and trigger through DebugAim / DebugTrigger. */
	void TickBotInput();
	void TryFire();
	void UpdateFocus();
	void UpdateWeaponMesh(float DeltaTime);
	void UpdateCamera(float DeltaTime);
	void UpdateMovementAndAnim(float DeltaTime);
	void RefreshWeaponMesh();
	void UpdateHolsters();
	/** Server: puts rounds into the backpack (overflow drops at the feet); returns the new reserve for the slot. */
	int32 StashAmmo(const FBR_GunSpec& Spec, int32 Rounds, int32 LegacyReserve);
	bool ComputeSightView(FVector& OutLocation) const;
	void UpdateAttachments();
	/** Recoil multiplier from the fitted muzzle and grip. */
	float AttachmentRecoilScale() const;
	void PlayUpperBody(const TCHAR* RifleAnim, const TCHAR* PistolAnim, float Duration);
	void PlayUpperBodyFor(const FBR_GunSpec* Spec, const TCHAR* RifleAnim, const TCHAR* PistolAnim, float Duration, bool bReverse);
	void PlayShotFX(const FVector& Muzzle, const FVector& End, bool bHitPawn, const FVector& Normal, bool bTracer);
	void FinishReload();
	void DropSlotAt(int32 Slot, const FVector& Location);
	void TraceShot(const FVector& Start, const FVector& Dir, float Range, FHitResult& OutHit, FVector& OutEnd) const;
	FVector GetMuzzleLocation() const;
	class ACharacter* GetCharacter() const;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> AttachMeshes;
	int32 AttachShown[3] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
	int32 AttachShownGun = INDEX_NONE;
	uint32 ItemTuneVersion = 0;
	/** Local preference when both optics are carried (toggled with B). */
	bool bPreferMagnified = false;
	bool bScopeHidden = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> HolsterMeshes;
	int32 HolsterGun[NumSlots] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
	int32 HolsterBagLevel = 0;

	bool bIronSightMode = true;
	float IronAlpha = 0.f;
	bool bHeadHidden = false;

	int32 MeshGun = INDEX_NONE;
	/** Gun still in the hand while its holster animation plays. */
	int32 HolsterOutGun = INDEX_NONE;
	double HolsterOutEnd = 0.0;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> HolsterMontage;
	/** The drawn gun appears in the hand a moment into the equip animation. */
	double RevealTime = 0.0;
	FTransform GripRelative = FTransform::Identity;
	bool bGripRelativeValid = false;

	TWeakObjectPtr<ABR_WeaponPickup> FocusedPickup;
	float FocusTimer = 0.f;

	double NextFireTime = 0.0;
	double LastFireTime = -100.0;
	double EquipEndTime = 0.0;
	double ReloadEndTime = 0.0;
	double BoltEndTime = 0.0;
	double LastHitTime = -100.0;
	bool bLastHitKill = false;
	bool bFiredThisPress = false;
	bool bLocalAimWanted = false;
	float CurrentSpread = 2.f;
	float AdsAlpha = 0.f;
	float ArmedCameraAlpha = 0.f;

	bool bCameraCached = false;
	float DefaultFov = 90.f;
	FVector DefaultSocketOffset = FVector::ZeroVector;
	bool bStrafeApplied = false;
	bool bStrafeSide = false;
	bool bBackpedal = false;
	bool bForceFaceCamera = false;

	int32 DebugTrigger = -1;
	int32 DebugAim = -1;

	FTimerHandle ReloadTimer;
};
