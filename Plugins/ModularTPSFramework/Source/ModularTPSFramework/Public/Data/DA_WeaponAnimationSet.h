#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DA_WeaponAnimationSet.generated.h"

class UAnimMontage;

UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_WeaponAnimationSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimMontage> EquipMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimMontage> UnequipMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimMontage> FireMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimMontage> ReloadMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimMontage> EnterAimMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<UAnimMontage> ExitAimMontage;

	/**
	 * If set (e.g. UpperBody), character montages from this set play via PlaySlotAnimationAsDynamicMontage on that AnimBP slot
	 * so locomotion (legs) keeps running. If None, falls back to the component default slot (see MTPSFAnimationEffectsComponent).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FName CharacterMontagePlaySlotName = NAME_None;

	// Optional montages played on the active weapon actor's skeletal mesh anim instance.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Actor")
	TSoftObjectPtr<UAnimMontage> WeaponEquipMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Actor")
	TSoftObjectPtr<UAnimMontage> WeaponUnequipMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Actor")
	TSoftObjectPtr<UAnimMontage> WeaponFireMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Actor")
	TSoftObjectPtr<UAnimMontage> WeaponReloadMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Actor")
	TSoftObjectPtr<UAnimMontage> WeaponEnterAimMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Actor")
	TSoftObjectPtr<UAnimMontage> WeaponExitAimMontage;
};
