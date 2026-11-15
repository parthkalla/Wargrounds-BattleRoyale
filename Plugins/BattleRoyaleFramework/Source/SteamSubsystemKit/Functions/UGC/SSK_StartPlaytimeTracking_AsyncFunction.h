// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_StartPlaytimeTracking_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStartPlaytimeTrackingComplete, TEnumAsByte<ESSK_Result>, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_StartPlaytimeTracking_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_StartPlaytimeTracking_AsyncFunction* StartPlaytimeTracking(TArray<FSSK_PublishedFileId> PublishedFileID, int32 NumPublishedFileIDs);
    
    UPROPERTY(BlueprintAssignable)
    FOnStartPlaytimeTrackingComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnStartPlaytimeTrackingComplete OnFailure;

private:
    TArray<FSSK_PublishedFileId> Var_PublishedFileID;
    int32 Var_NumPublishedFileIDs;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(StartPlaytimeTrackingResult_t* CallbackData, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_StartPlaytimeTracking_AsyncFunction, StartPlaytimeTrackingResult_t> CallResult;
#endif
};
        