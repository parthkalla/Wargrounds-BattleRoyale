#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_FireComponent.generated.h"

class UDA_BR_WeaponStats;

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_FireComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_FireComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Fire")
	void BeginFire(EBR_WeaponSlot Slot, UDA_BR_WeaponStats* Stats);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Fire")
	void EndFire();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastMuzzleFX();

protected:
	void FireShot();

	bool bIsFiring = false;
	EBR_WeaponSlot ActiveSlot = EBR_WeaponSlot::Primary1;
	TObjectPtr<UDA_BR_WeaponStats> ActiveStats;
	float TimeSinceLastShot = 0.0f;
};
