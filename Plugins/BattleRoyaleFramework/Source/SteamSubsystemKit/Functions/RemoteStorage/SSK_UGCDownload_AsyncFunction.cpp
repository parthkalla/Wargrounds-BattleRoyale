// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UGCDownload_AsyncFunction.h"

#include "Async/Async.h"

USSK_UGCDownload_AsyncFunction* USSK_UGCDownload_AsyncFunction::UGCDownload(FSSK_UGCHandle UGCHandle, int32 Priority)
{
	USSK_UGCDownload_AsyncFunction* Node = NewObject<USSK_UGCDownload_AsyncFunction>();
	Node->Var_UGCHandle = UGCHandle;
	Node->Var_Priority = Priority;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_UGCDownload_AsyncFunction::OnUGCDownload(RemoteStorageDownloadUGCResult_t* RemoteStorageDownloadUGCResult, bool bIOFailure)
{
	auto Param = *RemoteStorageDownloadUGCResult;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(static_cast<ESSK_Result>(-1), FSSK_UGCHandle(), 0, FString(), 0, FSSK_SteamId());
		}
		else
		{
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
			FSSK_UGCHandle UGCHandle = FSSK_UGCHandle(Param.m_hFile);
			int32 AppID = Param.m_nAppID;
			FString FileName = UTF8_TO_TCHAR(Param.m_pchFileName);
			int32 Size = Param.m_nSizeInBytes;
			FSSK_SteamId SteamIDOwner = FSSK_SteamId(Param.m_ulSteamIDOwner);
			
			if(Result == ESSK_Result::ResultOK)
			{
				OnSuccess.Broadcast(Result, UGCHandle, AppID, FileName, Size, SteamIDOwner);
			}
			else
			{
				OnFailure.Broadcast(Result, UGCHandle, AppID, FileName, Size, SteamIDOwner);
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_UGCDownload_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamRemoteStorage())
	{
		OnFailure.Broadcast(static_cast<ESSK_Result>(-1), FSSK_UGCHandle(), 0, FString(), 0, FSSK_SteamId());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamRemoteStorage()->UGCDownload(Var_UGCHandle.GetUGCHandle(), Var_Priority);
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(static_cast<ESSK_Result>(-1), FSSK_UGCHandle(), 0, FString(), 0, FSSK_SteamId());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnUGCDownloadCallResult.Set(CallbackHandle, this, &USSK_UGCDownload_AsyncFunction::OnUGCDownload);
#else
	OnFailure.Broadcast(static_cast<ESSK_Result>(-1), FSSK_UGCHandle(), 0, FString(), 0, FSSK_SteamId());
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}