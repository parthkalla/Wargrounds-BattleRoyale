// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_DeleteItem_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDeleteItemComplete,TEnumAsByte<ESSK_Result>,Result,FSSK_PublishedFileId, PublishedFileId_t);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_DeleteItem_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_DeleteItem_AsyncFunction* DeleteItem(FSSK_PublishedFileId PublishedFileId);

    UPROPERTY(BlueprintAssignable)
    FOnDeleteItemComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnDeleteItemComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileId;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(DeleteItemResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_DeleteItem_AsyncFunction, DeleteItemResult_t> CallResult;
#endif
};
        