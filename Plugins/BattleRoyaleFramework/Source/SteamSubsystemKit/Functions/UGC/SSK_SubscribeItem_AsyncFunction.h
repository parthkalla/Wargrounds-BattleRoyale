// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_SubscribeItem_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSubscribeItemComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SubscribeItem_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_SubscribeItem_AsyncFunction* SubscribeItem(FSSK_PublishedFileId PublishedFileID);

    UPROPERTY(BlueprintAssignable)
    FOnSubscribeItemComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnSubscribeItemComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileID;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(RemoteStorageSubscribePublishedFileResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_SubscribeItem_AsyncFunction, RemoteStorageSubscribePublishedFileResult_t> CallResult;
#endif
};
        