// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_FileShare_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoteStorageFileShareComplete, const TEnumAsByte<ESSK_Result>&, Result, const FString&, SharedFile, const FSSK_UGCHandle&, UGCHandle);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_FileShare_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "File Share Async", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	static USSK_FileShare_AsyncFunction* FileShareAsync(const FString& FileName);

	UPROPERTY(BlueprintAssignable)
	FOnRemoteStorageFileShareComplete OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnRemoteStorageFileShareComplete OnFailure;
	
private:
	FString Var_FileName;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnFileShare(RemoteStorageFileShareResult_t* RemoteStorageFileShareResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_FileShare_AsyncFunction, RemoteStorageFileShareResult_t> OnFileShareCallResult;
#endif
	virtual void Activate() override;

};
