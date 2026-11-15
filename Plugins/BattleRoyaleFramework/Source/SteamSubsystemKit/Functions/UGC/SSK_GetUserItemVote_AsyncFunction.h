// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_GetUserItemVote_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnGetUserItemVoteComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, bVotedUp, bool, bVotedDown, bool, bVoteSkipped);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_GetUserItemVote_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_GetUserItemVote_AsyncFunction* GetUserItemVote(FSSK_PublishedFileId PublishedFileID);

    UPROPERTY(BlueprintAssignable)
    FOnGetUserItemVoteComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnGetUserItemVoteComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileID;
    void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(GetUserItemVoteResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_GetUserItemVote_AsyncFunction, GetUserItemVoteResult_t> CallResult;
#endif
};
        