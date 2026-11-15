// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_RemoveDependency_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoveDependencyComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, ParentPublishedFileID, FSSK_PublishedFileId, ChildPublishedFileID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RemoveDependency_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_RemoveDependency_AsyncFunction* RemoveDependency(FSSK_PublishedFileId ParentPublishedFileID, FSSK_PublishedFileId ChildPublishedFileID);

    UPROPERTY(BlueprintAssignable)
    FOnRemoveDependencyComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnRemoveDependencyComplete OnFailure;

private:
    FSSK_PublishedFileId Var_ParentPublishedFileID;
    FSSK_PublishedFileId Var_ChildPublishedFileID;
    void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(RemoveUGCDependencyResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_RemoveDependency_AsyncFunction, RemoveUGCDependencyResult_t> CallResult;
#endif
};
        