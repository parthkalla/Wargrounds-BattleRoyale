// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_AddAppDependency_AsyncFunction.h"

#include "Async/Async.h"

USSK_AddAppDependency_AsyncFunction* USSK_AddAppDependency_AsyncFunction::AddAppDependency(FSSK_PublishedFileId PublishedFileID, FSSK_AppId AppID)
{
    USSK_AddAppDependency_AsyncFunction* Obj = NewObject<USSK_AddAppDependency_AsyncFunction>();
    Obj->Var_PublishedFileID = PublishedFileID;
    Obj->Var_AppID = AppID;
    return Obj;
}

void USSK_AddAppDependency_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, Var_AppID);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->AddAppDependency(Var_PublishedFileID.GetPublishedFileId(), Var_AppID.GetAppID());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, Var_AppID);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_AddAppDependency_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, Var_AppID);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_AddAppDependency_AsyncFunction::OnComplete(AddAppDependencyResult_t* pResult, bool bIOFailure)
{
    auto Param = *pResult;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if (bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, Var_AppID);
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            OnSuccess.Broadcast(Result, Var_PublishedFileID, Var_AppID);
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif