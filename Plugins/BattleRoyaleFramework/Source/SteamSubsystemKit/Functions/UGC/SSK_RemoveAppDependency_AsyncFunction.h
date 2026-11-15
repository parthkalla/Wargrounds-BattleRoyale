// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_RemoveAppDependency_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoveAppDependencyComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileID, FSSK_AppId, AppID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RemoveAppDependency_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_RemoveAppDependency_AsyncFunction* RemoveAppDependency(FSSK_PublishedFileId PublishedFileID, FSSK_AppId AppID);

    UPROPERTY(BlueprintAssignable)
    FOnRemoveAppDependencyComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnRemoveAppDependencyComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileID;
    FSSK_AppId Var_AppID;
    void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(RemoveAppDependencyResult_t* CallbackData, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_RemoveAppDependency_AsyncFunction, RemoveAppDependencyResult_t> CallResult;
#endif
};
        