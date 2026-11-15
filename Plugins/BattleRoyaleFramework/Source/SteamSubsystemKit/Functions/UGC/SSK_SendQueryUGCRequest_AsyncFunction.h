// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_SendQueryUGCRequest_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnSendQueryUGCRequestComplete, FSSK_UGCQueryHandle, QueryHandle, TEnumAsByte<ESSK_Result>, Result, int32, NumResultsReturned, int32, TotalMatchingResults, bool, bCachedData);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SendQueryUGCRequest_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_SendQueryUGCRequest_AsyncFunction* SendQueryUGCRequest(FSSK_UGCQueryHandle QueryHandle);

    UPROPERTY(BlueprintAssignable)
    FOnSendQueryUGCRequestComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnSendQueryUGCRequestComplete OnFailure;

private:
    FSSK_UGCQueryHandle Var_QueryHandle;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(SteamUGCQueryCompleted_t* pCallback, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_SendQueryUGCRequest_AsyncFunction, SteamUGCQueryCompleted_t> CallResult;
#endif
};
        