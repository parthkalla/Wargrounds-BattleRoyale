#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFInventoryBridgeInterface.generated.h"

UINTERFACE(BlueprintType)
class MODULARTPSFRAMEWORK_API UMTPSFInventoryBridgeInterface : public UInterface
{
	GENERATED_BODY()
};

class MODULARTPSFRAMEWORK_API IMTPSFInventoryBridgeInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	bool CanAcceptItem(const FMTPSFItemStack& Stack) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	void OnInventorySlotChanged(int32 SlotIndex, const FMTPSFItemStack& NewStack);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	bool RequestConsumeItem(const FName ItemId, int32 Quantity);
};
