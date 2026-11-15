// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UGCDownloadToLocation_AsyncFunction.h"

#include "Async/Async.h"

USSK_UGCDownloadToLocation_AsyncFunction* USSK_UGCDownloadToLocation_AsyncFunction::UGCDownloadToLocation(FSSK_UGCHandle UGCHandle, const FString& Location, int32 Priority)
{
	USSK_UGCDownloadToLocation_AsyncFunction* Node = NewObject<USSK_UGCDownloadToLocation_AsyncFunction>();
	Node->Var_UGCHandle = UGCHandle;
	Node->Var_Location = Location;
	Node->Var_Priority = Priority;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_UGCDownloadToLocation_AsyncFunction::OnUGCDownloadToLocation(RemoteStorageDownloadUGCResult_t* RemoteStorageDownloadUGCResult, bool bIOFailure)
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

void USSK_UGCDownloadToLocation_AsyncFunction::Activate()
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
	CallbackHandle = SteamRemoteStorage()->UGCDownloadToLocation(Var_UGCHandle.GetUGCHandle(), TCHAR_TO_UTF8(*Var_Location), Var_Priority);
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(static_cast<ESSK_Result>(-1), FSSK_UGCHandle(), 0, FString(), 0, FSSK_SteamId());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnUGCDownloadToLocationCallResult.Set(CallbackHandle, this, &USSK_UGCDownloadToLocation_AsyncFunction::OnUGCDownloadToLocation);
#else
	OnFailure.Broadcast(static_cast<ESSK_Result>(-1), FSSK_UGCHandle(), 0, FString(), 0, FSSK_SteamId());
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}