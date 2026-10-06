#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFInterfaceHelpers.generated.h"

UCLASS()
class MODULARTPSFRAMEWORK_API UMTPSFInterfaceHelpers : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "MTPSF|Interfaces")
	static bool CanActorEquipWeapon(UObject* Target, FName WeaponId, EMTPSFWeaponSlot DesiredSlot);

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Interfaces")
	static void NotifyWeaponEquipped(UObject* Target, FName WeaponId, EMTPSFWeaponSlot Slot);

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Interfaces")
	static float ApplyWeaponDamage(UObject* Target, float Damage, const FHitResult& HitInfo, AActor* InstigatorActor, FName DamageTypeId, bool& bApplied);

	UFUNCTION(BlueprintCallable, Category = "MTPSF|Interfaces")
	static bool RequestInventoryConsume(UObject* Target, FName ItemId, int32 Quantity);
};
