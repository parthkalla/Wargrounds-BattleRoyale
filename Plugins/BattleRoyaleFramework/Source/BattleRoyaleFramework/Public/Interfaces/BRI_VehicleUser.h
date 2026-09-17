#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BRI_VehicleUser.generated.h"

class ABR_VehicleBase;

UINTERFACE(MinimalAPI, Blueprintable)
class UBRI_VehicleUser : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALEFRAMEWORK_API IBRI_VehicleUser
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	void EnterVehicle(ABR_VehicleBase* Vehicle, int32 SeatIndex);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	void ExitVehicle();
};
