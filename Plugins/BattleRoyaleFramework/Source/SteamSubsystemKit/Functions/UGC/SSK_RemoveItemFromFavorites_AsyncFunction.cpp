// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_RemoveItemFromFavorites_AsyncFunction.h"

#include "Async/Async.h"

USSK_RemoveItemFromFavorites_AsyncFunction* USSK_RemoveItemFromFavorites_AsyncFunction::RemoveItemFromFavorites(FSSK_AppId AppId, FSSK_PublishedFileId PublishedFileId)
{
    USSK_RemoveItemFromFavorites_AsyncFunction* Node = NewObject<USSK_RemoveItemFromFavorites_AsyncFunction>();
    Node->Var_AppId = AppId;
    Node->Var_PublishedFileId = PublishedFileId;
    return Node;
}

void USSK_RemoveItemFromFavorites_AsyncFunction::Activate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(FSSK_PublishedFileId(), ESSK_Result::ResultFail, false);
        SetReadyToDestroy();
        return;
    }
    CallbackHandle = SteamUGC()->RemoveItemFromFavorites(Var_AppId.GetAppID(), Var_PublishedFileId.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(FSSK_PublishedFileId(), ESSK_Result::ResultFail, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_RemoveItemFromFavorites_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(FSSK_PublishedFileId(), ESSK_Result::ResultFail, false);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_RemoveItemFromFavorites_AsyncFunction::OnComplete(UserFavoriteItemsListChanged_t* pParam, bool bIOFailure)
{
    auto Param = *pParam;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(FSSK_PublishedFileId(), ESSK_Result::ResultFail, false);
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            OnSuccess.Broadcast(FSSK_PublishedFileId(Param.m_nPublishedFileId), Result, Param.m_bWasAddRequest);
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif