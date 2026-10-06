#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "Interfaces/MTPSFDamageReceiverInterface.h"
#include "Interfaces/MTPSFInventoryBridgeInterface.h"
#include "Interfaces/MTPSFWeaponInteractionInterface.h"
#include "MTPSFCharacterExampleBase.generated.h"

class UMTPSFCharacterFrameworkComponent;
class UMTPSFAnimationEffectsComponent;
class UMTPSFAssetLoaderComponent;
class UMTPSFCombatComponent;
class UMTPSFInventoryComponent;
class UMTPSFMantleComponent;
class UMTPSFWeaponComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnHealthChanged, float, NewHealth, float, HealthDelta);

UCLASS(Blueprintable)
class MODULARTPSFRAMEWORK_API AMTPSFCharacterExampleBase
	: public ACharacter
	, public IMTPSFWeaponInteractionInterface
	, public IMTPSFDamageReceiverInterface
	, public IMTPSFInventoryBridgeInterface
{
	GENERATED_BODY()

public:
	AMTPSFCharacterExampleBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void PawnClientRestart() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFCharacterFrameworkComponent> FrameworkComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFWeaponComponent> WeaponComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFInventoryComponent> InventoryComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFCombatComponent> CombatComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFMantleComponent> MantleComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFAssetLoaderComponent> AssetLoaderComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Core")
	TObjectPtr<UMTPSFAnimationEffectsComponent> AnimationEffectsComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSF|Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	/** Replicated so all machines stay in sync; death / ragdoll in BP_OnDeath runs from OnRep on clients. */
	UPROPERTY(ReplicatedUsing = OnRep_CurrentHealth, VisibleAnywhere, BlueprintReadOnly, Category = "MTPSF|Health")
	float CurrentHealth = 100.0f;

	UFUNCTION()
	void OnRep_CurrentHealth();

	UPROPERTY(BlueprintAssignable, Category = "MTPSF|Health")
	FMTPSFOnHealthChanged OnHealthChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSF|Sockets")
	FName PrimaryAttachSocket = TEXT("hand_r_socket");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MTPSF|Sockets")
	FName SecondaryAttachSocket = TEXT("hand_r_socket");

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Core")
	bool InitializeTPSFramework();

	UFUNCTION(BlueprintPure, Category = "MTPSF|Core")
	UMTPSFWeaponComponent* GetWeaponComponent() const;

	UFUNCTION(BlueprintPure, Category = "MTPSF|Core")
	UMTPSFCombatComponent* GetCombatComponent() const;

	UFUNCTION(BlueprintPure, Category = "MTPSF|Core")
	UMTPSFInventoryComponent* GetInventoryComponent() const;

	UFUNCTION(BlueprintPure, Category = "MTPSF|Core")
	UMTPSFMantleComponent* GetMantleComponent() const;

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Input")
	bool Input_StartFire();

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Input")
	void Input_StopFire();

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Input")
	bool Input_Reload();

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Input")
	void Input_SetAiming(bool bNewAimingState);

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Input")
	bool Input_SwitchNextWeapon();

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Input")
	bool Input_TryMantleOrJump();

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Health")
	void RestoreToFullHealth();

	// IMTPSFWeaponInteractionInterface
	virtual bool CanEquipWeapon_Implementation(FName WeaponId, EMTPSFWeaponSlot DesiredSlot) const override;
	virtual void OnWeaponEquipped_Implementation(FName WeaponId, EMTPSFWeaponSlot EquippedSlot) override;
	virtual void OnWeaponUnequipped_Implementation(FName WeaponId, EMTPSFWeaponSlot UnequippedSlot) override;
	virtual FName GetWeaponAttachSocket_Implementation(EMTPSFWeaponSlot SlotType) const override;

	// IMTPSFDamageReceiverInterface
	virtual bool CanReceiveWeaponDamage_Implementation(FName DamageTypeId) const override;
	virtual float ReceiveWeaponDamage_Implementation(float InDamage, const FHitResult& HitInfo, AActor* DamageInstigator, FName DamageTypeId) override;

	// IMTPSFInventoryBridgeInterface
	virtual bool CanAcceptItem_Implementation(const FMTPSFItemStack& Stack) const override;
	virtual void OnInventorySlotChanged_Implementation(int32 SlotIndex, const FMTPSFItemStack& NewStack) override;
	virtual bool RequestConsumeItem_Implementation(const FName ItemId, int32 Quantity) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "MTPSF|Events")
	void BP_OnFrameworkReady();

	UFUNCTION(BlueprintImplementableEvent, Category = "MTPSF|Events")
	void BP_OnExampleWeaponEquipped(FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintImplementableEvent, Category = "MTPSF|Events")
	void BP_OnExampleWeaponUnequipped(FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintImplementableEvent, Category = "MTPSF|Events")
	void BP_OnExampleInventorySlotChanged(int32 SlotIndex, const FMTPSFItemStack& NewStack);

	UFUNCTION(BlueprintImplementableEvent, Category = "MTPSF|Events")
	void BP_OnExampleDamageReceived(float AppliedDamage, float NewHealth, AActor* DamageInstigator, FName DamageTypeId);

	UFUNCTION(BlueprintImplementableEvent, Category = "MTPSF|Events")
	void BP_OnDeath();

protected:
	/** Tracks last known health for OnRep deltas / death edge detection (unset until first replicate). */
	float LastReplicatedHealthForNet = -1.0f;
};
