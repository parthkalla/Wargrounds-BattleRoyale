// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_UGCDownload_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnUGCDownloadComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_UGCHandle, UGCHandle, int32, AppID, FString, FileName, int32, Size, FSSK_SteamId, SteamIDOwner);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UGCDownload_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/*
	Downloads a UGC file. A file is downloaded by UGC handle.
	Priority and cubUncompressedFileSize are available on the file page of the UGC item and are passed in so 
	Steam can prioritize downloads and display progress to the user. Be sure to pass the uncompress file size 
	even if it's the same as the compressed file size.
	
	Returns a SteamAPICall_t handle that is watched for the callback RemoteStorageDownloadUGCResult_t.
	*/
	UFUNCTION(BlueprintCallable, DisplayName="UGC Download",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || Remote Storage|| Async")
	static USSK_UGCDownload_AsyncFunction* UGCDownload(FSSK_UGCHandle UGCHandle, int32 Priority);

	UPROPERTY(BlueprintAssignable)
	FOnUGCDownloadComplete OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnUGCDownloadComplete OnFailure;
private:
	FSSK_UGCHandle Var_UGCHandle;
	int32 Var_Priority;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnUGCDownload(RemoteStorageDownloadUGCResult_t* RemoteStorageDownloadUGCResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_UGCDownload_AsyncFunction, RemoteStorageDownloadUGCResult_t> OnUGCDownloadCallResult;
#endif

};