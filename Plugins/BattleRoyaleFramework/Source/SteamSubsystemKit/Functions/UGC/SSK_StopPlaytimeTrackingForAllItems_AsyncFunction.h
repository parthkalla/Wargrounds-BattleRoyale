// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_StopPlaytimeTrackingForAllItems_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStopPlaytimeTrackingForAllItemsComplete, TEnumAsByte<ESSK_Result>, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_StopPlaytimeTrackingForAllItems_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_StopPlaytimeTrackingForAllItems_AsyncFunction* StopPlaytimeTrackingForAllItems();

    UPROPERTY(BlueprintAssignable)
    FOnStopPlaytimeTrackingForAllItemsComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnStopPlaytimeTrackingForAllItemsComplete OnFailure;

private:
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    SteamAPICall_t CallbackHandle;
    void OnComplete(StopPlaytimeTrackingResult_t* pResult, bool bIOFailure);
    CCallResult<USSK_StopPlaytimeTrackingForAllItems_AsyncFunction, StopPlaytimeTrackingResult_t> CallResult;
#endif
};
        