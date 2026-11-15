// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_StopPlaytimeTracking_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStopPlaytimeTrackingComplete, TEnumAsByte<ESSK_Result>, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_StopPlaytimeTracking_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_StopPlaytimeTracking_AsyncFunction* StopPlaytimeTracking(TArray<FSSK_PublishedFileId> PublishedFileID, int32 NumPublishedFileIDs);
    
    UPROPERTY(BlueprintAssignable)
    FOnStopPlaytimeTrackingComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnStopPlaytimeTrackingComplete OnFailure;

private:
    TArray<FSSK_PublishedFileId> Var_PublishedFileID;
    int32 Var_NumPublishedFileIDs;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(StopPlaytimeTrackingResult_t *pCallback, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_StopPlaytimeTracking_AsyncFunction, StopPlaytimeTrackingResult_t> CallResult;
#endif
};
        