// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_UGCLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UGCLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddExcludedTag(FSSK_UGCQueryHandle QueryHandle, const FString& TagName);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddItemKeyValueTag(FSSK_UGCUpdateHandle UpdateHandle, const FString& Key, const FString& Value);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddItemPreviewFile(FSSK_UGCUpdateHandle UpdateHandle, const FString& PreviewFile, TEnumAsByte<ESSK_ItemPreviewType> FileType);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddItemPreviewVideo(FSSK_UGCUpdateHandle UpdateHandle, const FString& VideoID);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddRequiredKeyValueTag(FSSK_UGCUpdateHandle UpdateHandle, const FString& Key, const FString& Value);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddRequiredTag(FSSK_UGCQueryHandle QueryHandle, const FString& TagName);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddRequiredTagGroup(FSSK_UGCQueryHandle QueryHandle, const TArray<FString>& TagNames);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool BInitWorkshopForGameServer(FSSK_DepotId DepotId, const FString& Folder);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static FSSK_UGCQueryHandle CreateQueryAllUGCRequest(TEnumAsByte<ESSK_UGCQuery> QueryType, TEnumAsByte<ESSK_UGCMatchingUGCType> MatchingType, FSSK_AppId CreatorAppID, FSSK_AppId ConsumerAppID, int32 Page);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static FSSK_UGCQueryHandle CreateQueryUGCDetailsRequest(TArray<FSSK_PublishedFileId> PublishedFileIDs);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static FSSK_UGCQueryHandle CreateQueryUserUGCRequest(FSSK_AccountID AccountID, TEnumAsByte<ESSK_UserUGCList> ListType, TEnumAsByte<ESSK_UGCMatchingUGCType> MatchingType, TEnumAsByte<ESSK_UserUGCListSortOrder> SortOrder, FSSK_AppId CreatorAppID, FSSK_AppId ConsumerAppID, int32 Page);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool DownloadItem(FSSK_PublishedFileId PublishedFileId, bool bHighPriority);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetAppDependencies(FSSK_PublishedFileId PublishedFileId);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetItemDownloadInfo(FSSK_PublishedFileId PublishedFileId, int64& BytesDownloaded, int64& BytesTotal);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetItemInstallInfo(FSSK_PublishedFileId PublishedFileId, int64 &SizeOnDisk, FString &Folder, int32 &TimeStamp);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetItemState(FSSK_PublishedFileId PublishedFileId);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static TEnumAsByte<ESSK_ItemUpdateStatus> GetItemUpdateProgress(FSSK_UGCUpdateHandle UpdateHandle, int64& BytesProcessed, int64& BytesTotal);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetNumSubscribedItems();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCAdditionalPreview(FSSK_UGCQueryHandle QueryHandle,int32 Index, int32 PreviewIndex, FString& PreviewURL, FString& OriginalFileName, TEnumAsByte<ESSK_ItemPreviewType>& FileType);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCChildren(FSSK_UGCQueryHandle QueryHandle, int32 Index, TArray<FSSK_PublishedFileId>& PublishedFileIDs, int32 MaxEntries);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetQueryUGCNumTags(FSSK_UGCQueryHandle QueryHandle, int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCTag(FSSK_UGCQueryHandle QueryHandle, int32 Index, int32 TagIndex, FString& TagName);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCTagDisplayName(FSSK_UGCQueryHandle QueryHandle, int32 Index, int32 TagIndex, FString& TagName);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCKeyValueTag(FSSK_UGCQueryHandle QueryHandle, int32 Index, const FString& Key, FString& Value);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetQueryUGCContentDescriptors(FSSK_UGCQueryHandle QueryHandle, int32 Index, TArray<TEnumAsByte<ESSK_UGCContentDescriptorID>>& ContentDescriptors, int32 MaxEntries);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCMetadata(FSSK_UGCQueryHandle QueryHandle, int32 Index, FString& Metadata);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetQueryUGCNumAdditionalPreviews(FSSK_UGCQueryHandle QueryHandle, int32 Index);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetQueryUGCNumKeyValueTags(FSSK_UGCQueryHandle QueryHandle, int32 Index);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCPreviewURL(FSSK_UGCQueryHandle QueryHandle, int32 Index, FString& URL);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCResult(FSSK_UGCQueryHandle QueryHandle, int32 Index, FSSK_SteamUGCDetails& Details);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool GetQueryUGCStatistic(FSSK_UGCQueryHandle QueryHandle, int32 Index, TEnumAsByte<ESSK_ItemStatistic> StatType, int64& Value);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static int32 GetSubscribedItems(TArray<FSSK_PublishedFileId>& PublishedFileIDs, int32 MaxEntries);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool ReleaseQueryUGCRequest(FSSK_UGCQueryHandle QueryHandle);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool RemoveItemKeyValueTags(FSSK_UGCUpdateHandle UpdateHandle, const FString& Key);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool RemoveItemPreview(FSSK_UGCUpdateHandle UpdateHandle, int32 PreviewIndex);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool AddContentDescriptor(FSSK_UGCUpdateHandle UpdateHandle, TEnumAsByte<ESSK_UGCContentDescriptorID> ContentDescriptor);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool RemoveContentDescriptor(FSSK_UGCUpdateHandle UpdateHandle, TEnumAsByte<ESSK_UGCContentDescriptorID> ContentDescriptor);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetAllowCachedResponse(FSSK_UGCQueryHandle QueryHandle, int32 MaxAgeSeconds);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetCloudFileNameFilter(FSSK_UGCQueryHandle QueryHandle, const FString& MatchCloudFileName);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemContent(FSSK_UGCUpdateHandle UpdateHandle, const FString& Content);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemDescription(FSSK_UGCUpdateHandle UpdateHandle, const FString& Description);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemMetadata(FSSK_UGCUpdateHandle UpdateHandle, const FString& Metadata);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemPreview(FSSK_UGCUpdateHandle UpdateHandle, const FString& PreviewFile);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemTags(FSSK_UGCUpdateHandle UpdateHandle, const TArray<FString>& Tags);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemTitle(FSSK_UGCUpdateHandle UpdateHandle, const FString& Title);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemUpdateLanguage(FSSK_UGCUpdateHandle UpdateHandle, const FString& Language);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetItemVisibility(FSSK_UGCUpdateHandle UpdateHandle, TEnumAsByte<ESSK_RemoteStoragePublishedFileVisibility> Visibility);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetLanguage(FSSK_UGCQueryHandle QueryHandle, const FString& Language);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetMatchAnyTag(FSSK_UGCQueryHandle QueryHandle, bool bMatchAnyTag);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetRankedByTrendDays(FSSK_UGCQueryHandle QueryHandle, int32 Days);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnAdditionalPreviews(FSSK_UGCQueryHandle QueryHandle, bool bReturnAdditionalPreviews);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnChildren(FSSK_UGCQueryHandle QueryHandle, bool bReturnChildren);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnKeyValueTags(FSSK_UGCQueryHandle QueryHandle, bool bReturnKeyValueTags);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnLongDescription(FSSK_UGCQueryHandle QueryHandle, bool bReturnLongDescription);
	
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnMetadata(FSSK_UGCQueryHandle QueryHandle, bool bReturnMetadata);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnOnlyIDs(FSSK_UGCQueryHandle QueryHandle, bool bReturnOnlyIDs);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnPlaytimeStats(FSSK_UGCQueryHandle QueryHandle, int32 Days);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetReturnTotalOnly(FSSK_UGCQueryHandle QueryHandle, bool bReturnTotalOnly);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetSearchText(FSSK_UGCQueryHandle QueryHandle, const FString& SearchText);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool SetUserItemVote(FSSK_PublishedFileId PublishedFileId, bool bVoteUp);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static FSSK_UGCUpdateHandle StartItemUpdate(FSSK_AppId AppID, FSSK_PublishedFileId PublishedFileID);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static void SuspendDownloads(bool bSuspend);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool UpdateItemPreviewFile(FSSK_UGCUpdateHandle UpdateHandle, int32 PreviewIndex, const FString& PreviewFile);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool UpdateItemPreviewVideo(FSSK_UGCUpdateHandle UpdateHandle, int32 PreviewIndex, const FString& VideoID);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | SDK Functions | UGC")
	static bool ShowWorkshopEULA();
	







	
};
