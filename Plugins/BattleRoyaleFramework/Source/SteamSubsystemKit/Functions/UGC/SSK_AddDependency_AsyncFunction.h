// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_AddDependency_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAddDependencyComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, ParentPublishedFileID, FSSK_PublishedFileId, ChildPublishedFileID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_AddDependency_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_AddDependency_AsyncFunction* AddDependency(FSSK_PublishedFileId ParentPublishedFileID, FSSK_PublishedFileId ChildPublishedFileID);

    UPROPERTY(BlueprintAssignable)
    FOnAddDependencyComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnAddDependencyComplete OnFailure;

private:
    FSSK_PublishedFileId Var_ParentPublishedFileID;
    FSSK_PublishedFileId Var_ChildPublishedFileID;
    void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(AddUGCDependencyResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_AddDependency_AsyncFunction, AddUGCDependencyResult_t> CallResult;
#endif
};
        