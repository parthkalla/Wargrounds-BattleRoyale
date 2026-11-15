// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_DeleteItem_AsyncFunction.h"

#include "Async/Async.h"

USSK_DeleteItem_AsyncFunction* USSK_DeleteItem_AsyncFunction::DeleteItem(FSSK_PublishedFileId PublishedFileId)
{
    USSK_DeleteItem_AsyncFunction* Obj = NewObject<USSK_DeleteItem_AsyncFunction>();
    Obj->Var_PublishedFileId = PublishedFileId;
    return Obj;
}

void USSK_DeleteItem_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail,FSSK_PublishedFileId());
        SetReadyToDestroy();
        return;
    }
    CallbackHandle = SteamUGC()->DeleteItem(Var_PublishedFileId.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail,FSSK_PublishedFileId());
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_DeleteItem_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail,FSSK_PublishedFileId());
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_DeleteItem_AsyncFunction::OnComplete(DeleteItemResult_t* pResult, bool bIOFailure)
{
    auto Param = *pResult;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail,FSSK_PublishedFileId());
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            OnSuccess.Broadcast(Result, FSSK_PublishedFileId(Param.m_nPublishedFileId));
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif