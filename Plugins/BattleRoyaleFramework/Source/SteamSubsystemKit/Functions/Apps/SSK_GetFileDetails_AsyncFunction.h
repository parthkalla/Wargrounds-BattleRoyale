// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_GetFileDetails_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FGetFileDetailsResult, TEnumAsByte<ESSK_Result>, Result, int64, FileSize, const TArray<int32>&, FileHash, int32, Flags);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_GetFileDetails_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintCallable, DisplayName="Get File Details", meta = (BlueprintInternalUseOnly = "true", Keywords="GetFileDetails"), Category="Steam Subsystem Kit || SDK Functions || Apps")
	static USSK_GetFileDetails_AsyncFunction* GetFileDetails(const FString& FileName);
	
	UPROPERTY(BlueprintAssignable)
	FGetFileDetailsResult OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FGetFileDetailsResult OnFailure;
private:
	FString m_FileName;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnGetFileDetails(FileDetailsResult_t* FileDetailsResult, bool bIOFailure);
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_GetFileDetails_AsyncFunction, FileDetailsResult_t> m_Callback;
#endif
};
