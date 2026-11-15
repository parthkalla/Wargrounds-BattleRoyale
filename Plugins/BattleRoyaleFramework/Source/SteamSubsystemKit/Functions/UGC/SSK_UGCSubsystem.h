// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_UGCSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAddAppDependencyResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, FSSK_AppId, AppId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAddUGCDependencyResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, FSSK_PublishedFileId, ChildPublishedFileId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCreateItemResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, UserNeedsToAcceptWorkshopLegalAgreement);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDownloadItemResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, FSSK_AppId, AppId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnGetAppDependenciesResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, TArray<FSSK_AppId>, AppDependencies, int32, NumAppDependencies, int32, TotalNumAppDependencies);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDeleteItemResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnGetUserItemVoteResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, VotedUp, bool, VotedDown, bool, VotedSkipper);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemInstalled, FSSK_PublishedFileId, PublishedFileId, FSSK_AppId, AppId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoveAppDependencyResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, FSSK_AppId, AppId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoveUGCDependencyResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, FSSK_PublishedFileId, ChildPublishedFileId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSetUserItemVoteResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, VotedUp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStartPlaytimeTrackingResult, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnSteamUGCQueryCompleted, TEnumAsByte<ESSK_Result>, Result, FSSK_UGCQueryHandle, UGCQueryHandle, int32, NumResultsReturned, int32, TotalMatchingResults, bool, bCachedData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStopPlaytimeTrackingResult, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSubmitItemUpdateResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, bUserNeedsToAcceptWorkshopLegalAgreement);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnUserFavoriteItemsListChanged, FSSK_PublishedFileId, PublishedFileId, bool, bWasAddRequest, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUserSubscribedItemsListChanged, FSSK_AppId, AppId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnWorkshopEULAStatus, TEnumAsByte<ESSK_Result>, Result, FSSK_AppId, AppId, int32, Version, int32, ActionTime, bool, bAccepted, bool, bNeedsToAccept);


UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UGCSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_UGCSubsystem();
	~USSK_UGCSubsystem();
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnAddAppDependencyResult OnAddAppDependencyResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnAddUGCDependencyResult OnAddUGCDependencyResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnCreateItemResult OnCreateItemResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnDownloadItemResult OnDownloadItemResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnGetAppDependenciesResult OnGetAppDependenciesResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnDeleteItemResult OnDeleteItemResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnGetUserItemVoteResult OnGetUserItemVoteResult;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnItemInstalled OnItemInstalled;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnRemoveAppDependencyResult OnRemoveAppDependencyResult;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnRemoveUGCDependencyResult OnRemoveUGCDependencyResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnSetUserItemVoteResult OnSetUserItemVoteResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnStartPlaytimeTrackingResult OnStartPlaytimeTrackingResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnSteamUGCQueryCompleted OnSteamUGCQueryCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnStopPlaytimeTrackingResult OnStopPlaytimeTrackingResult;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnSubmitItemUpdateResult OnSubmitItemUpdateResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnUserFavoriteItemsListChanged OnUserFavoriteItemsListChanged;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnUserSubscribedItemsListChanged OnUserSubscribedItemsListChanged;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || UGC")
	FOnWorkshopEULAStatus OnWorkshopEULAStatus;
private:
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnAddAppDependencyResultCallback, AddAppDependencyResult_t, m_CallbackAddAppDependencyResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnAddUGCDependencyResultCallback, AddUGCDependencyResult_t, m_CallbackAddUGCDependencyResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnCreateItemResultCallback, CreateItemResult_t, m_CallbackCreateItemResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnDownloadItemResultCallback, DownloadItemResult_t, m_CallbackDownloadItemResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnGetAppDependenciesResultCallback, GetAppDependenciesResult_t, m_CallbackGetAppDependenciesResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnDeleteItemResultCallback, DeleteItemResult_t, m_CallbackDeleteItemResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnGetUserItemVoteResultCallback, GetUserItemVoteResult_t, m_CallbackGetUserItemVoteResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnItemInstalledCallback, ItemInstalled_t, m_CallbackItemInstalled);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnRemoveAppDependencyResultCallback, RemoveAppDependencyResult_t, m_CallbackRemoveAppDependencyResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnRemoveUGCDependencyResultCallback, RemoveUGCDependencyResult_t, m_CallbackRemoveUGCDependencyResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnSetUserItemVoteResultCallback, SetUserItemVoteResult_t, m_CallbackSetUserItemVoteResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnStartPlaytimeTrackingResultCallback, StartPlaytimeTrackingResult_t, m_CallbackStartPlaytimeTrackingResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnSteamUGCQueryCompletedCallback, SteamUGCQueryCompleted_t, m_CallbackSteamUGCQueryCompleted);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnStopPlaytimeTrackingResultCallback, StopPlaytimeTrackingResult_t, m_CallbackStopPlaytimeTrackingResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnSubmitItemUpdateResultCallback, SubmitItemUpdateResult_t, m_CallbackSubmitItemUpdateResult);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnUserFavoriteItemsListChangedCallback, UserFavoriteItemsListChanged_t, m_CallbackUserFavoriteItemsListChanged);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnUserSubscribedItemsListChangedCallback, UserSubscribedItemsListChanged_t, m_CallbackUserSubscribedItemsListChanged);
	STEAM_CALLBACK_MANUAL(USSK_UGCSubsystem, OnWorkshopEULAStatusCallback, WorkshopEULAStatus_t, m_CallbackWorkshopEULAStatus);
#endif
};
