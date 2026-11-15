// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_GetAppDependencies_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnGetAppDependenciesComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileID, TArray<FSSK_AppId>, AppIDs, int32, NumAppIDs, int32, TotalNumAppIDs);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_GetAppDependencies_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_GetAppDependencies_AsyncFunction* GetAppDependencies(FSSK_PublishedFileId PublishedFileID);

    UPROPERTY(BlueprintAssignable)
    FOnGetAppDependenciesComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnGetAppDependenciesComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileID;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(GetAppDependenciesResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_GetAppDependencies_AsyncFunction, GetAppDependenciesResult_t> CallResult;
#endif
};
        