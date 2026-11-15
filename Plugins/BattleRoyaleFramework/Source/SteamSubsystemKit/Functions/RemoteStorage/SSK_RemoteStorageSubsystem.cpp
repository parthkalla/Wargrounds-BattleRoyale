// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_RemoteStorageSubsystem.h"


USSK_RemoteStorageSubsystem::USSK_RemoteStorageSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackUGCDownloadResult.Register(this, &USSK_RemoteStorageSubsystem::RemoteStorageDownloadUGCResutCallbck);
	m_CallbackFileShareResult.Register(this, &USSK_RemoteStorageSubsystem::RemoteStorageFileShareResultCallback);
	m_CallbackFileWriteAsyncComplete.Register(this, &USSK_RemoteStorageSubsystem::RemoteStorageFileWriteAsyncCompleteCallback);
	m_CallbackLocalFileChange.Register(this, &USSK_RemoteStorageSubsystem::RemoteStorageLocalFileChangeCallback);
	m_CallbackPublishedFileSubscribedComplete.Register(this, &USSK_RemoteStorageSubsystem::RemoteStoragePublishedFileSubscribedCompleteCallback);
	m_CallbackPublishedFileUnsubscribedComplete.Register(this, &USSK_RemoteStorageSubsystem::RemoteStoragePublishedFileUnsubscribedCompleteCallback);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackUGCDownloadResult.SetGameserverFlag();
	m_CallbackFileShareResult.SetGameserverFlag();
	m_CallbackFileWriteAsyncComplete.SetGameserverFlag();
	m_CallbackLocalFileChange.SetGameserverFlag();
	m_CallbackPublishedFileSubscribedComplete.SetGameserverFlag();
	m_CallbackPublishedFileUnsubscribedComplete.SetGameserverFlag();
}
#endif

}

USSK_RemoteStorageSubsystem::~USSK_RemoteStorageSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackUGCDownloadResult.Unregister();
	m_CallbackFileShareResult.Unregister();
	m_CallbackFileWriteAsyncComplete.Unregister();
	m_CallbackLocalFileChange.Unregister();
	m_CallbackPublishedFileSubscribedComplete.Unregister();
	m_CallbackPublishedFileUnsubscribedComplete.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_RemoteStorageSubsystem::RemoteStorageDownloadUGCResutCallbck(RemoteStorageDownloadUGCResult_t* Callback)
{
	
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStorageDownloadUGCResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_hFile, Param.m_nAppID, FString(Param.m_pchFileName), Param.m_nSizeInBytes, Param.m_ulSteamIDOwner);
	});
}


void USSK_RemoteStorageSubsystem::RemoteStorageFileShareResultCallback(RemoteStorageFileShareResult_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStorageFileShareResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_hFile, FString(Param.m_rgchFilename));
	});
}

void USSK_RemoteStorageSubsystem::RemoteStorageFileWriteAsyncCompleteCallback(RemoteStorageFileWriteAsyncComplete_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStorageFileWriteAsyncComplete.Broadcast(static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_RemoteStorageSubsystem::RemoteStorageLocalFileChangeCallback(RemoteStorageLocalFileChange_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStorageLocalFileChange.Broadcast();
	});
}

void USSK_RemoteStorageSubsystem::RemoteStoragePublishedFileSubscribedCompleteCallback(RemoteStoragePublishedFileSubscribed_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStoragePublishedFileSubscribedComplete.Broadcast(FSSK_PublishedFileId(Param.m_nPublishedFileId), FSSK_AppId(Param.m_nAppID));
	});
}

void USSK_RemoteStorageSubsystem::RemoteStoragePublishedFileUnsubscribedCompleteCallback(RemoteStoragePublishedFileUnsubscribed_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStoragePublishedFileUnsubscribedComplete.Broadcast(FSSK_PublishedFileId(Param.m_nPublishedFileId), FSSK_AppId(Param.m_nAppID));
	});
}

void USSK_RemoteStorageSubsystem::RemoteStorageSubscribePublishedFileResultCallback(RemoteStorageSubscribePublishedFileResult_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStorageSubscribePublishedFileResult.Broadcast(FSSK_PublishedFileId(Param.m_nPublishedFileId), static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_RemoteStorageSubsystem::RemoteStorageUnsubscribePublishedFileResultCallback(RemoteStorageUnsubscribePublishedFileResult_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnRemoteStorageUnsubscribePublishedFileResult.Broadcast(FSSK_PublishedFileId(Param.m_nPublishedFileId), static_cast<ESSK_Result>(Param.m_eResult));
	});
}
#endif