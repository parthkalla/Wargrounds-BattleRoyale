// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnRequestEligiblePromoItemDefinitionsIDs, TEnumAsByte<ESSK_Result>, Result, FSSK_SteamId, SteamID, int32, numEligiblePromoItemDefs, bool, bCachedData);
UCLASS()
class STEAMSUBSYSTEMKIT_API
	USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "Request Eligible Promo Item Definitions IDs", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || Inventory")
	static USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction* RequestEligiblePromoItemDefinitionsIDs(FSSK_SteamId SteamID);
	
	UPROPERTY(BlueprintAssignable)
	FOnRequestEligiblePromoItemDefinitionsIDs OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnRequestEligiblePromoItemDefinitionsIDs OnFailure;
private:
	FSSK_SteamId Var_SteamID;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnEligiblePromoItemDefinitionsIDsReceived(SteamInventoryEligiblePromoItemDefIDs_t* SteamInventoryEligiblePromoItemDefIDs, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction, SteamInventoryEligiblePromoItemDefIDs_t> CallResult;
#endif
	virtual void Activate() override;

};
