// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_SubscribeItem_AsyncFunction.h"

#include "Async/Async.h"

USSK_SubscribeItem_AsyncFunction* USSK_SubscribeItem_AsyncFunction::SubscribeItem(FSSK_PublishedFileId PublishedFileID)
{
    USSK_SubscribeItem_AsyncFunction* Node = NewObject<USSK_SubscribeItem_AsyncFunction>();
    Node->Var_PublishedFileID = PublishedFileID;
    return Node;
}

void USSK_SubscribeItem_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID);
        SetReadyToDestroy();
        return;
    }
    CallbackHandle = SteamUGC()->SubscribeItem(Var_PublishedFileID.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_SubscribeItem_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_SubscribeItem_AsyncFunction::OnComplete(RemoteStorageSubscribePublishedFileResult_t* pResult, bool bIOFailure)
{
    auto Param = *pResult;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID);
        }
        else
        {
            OnSuccess.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId);
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif