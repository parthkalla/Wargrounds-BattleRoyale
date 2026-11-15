// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_AddDependency_AsyncFunction.h"

#include "Async/Async.h"

USSK_AddDependency_AsyncFunction* USSK_AddDependency_AsyncFunction::AddDependency(FSSK_PublishedFileId ParentPublishedFileID, FSSK_PublishedFileId ChildPublishedFileID)
{
    USSK_AddDependency_AsyncFunction* Obj = NewObject<USSK_AddDependency_AsyncFunction>();
    Obj->Var_ParentPublishedFileID = ParentPublishedFileID;
    Obj->Var_ChildPublishedFileID = ChildPublishedFileID;
    return Obj;
}

void USSK_AddDependency_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_ParentPublishedFileID, Var_ChildPublishedFileID);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->AddDependency(Var_ParentPublishedFileID.GetPublishedFileId(), Var_ChildPublishedFileID.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_ParentPublishedFileID, Var_ChildPublishedFileID);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_AddDependency_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail, Var_ParentPublishedFileID, Var_ChildPublishedFileID);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_AddDependency_AsyncFunction::OnComplete(AddUGCDependencyResult_t* pResult, bool bIOFailure)
{
    auto Param = *pResult;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if (bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail, Var_ParentPublishedFileID, Var_ChildPublishedFileID);
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            OnSuccess.Broadcast(Result, Var_ParentPublishedFileID, Var_ChildPublishedFileID);
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif