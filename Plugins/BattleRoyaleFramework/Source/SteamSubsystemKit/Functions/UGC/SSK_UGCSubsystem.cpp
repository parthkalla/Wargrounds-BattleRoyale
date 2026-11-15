// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UGCSubsystem.h"

#include "Async/Async.h"


USSK_UGCSubsystem::USSK_UGCSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackAddAppDependencyResult.Register(this, &USSK_UGCSubsystem::OnAddAppDependencyResultCallback);
	m_CallbackAddUGCDependencyResult.Register(this, &USSK_UGCSubsystem::OnAddUGCDependencyResultCallback);
	m_CallbackCreateItemResult.Register(this, &USSK_UGCSubsystem::OnCreateItemResultCallback);
	m_CallbackDownloadItemResult.Register(this, &USSK_UGCSubsystem::OnDownloadItemResultCallback);
	m_CallbackGetAppDependenciesResult.Register(this, &USSK_UGCSubsystem::OnGetAppDependenciesResultCallback);
	m_CallbackDeleteItemResult.Register(this, &USSK_UGCSubsystem::OnDeleteItemResultCallback);
	m_CallbackGetUserItemVoteResult.Register(this, &USSK_UGCSubsystem::OnGetUserItemVoteResultCallback);
	m_CallbackItemInstalled.Register(this, &USSK_UGCSubsystem::OnItemInstalledCallback);
	m_CallbackRemoveAppDependencyResult.Register(this, &USSK_UGCSubsystem::OnRemoveAppDependencyResultCallback);
	m_CallbackRemoveUGCDependencyResult.Register(this, &USSK_UGCSubsystem::OnRemoveUGCDependencyResultCallback);
	m_CallbackSetUserItemVoteResult.Register(this, &USSK_UGCSubsystem::OnSetUserItemVoteResultCallback);
	m_CallbackStartPlaytimeTrackingResult.Register(this, &USSK_UGCSubsystem::OnStartPlaytimeTrackingResultCallback);
	m_CallbackStopPlaytimeTrackingResult.Register(this, &USSK_UGCSubsystem::OnStopPlaytimeTrackingResultCallback);
	m_CallbackSteamUGCQueryCompleted.Register(this, &USSK_UGCSubsystem::OnSteamUGCQueryCompletedCallback);
	m_CallbackSubmitItemUpdateResult.Register(this, &USSK_UGCSubsystem::OnSubmitItemUpdateResultCallback);
	m_CallbackUserFavoriteItemsListChanged.Register(this, &USSK_UGCSubsystem::OnUserFavoriteItemsListChangedCallback);
	m_CallbackUserSubscribedItemsListChanged.Register(this, &USSK_UGCSubsystem::OnUserSubscribedItemsListChangedCallback);
	m_CallbackWorkshopEULAStatus.Register(this, &USSK_UGCSubsystem::OnWorkshopEULAStatusCallback);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackAddAppDependencyResult.SetGameserverFlag();
	m_CallbackAddUGCDependencyResult.SetGameserverFlag();
	m_CallbackCreateItemResult.SetGameserverFlag();
	m_CallbackDownloadItemResult.SetGameserverFlag();
	m_CallbackGetAppDependenciesResult.SetGameserverFlag();
	m_CallbackDeleteItemResult.SetGameserverFlag();
	m_CallbackGetUserItemVoteResult.SetGameserverFlag();
	m_CallbackItemInstalled.SetGameserverFlag();
	m_CallbackRemoveAppDependencyResult.SetGameserverFlag();
	m_CallbackRemoveUGCDependencyResult.SetGameserverFlag();
	m_CallbackSetUserItemVoteResult.SetGameserverFlag();
	m_CallbackStartPlaytimeTrackingResult.SetGameserverFlag();
	m_CallbackStopPlaytimeTrackingResult.SetGameserverFlag();
	m_CallbackSteamUGCQueryCompleted.SetGameserverFlag();
	m_CallbackSubmitItemUpdateResult.SetGameserverFlag();
	m_CallbackUserFavoriteItemsListChanged.SetGameserverFlag();
	m_CallbackUserSubscribedItemsListChanged.SetGameserverFlag();
	m_CallbackWorkshopEULAStatus.SetGameserverFlag();
}
#endif
}

