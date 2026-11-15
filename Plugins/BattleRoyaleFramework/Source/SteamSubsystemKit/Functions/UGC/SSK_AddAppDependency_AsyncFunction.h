// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_AddAppDependency_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAddAppDependencyComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileID, FSSK_AppId, AppID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_AddAppDependency_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_AddAppDependency_AsyncFunction* AddAppDependency(FSSK_PublishedFileId PublishedFileID, FSSK_AppId AppID);

    UPROPERTY(BlueprintAssignable)
    FOnAddAppDependencyComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnAddAppDependencyComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileID;
    FSSK_AppId Var_AppID;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(AddAppDependencyResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_AddAppDependency_AsyncFunction, AddAppDependencyResult_t> CallResult;
#endif
};
        