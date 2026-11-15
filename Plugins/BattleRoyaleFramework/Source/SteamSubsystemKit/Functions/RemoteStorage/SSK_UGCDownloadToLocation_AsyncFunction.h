// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_UGCDownloadToLocation_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnUGCDownloadToLocationComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_UGCHandle, UGCHandle, int32, AppID, FString, FileName, int32, Size, FSSK_SteamId, SteamIDOwner);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UGCDownloadToLocation_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/*
	Downloads a UGC file to a specified location. A file is downloaded by UGC handle.
	If a valid path is passed the file is saved to that location rather than to the cached UGC folder.
	
	Returns a SteamAPICall_t handle that is watched for the callback RemoteStorageDownloadUGCResult_t.
	*/
	UFUNCTION(BlueprintCallable, DisplayName="UGC Download To Location",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || Remote Storage|| Async")
	static USSK_UGCDownloadToLocation_AsyncFunction* UGCDownloadToLocation(FSSK_UGCHandle UGCHandle, const FString& Location, int32 Priority);

	UPROPERTY(BlueprintAssignable)
	FOnUGCDownloadToLocationComplete OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnUGCDownloadToLocationComplete OnFailure;
private:
	FSSK_UGCHandle Var_UGCHandle;
	FString Var_Location;
	int32 Var_Priority;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnUGCDownloadToLocation(RemoteStorageDownloadUGCResult_t* RemoteStorageDownloadUGCResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_UGCDownloadToLocation_AsyncFunction, RemoteStorageDownloadUGCResult_t> OnUGCDownloadToLocationCallResult;
#endif

};