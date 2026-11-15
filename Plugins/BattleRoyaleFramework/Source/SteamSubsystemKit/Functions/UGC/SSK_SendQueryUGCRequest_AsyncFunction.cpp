// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_SendQueryUGCRequest_AsyncFunction.h"

#include "Async/Async.h"

USSK_SendQueryUGCRequest_AsyncFunction* USSK_SendQueryUGCRequest_AsyncFunction::SendQueryUGCRequest(FSSK_UGCQueryHandle QueryHandle)
{
    USSK_SendQueryUGCRequest_AsyncFunction* BlueprintNode = NewObject<USSK_SendQueryUGCRequest_AsyncFunction>();
    BlueprintNode->Var_QueryHandle = QueryHandle;
    return BlueprintNode;
}

void USSK_SendQueryUGCRequest_AsyncFunction::Activate()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(FSSK_UGCQueryHandle(), ESSK_Result::ResultFail, 0, 0, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->SendQueryUGCRequest(Var_QueryHandle.GetUGCQueryHandle());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(FSSK_UGCQueryHandle(), ESSK_Result::ResultFail, 0, 0, false);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_SendQueryUGCRequest_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(FSSK_UGCQueryHandle(), ESSK_Result::ResultFail, 0, 0, false);
    SetReadyToDestroy();
    MarkAsGarbage();    
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_SendQueryUGCRequest_AsyncFunction::OnComplete(SteamUGCQueryCompleted_t* pCallback, bool bIOFailure)
{
    auto Param = *pCallback;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(FSSK_UGCQueryHandle(), ESSK_Result::ResultFail, 0, 0, false);
        }
        else
        {
            OnSuccess.Broadcast(Param.m_handle, static_cast<ESSK_Result>(Param.m_eResult), Param.m_unNumResultsReturned, Param.m_unTotalMatchingResults, Param.m_bCachedData);
        }
    });
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif