// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Async/Async.h"
#include "SSK_RemoteStorageSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnRemoteStorageDownloadUGCResult, TEnumAsByte<ESSK_Result>, Result, FSSK_UGCHandle, UGCHandle, int32, AppID, FString, FileName, int32, Size, FSSK_SteamId, SteamIDOwner);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoteStorageFileShareResult, TEnumAsByte<ESSK_Result>, Result, FSSK_UGCHandle, FileHandle, FString, FileName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemoteStorageFileWriteAsyncComplete, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRemoteStorageLocalFileChange);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoteStoragePublishedFileSubscribedComplete, FSSK_PublishedFileId, PublishedFileId, FSSK_AppId, AppID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoteStoragePublishedFileUnsubscribedComplete, FSSK_PublishedFileId, PublishedFileId, FSSK_AppId, AppID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoteStorageSubscribePublishedFileResult, FSSK_PublishedFileId, PublishedFileId, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoteStorageUnsubscribePublishedFileResult, FSSK_PublishedFileId, PublishedFileId, TEnumAsByte<ESSK_Result>, Result);
UCLASS(meta=(DisplayName="Remote Storage"))
class STEAMSUBSYSTEMKIT_API USSK_RemoteStorageSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_RemoteStorageSubsystem();
	~USSK_RemoteStorageSubsystem();
	// Associated Functions: UGCDownload, UGCDownloadToLocation
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStorageDownloadUGCResult OnRemoteStorageDownloadUGCResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStorageFileShareResult OnRemoteStorageFileShareResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStorageFileWriteAsyncComplete OnRemoteStorageFileWriteAsyncComplete;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStoragePublishedFileSubscribedComplete OnRemoteStoragePublishedFileSubscribedComplete;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStoragePublishedFileUnsubscribedComplete OnRemoteStoragePublishedFileUnsubscribedComplete;

	//Called when the user has subscribed to a piece of UGC. Result from ISteamUGC::SubscribeItem.
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStorageSubscribePublishedFileResult OnRemoteStorageSubscribePublishedFileResult;

	//Called when the user has unsubscribed from a piece of UGC. Result from ISteamUGC::UnsubscribeItem.
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStorageUnsubscribePublishedFileResult OnRemoteStorageUnsubscribePublishedFileResult;
	
	/*
	*If a Steam app is flagged for supporting dynamic Steam Cloud sync, and a sync occurs, this callback will be posted to the app if any local files changed.
	*
	*Associated Functions: GetLocalFileChangeCount, GetLocalFileChange
	*/
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	FOnRemoteStorageLocalFileChange OnRemoteStorageLocalFileChange;

private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStorageDownloadUGCResutCallbck, RemoteStorageDownloadUGCResult_t, m_CallbackUGCDownloadResult);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStorageFileShareResultCallback, RemoteStorageFileShareResult_t, m_CallbackFileShareResult);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStorageFileWriteAsyncCompleteCallback, RemoteStorageFileWriteAsyncComplete_t, m_CallbackFileWriteAsyncComplete);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStorageLocalFileChangeCallback, RemoteStorageLocalFileChange_t, m_CallbackLocalFileChange);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStoragePublishedFileSubscribedCompleteCallback, RemoteStoragePublishedFileSubscribed_t, m_CallbackPublishedFileSubscribedComplete);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStoragePublishedFileUnsubscribedCompleteCallback, RemoteStoragePublishedFileUnsubscribed_t, m_CallbackPublishedFileUnsubscribedComplete);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStorageSubscribePublishedFileResultCallback, RemoteStorageSubscribePublishedFileResult_t, m_CallbackSubscribePublishedFileResult);
	STEAM_CALLBACK_MANUAL(USSK_RemoteStorageSubsystem, RemoteStorageUnsubscribePublishedFileResultCallback, RemoteStorageUnsubscribePublishedFileResult_t, m_CallbackUnsubscribePublishedFileResult);
#endif
};