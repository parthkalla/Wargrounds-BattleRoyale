// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_RequestStoreAuthURL_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRequestStoreAuthURL, const FString&, URL);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestStoreAuthURL_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Request Store Auth URL",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || User")
	static USSK_RequestStoreAuthURL_AsyncFunction* RequestStoreAuthURL(const FString& URL);
	
	UPROPERTY(BlueprintAssignable)
	FOnRequestStoreAuthURL OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnRequestStoreAuthURL OnFailure;
private:
	FString m_URL;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnRequestStoreAuthURL(StoreAuthURLResponse_t* StoreAuthURLResponse, bool bIOFailure);
	SteamAPICall_t m_SteamAPICall;
	CCallResult<USSK_RequestStoreAuthURL_AsyncFunction, StoreAuthURLResponse_t> m_Callback;
#endif
};
