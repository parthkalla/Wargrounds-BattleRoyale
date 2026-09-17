#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_AmmoComponent.generated.h"

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_AmmoComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_AmmoComponent(const FObjectInitializer& ObjectInitializer);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Ammo")
	bool ConsumeAmmo(EBR_WeaponSlot Slot, int32 Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Ammo")
	void SetMagazine(EBR_WeaponSlot Slot, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Ammo")
	int32 GetAmmo(EBR_WeaponSlot Slot) const;

	UPROPERTY(Replicated)
	TArray<int32> MagazineAmmo;
};
