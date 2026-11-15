// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_SetUserItemVote_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSetUserItemVoteComplete, FSSK_PublishedFileId, PublishedFileID, bool, bVoteUp, TEnumAsByte<ESSK_Result>, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SetUserItemVote_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_SetUserItemVote_AsyncFunction* SetUserItemVote(FSSK_PublishedFileId PublishedFileID, bool bVoteUp);

    UPROPERTY(BlueprintAssignable)
    FOnSetUserItemVoteComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnSetUserItemVoteComplete OnFailure;

private:
    FSSK_PublishedFileId Var_PublishedFileID;
    bool Var_bVoteUp;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(SetUserItemVoteResult_t* Callback, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_SetUserItemVote_AsyncFunction, SetUserItemVoteResult_t> CallResult;
#endif
};
        