// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_CreateItem_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCreateItemComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, bUserNeedsToAcceptWorkshopLegalAgreement);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_CreateItem_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_CreateItem_AsyncFunction* CreateItem(FSSK_AppId ConsumerAppId, ESSK_WorkshopFileType FileType);

    UPROPERTY(BlueprintAssignable)
    FOnCreateItemComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnCreateItemComplete OnFailure;

private:
    FSSK_AppId Var_ConsumerAppId;
    ESSK_WorkshopFileType Var_FileType;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(CreateItemResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_CreateItem_AsyncFunction, CreateItemResult_t> CallResult;
#endif
};
        