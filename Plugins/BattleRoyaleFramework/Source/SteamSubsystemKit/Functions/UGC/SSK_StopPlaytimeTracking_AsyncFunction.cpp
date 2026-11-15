// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_StopPlaytimeTracking_AsyncFunction.h"

#include "Async/Async.h"


USSK_StopPlaytimeTracking_AsyncFunction* USSK_StopPlaytimeTracking_AsyncFunction::StopPlaytimeTracking(
    TArray<FSSK_PublishedFileId> PublishedFileID, int32 NumPublishedFileIDs)
{
    USSK_StopPlaytimeTracking_AsyncFunction* Obj = NewObject<USSK_StopPlaytimeTracking_AsyncFunction>();
    Obj->Var_PublishedFileID = PublishedFileID;
    Obj->Var_NumPublishedFileIDs = NumPublishedFileIDs;
    return Obj;
}

void USSK_StopPlaytimeTracking_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    PublishedFileId_t *pvecPublishedFileID = new PublishedFileId_t[Var_NumPublishedFileIDs];
    for (int32 i = 0; i < Var_NumPublishedFileIDs; i++)
    {
        pvecPublishedFileID[i] = Var_PublishedFileID[i].GetPublishedFileId();
    }
    CallbackHandle = SteamUGC()->StopPlaytimeTracking(pvecPublishedFileID, Var_NumPublishedFileIDs);
    if (CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_StopPlaytimeTracking_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_StopPlaytimeTracking_AsyncFunction::OnComplete(StopPlaytimeTrackingResult_t *CallbackData, bool bIOFailure)
{
    auto Param = *CallbackData;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if (bIOFailure)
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