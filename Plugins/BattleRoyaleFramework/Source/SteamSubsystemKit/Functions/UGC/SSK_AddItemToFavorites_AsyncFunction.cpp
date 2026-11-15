// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_AddItemToFavorites_AsyncFunction.h"

#include "Async/Async.h"

USSK_AddItemToFavorites_AsyncFunction* USSK_AddItemToFavorites_AsyncFunction::AddItemToFavorites(FSSK_AppId AppId, FSSK_PublishedFileId PublishedFileId)
{
    USSK_AddItemToFavorites_AsyncFunction* Obj = NewObject<USSK_AddItemToFavorites_AsyncFunction>();
    Obj->Var_AppId = AppId;
    Obj->Var_PublishedFileId = PublishedFileId;
    return Obj;
}

void USSK_AddItemToFavorites_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileId, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->AddItemToFavorites(Var_AppId.GetAppID(), Var_PublishedFileId.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileId, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_AddItemToFavorites_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileId, false);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_AddItemToFavorites_AsyncFunction::OnComplete(UserFavoriteItemsListChanged_t* pParam, bool bIOFailure)
{
    auto Param = *pParam;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if (bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileId, true);
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            OnSuccess.Broadcast(Result, Var_PublishedFileId, Param.m_bWasAddRequest);
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif