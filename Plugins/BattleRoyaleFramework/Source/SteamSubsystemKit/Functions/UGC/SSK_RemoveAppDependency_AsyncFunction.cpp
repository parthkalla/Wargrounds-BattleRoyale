// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_RemoveAppDependency_AsyncFunction.h"

#include "Async/Async.h"

USSK_RemoveAppDependency_AsyncFunction* USSK_RemoveAppDependency_AsyncFunction::RemoveAppDependency(FSSK_PublishedFileId PublishedFileID, FSSK_AppId AppID)
{
    USSK_RemoveAppDependency_AsyncFunction* Node = NewObject<USSK_RemoveAppDependency_AsyncFunction>();
    Node->Var_PublishedFileID = PublishedFileID;
    Node->Var_AppID = AppID;
    return Node;
}

void USSK_RemoveAppDependency_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ResultFail, FSSK_PublishedFileId(0), FSSK_AppId(0));
        SetReadyToDestroy();
        return;
    }
    CallbackHandle = SteamUGC()->RemoveAppDependency(Var_PublishedFileID.GetPublishedFileId(), Var_AppID.GetAppID());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ResultFail, FSSK_PublishedFileId(0), FSSK_AppId(0));
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_RemoveAppDependency_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ResultFail, FSSK_PublishedFileId(), FSSK_AppId(0));
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_RemoveAppDependency_AsyncFunction::OnComplete(RemoveAppDependencyResult_t* CallbackData, bool bIOFailure)
{
    auto Param = *CallbackData;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(ResultFail, FSSK_PublishedFileId(0), FSSK_AppId(0));
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            OnSuccess.Broadcast(Result, FSSK_PublishedFileId(Param.m_nPublishedFileId), FSSK_AppId(Param.m_nAppID));
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif