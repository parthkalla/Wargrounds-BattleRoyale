// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_FileWriteAsync_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFileWriteAsyncComplete, const TEnumAsByte<ESSK_Result>&, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_FileWriteAsync_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "File Write Async", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || Remote Storage")
	static USSK_FileWriteAsync_AsyncFunction* FileWriteAsync(const FString& FileName, const TArray<uint8>& FileData);

	UPROPERTY(BlueprintAssignable)
	FOnFileWriteAsyncComplete OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnFileWriteAsyncComplete OnFailure;
private:
	FString Var_FileName;
	TArray<uint8> Var_FileData;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnFileWriteAsyncComplete(RemoteStorageFileWriteAsyncComplete_t* RemoteStorageFileWriteAsyncComplete, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_FileWriteAsync_AsyncFunction, RemoteStorageFileWriteAsyncComplete_t> OnFileWriteAsyncCallResult;
#endif
};
