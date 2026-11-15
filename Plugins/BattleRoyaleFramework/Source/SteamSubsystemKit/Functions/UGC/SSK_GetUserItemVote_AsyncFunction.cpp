// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_GetUserItemVote_AsyncFunction.h"

#include "Async/Async.h"

USSK_GetUserItemVote_AsyncFunction* USSK_GetUserItemVote_AsyncFunction::GetUserItemVote(FSSK_PublishedFileId PublishedFileID)
{
    USSK_GetUserItemVote_AsyncFunction* Obj = NewObject<USSK_GetUserItemVote_AsyncFunction>();
    Obj->Var_PublishedFileID = PublishedFileID;
    return Obj;
}

void USSK_GetUserItemVote_AsyncFunction::Activate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PublishedFileId(), false, false, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->GetUserItemVote(Var_PublishedFileID.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PublishedFileId(), false, false, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_GetUserItemVote_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PublishedFileId(), false, false, false);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_GetUserItemVote_AsyncFunction::OnComplete(GetUserItemVoteResult_t* pResult, bool bIOFailure)
{
    auto Param = *pResult;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PublishedFileId(), false, false, false);
            SetReadyToDestroy();
            MarkAsGarbage();
            return;
        }
        TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
        OnSuccess.Broadcast(Result, FSSK_PublishedFileId(Param.m_nPublishedFileId), Param.m_bVotedUp, Param.m_bVotedDown, Param.m_bVoteSkipped);
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif