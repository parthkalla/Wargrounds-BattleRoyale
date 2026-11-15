// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_StopPlaytimeTrackingForAllItems_AsyncFunction.h"

#include "Async/Async.h"

USSK_StopPlaytimeTrackingForAllItems_AsyncFunction* USSK_StopPlaytimeTrackingForAllItems_AsyncFunction::StopPlaytimeTrackingForAllItems()
{
    USSK_StopPlaytimeTrackingForAllItems_AsyncFunction* Obj = NewObject<USSK_StopPlaytimeTrackingForAllItems_AsyncFunction>();
    return Obj;
}

void USSK_StopPlaytimeTrackingForAllItems_AsyncFunction::Activate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail);
        SetReadyToDestroy();
        return;
    }
    CallbackHandle = SteamUGC()->StopPlaytimeTrackingForAllItems();
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_StopPlaytimeTrackingForAllItems_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_StopPlaytimeTrackingForAllItems_AsyncFunction::OnComplete(StopPlaytimeTrackingResult_t* CallbackData, bool bIOFailure)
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