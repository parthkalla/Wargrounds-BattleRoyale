// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_StartPurchase_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnStartPurchaseResult, TEnumAsByte<ESSK_Result>, Result, int64, OrderID, int64, TransID);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_StartPurchase_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "Start Purchase", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || Inventory")
	static USSK_StartPurchase_AsyncFunction* StartPurchase(TArray<FSSK_SteamItemDef> Items, TArray<int32> Quantity);
	
	UPROPERTY(BlueprintAssignable)
	FOnStartPurchaseResult OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnStartPurchaseResult OnFailure;	
private:
	TArray<FSSK_SteamItemDef> Items;
	TArray<int32> Quantity;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnStartPurchaseResult(SteamInventoryStartPurchaseResult_t* SteamInventoryStartPurchaseResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_StartPurchase_AsyncFunction, SteamInventoryStartPurchaseResult_t> CallResult;
#endif
};
