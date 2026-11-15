// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_GetAppDependencies_AsyncFunction.h"

#include "Async/Async.h"

USSK_GetAppDependencies_AsyncFunction* USSK_GetAppDependencies_AsyncFunction::GetAppDependencies(FSSK_PublishedFileId PublishedFileID)
{
    USSK_GetAppDependencies_AsyncFunction* Obj = NewObject<USSK_GetAppDependencies_AsyncFunction>();
    Obj->Var_PublishedFileID = PublishedFileID;
    return Obj;
}

void USSK_GetAppDependencies_AsyncFunction::Activate()
{
    Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    if(!SteamUGC())
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, TArray<FSSK_AppId>(), 0, 0);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallbackHandle = SteamUGC()->GetAppDependencies(Var_PublishedFileID.GetPublishedFileId());
    if(CallbackHandle == k_uAPICallInvalid)
    {
        OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, TArray<FSSK_AppId>(), 0, 0);
        SetReadyToDestroy();
        MarkAsGarbage();
        return;
    }
    CallResult.Set(CallbackHandle, this, &USSK_GetAppDependencies_AsyncFunction::OnComplete);
#else
    OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, TArray<FSSK_AppId>(), 0, 0);
    SetReadyToDestroy();
    MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_GetAppDependencies_AsyncFunction::OnComplete(GetAppDependenciesResult_t* pResult, bool bIOFailure)
{
    auto Param = *pResult;
    AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
    {
        if(bIOFailure)
        {
            OnFailure.Broadcast(ESSK_Result::ResultFail, Var_PublishedFileID, TArray<FSSK_AppId>(), 0, 0);
        }
        else
        {
            ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
            TArray<FSSK_AppId> AppIDs;
            for(int32 i = 0; i < int32(Param.m_nNumAppDependencies); i++)
            {
                AppIDs.Add(FSSK_AppId(Param.m_rgAppIDs[i]));
            }
            OnSuccess.Broadcast(Result, Param.m_nPublishedFileId, AppIDs, Param.m_nNumAppDependencies, Param.m_nTotalNumAppDependencies);
        }
    });
    
    SetReadyToDestroy();
    MarkAsGarbage();
}
#endif