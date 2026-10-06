#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFWeaponInteractionInterface.generated.h"

UINTERFACE(BlueprintType)
class MODULARTPSFRAMEWORK_API UMTPSFWeaponInteractionInterface : public UInterface
{
	GENERATED_BODY()
};

class MODULARTPSFRAMEWORK_API IMTPSFWeaponInteractionInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon")
	bool CanEquipWeapon(FName WeaponId, EMTPSFWeaponSlot DesiredSlot) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon")
	void OnWeaponEquipped(FName WeaponId, EMTPSFWeaponSlot EquippedSlot);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon")
	void OnWeaponUnequipped(FName WeaponId, EMTPSFWeaponSlot UnequippedSlot);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapon")
	FName GetWeaponAttachSocket(EMTPSFWeaponSlot SlotType) const;
};