USSK_UGCSubsystem::~USSK_UGCSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackAddAppDependencyResult.Unregister();
	m_CallbackAddUGCDependencyResult.Unregister();
	m_CallbackCreateItemResult.Unregister();
	m_CallbackDownloadItemResult.Unregister();
	m_CallbackGetAppDependenciesResult.Unregister();
	m_CallbackDeleteItemResult.Unregister();
	m_CallbackGetUserItemVoteResult.Unregister();
	m_CallbackItemInstalled.Unregister();
	m_CallbackRemoveAppDependencyResult.Unregister();
	m_CallbackRemoveUGCDependencyResult.Unregister();
	m_CallbackSetUserItemVoteResult.Unregister();
	m_CallbackStartPlaytimeTrackingResult.Unregister();
	m_CallbackStopPlaytimeTrackingResult.Unregister();
	m_CallbackSteamUGCQueryCompleted.Unregister();
	m_CallbackSubmitItemUpdateResult.Unregister();
	m_CallbackUserFavoriteItemsListChanged.Unregister();
	m_CallbackUserSubscribedItemsListChanged.Unregister();
	m_CallbackWorkshopEULAStatus.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_UGCSubsystem::OnAddAppDependencyResultCallback(AddAppDependencyResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnAddAppDependencyResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_nAppID);
	});
}

void USSK_UGCSubsystem::OnAddUGCDependencyResultCallback(AddUGCDependencyResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnAddUGCDependencyResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_nChildPublishedFileId);
	});
}

void USSK_UGCSubsystem::OnCreateItemResultCallback(CreateItemResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnCreateItemResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_bUserNeedsToAcceptWorkshopLegalAgreement);
	});
}

void USSK_UGCSubsystem::OnDownloadItemResultCallback(DownloadItemResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnDownloadItemResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_unAppID);
	});
}

void USSK_UGCSubsystem::OnGetAppDependenciesResultCallback(GetAppDependenciesResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TArray<FSSK_AppId> AppDependencies;
		for (int32 i = 0; i < int32(Param.m_nNumAppDependencies); i++)
		{
			AppDependencies.Add(Param.m_rgAppIDs[i]);
		}

		OnGetAppDependenciesResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, AppDependencies, Param.m_nNumAppDependencies, Param.m_nTotalNumAppDependencies);
	});
}

void USSK_UGCSubsystem::OnDeleteItemResultCallback(DeleteItemResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnDeleteItemResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId);
	});
}

void USSK_UGCSubsystem::OnGetUserItemVoteResultCallback(GetUserItemVoteResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGetUserItemVoteResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_bVotedUp, Param.m_bVotedDown, Param.m_bVoteSkipped);
	});
}

void USSK_UGCSubsystem::OnItemInstalledCallback(ItemInstalled_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnItemInstalled.Broadcast(Param.m_unAppID, Param.m_nPublishedFileId);
	});
}

void USSK_UGCSubsystem::OnRemoveAppDependencyResultCallback(RemoveAppDependencyResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoveAppDependencyResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_nAppID);
	});
}

void USSK_UGCSubsystem::OnRemoveUGCDependencyResultCallback(RemoveUGCDependencyResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoveUGCDependencyResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_nChildPublishedFileId);
	});
}

void USSK_UGCSubsystem::OnSetUserItemVoteResultCallback(SetUserItemVoteResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnSetUserItemVoteResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_bVoteUp);
	});
}

void USSK_UGCSubsystem::OnStartPlaytimeTrackingResultCallback(StartPlaytimeTrackingResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnStartPlaytimeTrackingResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_UGCSubsystem::OnStopPlaytimeTrackingResultCallback(StopPlaytimeTrackingResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnStopPlaytimeTrackingResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_UGCSubsystem::OnSteamUGCQueryCompletedCallback(SteamUGCQueryCompleted_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnSteamUGCQueryCompleted.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_handle, Param.m_unNumResultsReturned, Param.m_unTotalMatchingResults, Param.m_bCachedData);
	});
}

void USSK_UGCSubsystem::OnSubmitItemUpdateResultCallback(SubmitItemUpdateResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnSubmitItemUpdateResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nPublishedFileId, Param.m_bUserNeedsToAcceptWorkshopLegalAgreement);
	});
}

void USSK_UGCSubsystem::OnUserFavoriteItemsListChangedCallback(UserFavoriteItemsListChanged_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserFavoriteItemsListChanged.Broadcast(Param.m_nPublishedFileId, Param.m_bWasAddRequest, static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_UGCSubsystem::OnUserSubscribedItemsListChangedCallback(UserSubscribedItemsListChanged_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserSubscribedItemsListChanged.Broadcast(Param.m_nAppID);
	});
}

void USSK_UGCSubsystem::OnWorkshopEULAStatusCallback(WorkshopEULAStatus_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnWorkshopEULAStatus.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nAppID, Param.m_unVersion, Param.m_rtAction, Param.m_bAccepted, Param.m_bNeedsAction);
	});
}
#endif