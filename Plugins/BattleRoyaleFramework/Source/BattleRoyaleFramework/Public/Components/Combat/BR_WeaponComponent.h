#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_WeaponComponent.generated.h"

class UDA_BR_WeaponStats;
class UBR_AmmoComponent;
class UBR_FireComponent;

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_WeaponComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_WeaponComponent(const FObjectInitializer& ObjectInitializer);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Weapon")
	void EquipWeapon(UDA_BR_WeaponStats* Stats, EBR_WeaponSlot Slot);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Weapon")
	void StartFire();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Weapon")
	void StopFire();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Weapon")
	void StartReload();

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerStartFire();

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerStopFire();

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerStartReload();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Weapon")
	TArray<TObjectPtr<UDA_BR_WeaponStats>> EquippedWeapons;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Weapon")
	EBR_WeaponSlot ActiveSlot = EBR_WeaponSlot::Primary1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Weapon")
	bool bIsFiring = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Weapon")
	bool bIsReloading = false;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Weapon")
	UDA_BR_WeaponStats* GetActiveWeapon() const;
};
