// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_StartPlaytimeTracking_AsyncFunction.h"

#include "Async/Async.h"

USSK_StartPlaytimeTracking_AsyncFunction* USSK_StartPlaytimeTracking_AsyncFunction::StartPlaytimeTracking(TArray<FSSK_PublishedFileId> PublishedFileID, int32 NumPublishedFileIDs)
{
    USSK_StartPlaytimeTracking_AsyncFunction* Node = NewObject<USSK_StartPlaytimeTracking_AsyncFunction>();
    Node->Var_PublishedFileID = PublishedFileID;
    Node->Var_NumPublishedFileIDs = NumPublishedFileIDs;
    return Node;
}

void USSK_StartPlaytimeTracking_AsyncFunction::Activate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    PublishedFileId_t *PublishedFileID = new PublishedFileId_t[Var_PublishedFileID.Num()];
    for(int i = 0; i < Var_PublishedFileID.Num(); i++)
    {
        PublishedFileID[i] = Var_PublishedFileID[i].GetPublishedFileId();
    }
    CallbackHandle = SteamUGC()->StartPlaytimeTracking(PublishedFileID, Var_NumPublishedFileIDs);
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_StartPlaytimeTracking_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_StartPlaytimeTracking_AsyncFunction::OnComplete(StartPlaytimeTrackingResult_t* CallbackData, bool bIOFailure)
{
    auto Param = *CallbackData;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail);
        }
        else
        {
            OnSuccess.Broadcast(static_cast<ESSK_Result>(Param.m_eResult));
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif