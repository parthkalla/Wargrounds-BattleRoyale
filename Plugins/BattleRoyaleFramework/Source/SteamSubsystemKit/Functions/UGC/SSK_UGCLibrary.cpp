// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UGCLibrary.h"

bool USSK_UGCLibrary::AddExcludedTag(FSSK_UGCQueryHandle QueryHandle, const FString& TagName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->AddExcludedTag(QueryHandle.GetUGCQueryHandle(), TCHAR_TO_UTF8(*TagName));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddItemKeyValueTag(FSSK_UGCUpdateHandle UpdateHandle, const FString& Key, const FString& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->AddItemKeyValueTag(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Key), TCHAR_TO_UTF8(*Value));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddItemPreviewFile(FSSK_UGCUpdateHandle UpdateHandle, const FString& PreviewFile,
	TEnumAsByte<ESSK_ItemPreviewType> FileType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->AddItemPreviewFile(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*PreviewFile), static_cast<EItemPreviewType>(FileType.GetValue()));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddItemPreviewVideo(FSSK_UGCUpdateHandle UpdateHandle, const FString& VideoID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->AddItemPreviewVideo(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*VideoID));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddRequiredKeyValueTag(FSSK_UGCUpdateHandle UpdateHandle, const FString& Key, const FString& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->AddRequiredKeyValueTag(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Key), TCHAR_TO_UTF8(*Value));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddRequiredTag(FSSK_UGCQueryHandle QueryHandle, const FString& TagName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->AddRequiredTag(QueryHandle.GetUGCQueryHandle(), TCHAR_TO_UTF8(*TagName));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddRequiredTagGroup(FSSK_UGCQueryHandle QueryHandle, const TArray<FString>& TagNames)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	
	if(TagNames.Num() == 0)
	{
		return SteamUGC()->AddRequiredTagGroup(QueryHandle.GetUGCQueryHandle(), nullptr);
	}
	
	// Store persistent strings to avoid dangling pointers
	TArray<FString> PersistentTagNames;
	TArray<const char*> TagNamesArray;
	
	for(const FString& TagName : TagNames)
	{
		PersistentTagNames.Add(TagName); // Keep the FString alive
		TagNamesArray.Add(TCHAR_TO_UTF8(*PersistentTagNames.Last()));
	}
	
	SteamParamStringArray_t ParamArray;
	ParamArray.m_ppStrings = TagNamesArray.GetData();
	ParamArray.m_nNumStrings = TagNamesArray.Num();
	
	return SteamUGC()->AddRequiredTagGroup(QueryHandle.GetUGCQueryHandle(), &ParamArray);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::BInitWorkshopForGameServer(FSSK_DepotId DepotId, const FString& Folder)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->BInitWorkshopForGameServer(DepotId.GetDepotID(), TCHAR_TO_UTF8(*Folder));
#else
	return false;
#endif
}

FSSK_UGCQueryHandle USSK_UGCLibrary::CreateQueryAllUGCRequest(TEnumAsByte<ESSK_UGCQuery> QueryType,
	TEnumAsByte<ESSK_UGCMatchingUGCType> MatchingType, FSSK_AppId CreatorAppID, FSSK_AppId ConsumerAppID, int32 Page)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return FSSK_UGCQueryHandle();
	}
	return FSSK_UGCQueryHandle(SteamUGC()->CreateQueryAllUGCRequest(static_cast<EUGCQuery>(QueryType.GetValue()), static_cast<EUGCMatchingUGCType>(MatchingType.GetValue()), CreatorAppID.GetAppID(), ConsumerAppID.GetAppID(), Page));
#else
	return FSSK_UGCQueryHandle();
#endif
}

FSSK_UGCQueryHandle USSK_UGCLibrary::CreateQueryUGCDetailsRequest(TArray<FSSK_PublishedFileId> PublishedFileIDs)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return FSSK_UGCQueryHandle();
	}
	TArray<PublishedFileId_t> PublishedFileIDsArray;
	for(const FSSK_PublishedFileId& PublishedFileID : PublishedFileIDs)
	{
		PublishedFileIDsArray.Add(PublishedFileID.GetPublishedFileId());
	}
	return SteamUGC()->CreateQueryUGCDetailsRequest(PublishedFileIDsArray.GetData(), PublishedFileIDsArray.Num());
#else
	return FSSK_UGCQueryHandle();
#endif
}

FSSK_UGCQueryHandle USSK_UGCLibrary::CreateQueryUserUGCRequest(FSSK_AccountID AccountID,
	TEnumAsByte<ESSK_UserUGCList> ListType, TEnumAsByte<ESSK_UGCMatchingUGCType> MatchingType,
	TEnumAsByte<ESSK_UserUGCListSortOrder> SortOrder, FSSK_AppId CreatorAppID, FSSK_AppId ConsumerAppID, int32 Page)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return FSSK_UGCQueryHandle();
	}
	return SteamUGC()->CreateQueryUserUGCRequest(AccountID.GetAccountID(), static_cast<EUserUGCList>(ListType.GetValue()), static_cast<EUGCMatchingUGCType>(MatchingType.GetValue()), static_cast<EUserUGCListSortOrder>(SortOrder.GetValue()), CreatorAppID.GetAppID(), ConsumerAppID.GetAppID(), Page);
#else
	return FSSK_UGCQueryHandle();
#endif
}

bool USSK_UGCLibrary::DownloadItem(FSSK_PublishedFileId PublishedFileId, bool bHighPriority)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->DownloadItem(PublishedFileId.GetPublishedFileId(), bHighPriority);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetAppDependencies(FSSK_PublishedFileId PublishedFileId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	SteamUGC()->GetAppDependencies(PublishedFileId.GetPublishedFileId());
	return true;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetItemDownloadInfo(FSSK_PublishedFileId PublishedFileId, int64& BytesDownloaded,
	int64& BytesTotal)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	uint64 BytesDownloaded64;
	uint64 BytesTotal64;
	bool bResult = SteamUGC()->GetItemDownloadInfo(PublishedFileId.GetPublishedFileId(), &BytesDownloaded64, &BytesTotal64);
	BytesDownloaded = BytesDownloaded64;
	BytesTotal = BytesTotal64;
	return bResult;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetItemInstallInfo(FSSK_PublishedFileId PublishedFileId, int64& SizeOnDisk, FString& Folder,
	int32& TimeStamp)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	uint64 SizeOnDisk64;
	char FolderBuffer[1024];
	uint32 TimeStamp32;
	bool bResult = SteamUGC()->GetItemInstallInfo(PublishedFileId.GetPublishedFileId(), &SizeOnDisk64, FolderBuffer, 1024, &TimeStamp32);
	SizeOnDisk = SizeOnDisk64;
	Folder = FString(UTF8_TO_TCHAR(FolderBuffer));
	TimeStamp = TimeStamp32;
	return bResult;
#else
	return false;
#endif
}

int32 USSK_UGCLibrary::GetItemState(FSSK_PublishedFileId PublishedFileId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
	return SteamUGC()->GetItemState(PublishedFileId.GetPublishedFileId());
#else
	return 0;
#endif
}

TEnumAsByte<ESSK_ItemUpdateStatus> USSK_UGCLibrary::GetItemUpdateProgress(FSSK_UGCUpdateHandle UpdateHandle,
	int64& BytesProcessed, int64& BytesTotal)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return ESSK_ItemUpdateStatus::ItemUpdateStatusInvalid;
	}
	uint64 BytesProcessed64;
	uint64 BytesTotal64;
	EItemUpdateStatus Status = SteamUGC()->GetItemUpdateProgress(UpdateHandle.GetUGCUpdateHandle(), &BytesProcessed64, &BytesTotal64);
	BytesProcessed = BytesProcessed64;
	BytesTotal = BytesTotal64;
	return static_cast<ESSK_ItemUpdateStatus>(Status);
#else
	return ESSK_ItemUpdateStatus::ItemUpdateStatusInvalid;
#endif
}

int32 USSK_UGCLibrary::GetNumSubscribedItems()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
	return SteamUGC()->GetNumSubscribedItems();
#else
	return 0;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCAdditionalPreview(FSSK_UGCQueryHandle QueryHandle,int32 Index, int32 PreviewIndex,
	FString& PreviewURL, FString& OriginalFileName, TEnumAsByte<ESSK_ItemPreviewType>& FileType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	char PreviewURLBuffer[1024];
	char OriginalFileNameBuffer[1024];
	EItemPreviewType FileTypeValue;
	bool bResult = SteamUGC()->GetQueryUGCAdditionalPreview(QueryHandle.GetUGCQueryHandle(),Index, PreviewIndex, PreviewURLBuffer, 1024, OriginalFileNameBuffer, 1024, &FileTypeValue);
	PreviewURL = FString(UTF8_TO_TCHAR(PreviewURLBuffer));
	OriginalFileName = FString(UTF8_TO_TCHAR(OriginalFileNameBuffer));
	FileType = static_cast<ESSK_ItemPreviewType>(FileTypeValue);
	return bResult;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCChildren(FSSK_UGCQueryHandle QueryHandle, int32 Index,
	TArray<FSSK_PublishedFileId>& PublishedFileIDs, int32 MaxEntries)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	PublishedFileId_t PublishedFileIDsArray[50];
	bool NumEntries = SteamUGC()->GetQueryUGCChildren(QueryHandle.GetUGCQueryHandle(), Index, PublishedFileIDsArray, MaxEntries);
	for(int32 i = 0; i < MaxEntries; i++)
	{
		PublishedFileIDs.Add(FSSK_PublishedFileId(PublishedFileIDsArray[i]));
	}
	return NumEntries;
#else
	return false;
#endif
}

int32 USSK_UGCLibrary::GetQueryUGCNumTags(FSSK_UGCQueryHandle QueryHandle, int32 Index)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
	return SteamUGC()->GetQueryUGCNumTags(QueryHandle.GetUGCQueryHandle(), Index);
#else
	return 0;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCTag(FSSK_UGCQueryHandle QueryHandle, int32 Index, int32 TagIndex, FString& TagName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	char TagNameBuffer[1024];
	bool bResult = SteamUGC()->GetQueryUGCTag(QueryHandle.GetUGCQueryHandle(), Index, TagIndex, TagNameBuffer, 1024);
	TagName = FString(UTF8_TO_TCHAR(TagNameBuffer));
	return bResult;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCTagDisplayName(FSSK_UGCQueryHandle QueryHandle, int32 Index, int32 TagIndex,
	FString& TagName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	char TagNameBuffer[1024];
	bool bResult = SteamUGC()->GetQueryUGCTagDisplayName(QueryHandle.GetUGCQueryHandle(), Index, TagIndex, TagNameBuffer, 1024);
	TagName = FString(UTF8_TO_TCHAR(TagNameBuffer));
	return bResult;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCKeyValueTag(FSSK_UGCQueryHandle QueryHandle, int32 Index, const FString& Key,
	FString& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	char ValueBuffer[1024];
	bool bResult = SteamUGC()->GetQueryUGCKeyValueTag(QueryHandle.GetUGCQueryHandle(), Index, TCHAR_TO_UTF8(*Key), ValueBuffer, 1024);
	Value = FString(UTF8_TO_TCHAR(ValueBuffer));
	return bResult;
#else
	return false;
#endif
}

int32 USSK_UGCLibrary::GetQueryUGCContentDescriptors(FSSK_UGCQueryHandle QueryHandle, int32 Index,
	TArray<TEnumAsByte<ESSK_UGCContentDescriptorID>>& ContentDescriptors, int32 MaxEntries)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
#if WITH_ENGINE_STEAM
	return 0;
#else
	EUGCContentDescriptorID ContentDescriptorsArray[50];
	int32 NumEntries = SteamUGC()->GetQueryUGCContentDescriptors(QueryHandle.GetUGCQueryHandle(), Index, ContentDescriptorsArray, MaxEntries);
	for(int32 i = 0; i < NumEntries; i++)
	{
		ContentDescriptors.Add(static_cast<ESSK_UGCContentDescriptorID>(ContentDescriptorsArray[i]));
	}
	return NumEntries;
#endif
#else
	return 0;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCMetadata(FSSK_UGCQueryHandle QueryHandle, int32 Index, FString& Metadata)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	char MetadataBuffer[1024];
	bool bResult = SteamUGC()->GetQueryUGCMetadata(QueryHandle.GetUGCQueryHandle(), Index, MetadataBuffer, 1024);
	Metadata = FString(UTF8_TO_TCHAR(MetadataBuffer));
	return bResult;
#else
	return false;
#endif
}

int32 USSK_UGCLibrary::GetQueryUGCNumAdditionalPreviews(FSSK_UGCQueryHandle QueryHandle, int32 Index)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
	return SteamUGC()->GetQueryUGCNumAdditionalPreviews(QueryHandle.GetUGCQueryHandle(), Index);
#else
	return 0;
#endif
}

int32 USSK_UGCLibrary::GetQueryUGCNumKeyValueTags(FSSK_UGCQueryHandle QueryHandle, int32 Index)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
	return SteamUGC()->GetQueryUGCNumKeyValueTags(QueryHandle.GetUGCQueryHandle(), Index);
#else
	return 0;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCPreviewURL(FSSK_UGCQueryHandle QueryHandle, int32 Index, FString& URL)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	char URLBuffer[1024];
	bool bResult = SteamUGC()->GetQueryUGCPreviewURL(QueryHandle.GetUGCQueryHandle(), Index, URLBuffer, 1024);
	URL = FString(UTF8_TO_TCHAR(URLBuffer));
	return bResult;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCResult(FSSK_UGCQueryHandle QueryHandle, int32 Index, FSSK_SteamUGCDetails& Details)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	SteamUGCDetails_t SteamDetails;
	bool bResult = SteamUGC()->GetQueryUGCResult(QueryHandle.GetUGCQueryHandle(), Index, &SteamDetails);
	Details = SteamDetails;
	return bResult;
#else
	return false;
#endif
}

bool USSK_UGCLibrary::GetQueryUGCStatistic(FSSK_UGCQueryHandle QueryHandle, int32 Index,
	TEnumAsByte<ESSK_ItemStatistic> StatType, int64& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	uint64 Value64;
	bool bResult = SteamUGC()->GetQueryUGCStatistic(QueryHandle.GetUGCQueryHandle(), Index, static_cast<EItemStatistic>(StatType.GetValue()), &Value64);
	Value = Value64;
	return bResult;
#else
	return false;
#endif
}

int32 USSK_UGCLibrary::GetSubscribedItems(TArray<FSSK_PublishedFileId>& PublishedFileIDs, int32 MaxEntries)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return 0;
	}
	// Clamp MaxEntries to a reasonable value to prevent excessive memory allocation
	// Steam API accepts uint32 (up to ~4.2 billion), but we use a practical safety limit
	// Most users have < 1000 subscribed items, but we allow up to 10000 for edge cases
	const int32 ClampedMaxEntries = FMath::Clamp(MaxEntries, 0, 10000);
	
	// Use dynamic array instead of fixed-size array to prevent buffer overflow
	TArray<PublishedFileId_t> PublishedFileIDsArray;
	PublishedFileIDsArray.SetNum(ClampedMaxEntries);
	
	int32 NumEntries = SteamUGC()->GetSubscribedItems(PublishedFileIDsArray.GetData(), ClampedMaxEntries);
	
	// Only process the number of entries actually returned by Steam
	for(int32 i = 0; i < NumEntries && i < ClampedMaxEntries; i++)
	{
		PublishedFileIDs.Add(FSSK_PublishedFileId(PublishedFileIDsArray[i]));
	}
	return NumEntries;
#else
	return 0;
#endif
}

bool USSK_UGCLibrary::ReleaseQueryUGCRequest(FSSK_UGCQueryHandle QueryHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->ReleaseQueryUGCRequest(QueryHandle.GetUGCQueryHandle());
#else
	return false;
#endif
}

bool USSK_UGCLibrary::RemoveItemKeyValueTags(FSSK_UGCUpdateHandle UpdateHandle, const FString& Key)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->RemoveItemKeyValueTags(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Key));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::RemoveItemPreview(FSSK_UGCUpdateHandle UpdateHandle, int32 PreviewIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->RemoveItemPreview(UpdateHandle.GetUGCUpdateHandle(), PreviewIndex);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::AddContentDescriptor(FSSK_UGCUpdateHandle UpdateHandle,
	TEnumAsByte<ESSK_UGCContentDescriptorID> ContentDescriptor)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
#if !WITH_ENGINE_STEAM
	return SteamUGC()->AddContentDescriptor(UpdateHandle.GetUGCUpdateHandle(), static_cast<EUGCContentDescriptorID>(ContentDescriptor.GetValue()));
#else
	return false;
#endif
#else
	return false;
#endif
}

bool USSK_UGCLibrary::RemoveContentDescriptor(FSSK_UGCUpdateHandle UpdateHandle,
	TEnumAsByte<ESSK_UGCContentDescriptorID> ContentDescriptor)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
#if !WITH_ENGINE_STEAM
	return SteamUGC()->RemoveContentDescriptor(UpdateHandle.GetUGCUpdateHandle(), static_cast<EUGCContentDescriptorID>(ContentDescriptor.GetValue()));
#else
	return false;
#endif
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetAllowCachedResponse(FSSK_UGCQueryHandle QueryHandle, int32 MaxAgeSeconds)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetAllowCachedResponse(QueryHandle.GetUGCQueryHandle(), MaxAgeSeconds);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetCloudFileNameFilter(FSSK_UGCQueryHandle QueryHandle, const FString& MatchCloudFileName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetCloudFileNameFilter(QueryHandle.GetUGCQueryHandle(), TCHAR_TO_UTF8(*MatchCloudFileName));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetItemContent(FSSK_UGCUpdateHandle UpdateHandle, const FString& Content)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemContent(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Content));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetItemDescription(FSSK_UGCUpdateHandle UpdateHandle, const FString& Description)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemDescription(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Description));
#else
	return false;
#endif
}	

bool USSK_UGCLibrary::SetItemMetadata(FSSK_UGCUpdateHandle UpdateHandle, const FString& Metadata)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemMetadata(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Metadata));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetItemPreview(FSSK_UGCUpdateHandle UpdateHandle, const FString& PreviewFile)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemPreview(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*PreviewFile));
#else
	return false;
#endif
}
bool USSK_UGCLibrary::SetItemTags(FSSK_UGCUpdateHandle UpdateHandle, const TArray<FString>& Tags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	
	if(Tags.Num() == 0)
	{
		return SteamUGC()->SetItemTags(UpdateHandle.GetUGCUpdateHandle(), nullptr);
	}
	
	// Store persistent strings to avoid dangling pointers
	TArray<FString> PersistentTags;
	TArray<const char*> TagsArray;
	
	for(const FString& Tag : Tags)
	{
		PersistentTags.Add(Tag); // Keep the FString alive
		TagsArray.Add(TCHAR_TO_UTF8(*PersistentTags.Last()));
	}
	
	SteamParamStringArray_t ParamArray;
	ParamArray.m_ppStrings = TagsArray.GetData();
	ParamArray.m_nNumStrings = TagsArray.Num();
	
	return SteamUGC()->SetItemTags(UpdateHandle.GetUGCUpdateHandle(), &ParamArray);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetItemTitle(FSSK_UGCUpdateHandle UpdateHandle, const FString& Title)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemTitle(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Title));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetItemUpdateLanguage(FSSK_UGCUpdateHandle UpdateHandle, const FString& Language)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemUpdateLanguage(UpdateHandle.GetUGCUpdateHandle(), TCHAR_TO_UTF8(*Language));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetItemVisibility(FSSK_UGCUpdateHandle UpdateHandle,
	TEnumAsByte<ESSK_RemoteStoragePublishedFileVisibility> Visibility)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetItemVisibility(UpdateHandle.GetUGCUpdateHandle(), static_cast<ERemoteStoragePublishedFileVisibility>(Visibility.GetValue()));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetLanguage(FSSK_UGCQueryHandle QueryHandle, const FString& Language)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetLanguage(QueryHandle.GetUGCQueryHandle(), TCHAR_TO_UTF8(*Language));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetMatchAnyTag(FSSK_UGCQueryHandle QueryHandle, bool bMatchAnyTag)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetMatchAnyTag(QueryHandle.GetUGCQueryHandle(), bMatchAnyTag);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetRankedByTrendDays(FSSK_UGCQueryHandle QueryHandle, int32 Days)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetRankedByTrendDays(QueryHandle.GetUGCQueryHandle(), Days);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnAdditionalPreviews(FSSK_UGCQueryHandle QueryHandle, bool bReturnAdditionalPreviews)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnAdditionalPreviews(QueryHandle.GetUGCQueryHandle(), bReturnAdditionalPreviews);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnChildren(FSSK_UGCQueryHandle QueryHandle, bool bReturnChildren)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnChildren(QueryHandle.GetUGCQueryHandle(), bReturnChildren);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnKeyValueTags(FSSK_UGCQueryHandle QueryHandle, bool bReturnKeyValueTags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnKeyValueTags(QueryHandle.GetUGCQueryHandle(), bReturnKeyValueTags);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnLongDescription(FSSK_UGCQueryHandle QueryHandle, bool bReturnLongDescription)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnLongDescription(QueryHandle.GetUGCQueryHandle(), bReturnLongDescription);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnMetadata(FSSK_UGCQueryHandle QueryHandle, bool bReturnMetadata)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnMetadata(QueryHandle.GetUGCQueryHandle(), bReturnMetadata);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnOnlyIDs(FSSK_UGCQueryHandle QueryHandle, bool bReturnOnlyIDs)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnOnlyIDs(QueryHandle.GetUGCQueryHandle(), bReturnOnlyIDs);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnPlaytimeStats(FSSK_UGCQueryHandle QueryHandle, int32 Days)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnPlaytimeStats(QueryHandle.GetUGCQueryHandle(), Days);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetReturnTotalOnly(FSSK_UGCQueryHandle QueryHandle, bool bReturnTotalOnly)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetReturnTotalOnly(QueryHandle.GetUGCQueryHandle(), bReturnTotalOnly);
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetSearchText(FSSK_UGCQueryHandle QueryHandle, const FString& SearchText)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->SetSearchText(QueryHandle.GetUGCQueryHandle(), TCHAR_TO_UTF8(*SearchText));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::SetUserItemVote(FSSK_PublishedFileId PublishedFileId, bool bVoteUp)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	SteamUGC()->SetUserItemVote(PublishedFileId.GetPublishedFileId(), bVoteUp);
	return true;
	
#else
	return false;
#endif
}

FSSK_UGCUpdateHandle USSK_UGCLibrary::StartItemUpdate(FSSK_AppId AppID, FSSK_PublishedFileId PublishedFileID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return FSSK_UGCUpdateHandle();
	}
	return SteamUGC()->StartItemUpdate(AppID.GetAppID(), PublishedFileID.GetPublishedFileId());
#else
	return FSSK_UGCUpdateHandle();
#endif
}

void USSK_UGCLibrary::SuspendDownloads(bool bSuspend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return;
	}
	SteamUGC()->SuspendDownloads(bSuspend);
#endif
}

bool USSK_UGCLibrary::UpdateItemPreviewFile(FSSK_UGCUpdateHandle UpdateHandle, int32 PreviewIndex,
	const FString& PreviewFile)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->UpdateItemPreviewFile(UpdateHandle.GetUGCUpdateHandle(), PreviewIndex, TCHAR_TO_UTF8(*PreviewFile));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::UpdateItemPreviewVideo(FSSK_UGCUpdateHandle UpdateHandle, int32 PreviewIndex,
	const FString& VideoID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->UpdateItemPreviewVideo(UpdateHandle.GetUGCUpdateHandle(), PreviewIndex, TCHAR_TO_UTF8(*VideoID));
#else
	return false;
#endif
}

bool USSK_UGCLibrary::ShowWorkshopEULA()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamUGC())
	{
		return false;
	}
	return SteamUGC()->ShowWorkshopEULA();
#else
	return false;
#endif
}