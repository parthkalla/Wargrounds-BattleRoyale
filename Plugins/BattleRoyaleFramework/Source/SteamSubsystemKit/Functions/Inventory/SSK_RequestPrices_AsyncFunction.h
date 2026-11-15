// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_RequestPrices_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRequestPrices, TEnumAsByte<ESSK_Result>, Result, const FString&, CurrencyCode);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestPrices_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "Request Prices", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || Inventory")
	static USSK_RequestPrices_AsyncFunction* RequestPrices();
	
	UPROPERTY(BlueprintAssignable)
	FOnRequestPrices OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnRequestPrices OnFailure;
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnPricesReceived(SteamInventoryRequestPricesResult_t* SteamInventoryRequestPricesResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_RequestPrices_AsyncFunction, SteamInventoryRequestPricesResult_t> CallResult;
#endif
	virtual void Activate() override;

};
