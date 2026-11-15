// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_SetUserItemVote_AsyncFunction.h"

#include "Async/Async.h"

USSK_SetUserItemVote_AsyncFunction* USSK_SetUserItemVote_AsyncFunction::SetUserItemVote(FSSK_PublishedFileId nPublishedFileID, bool bVoteUp)
{
    USSK_SetUserItemVote_AsyncFunction* Node = NewObject<USSK_SetUserItemVote_AsyncFunction>();
    Node->Var_PublishedFileID = nPublishedFileID;
    Node->Var_bVoteUp = bVoteUp;
    return Node;
}

void USSK_SetUserItemVote_AsyncFunction::Activate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(FSSK_PublishedFileId(), false, ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->SetUserItemVote(Var_PublishedFileID.GetPublishedFileId(), Var_bVoteUp);
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(FSSK_PublishedFileId(), false, ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_SetUserItemVote_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(FSSK_PublishedFileId(), false, ESSK_Result::ResultFail);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}


#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_SetUserItemVote_AsyncFunction::OnComplete(SetUserItemVoteResult_t* Callback, bool bIOFailure)
{
    auto Param = *Callback;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(FSSK_PublishedFileId(), false, ESSK_Result::ResultFail);
        }
        else
        {
            OnSuccess.Broadcast(FSSK_PublishedFileId(Param.m_nPublishedFileId), Param.m_bVoteUp, static_cast<ESSK_Result>(Param.m_eResult));
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif