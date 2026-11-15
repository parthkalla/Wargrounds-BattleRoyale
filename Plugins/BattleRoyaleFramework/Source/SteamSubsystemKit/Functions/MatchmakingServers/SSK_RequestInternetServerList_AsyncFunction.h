// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineAsyncTaskManager.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_RequestInternetServerList_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRequestInternalServerListDelegate, TEnumAsByte<ESSK_MatchMakingServerResponse>, Response, const TArray<FSSK_FoundServers>&, ServerList);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestInternetServerList_AsyncFunction : public UBlueprintAsyncActionBase
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	, public ISteamMatchmakingServerListResponse
#endif
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, DisplayName="Request Internet Server List", Category = "Steam Subsystem Kit || SDK Functions || Matchmaking Servers",meta=(AutoCreateRefTerm="Filters", BlueprintInternalUseOnly = "true"))
	static USSK_RequestInternetServerList_AsyncFunction* RequestInternetServerList(FSSK_AppId AppId, const TMap<FString, FString>& Filters, float TimeOut = 10.0f);

	UPROPERTY(BlueprintAssignable)
	FRequestInternalServerListDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FRequestInternalServerListDelegate OnFailure;
	
private:
	FSSK_AppId VarAppId;
	TMap<FString, FString> Filters;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	virtual void ServerResponded(HServerListRequest hRequest, int iServer) override;
	virtual void ServerFailedToRespond(HServerListRequest hRequest, int iServer) override;
	virtual void RefreshComplete(HServerListRequest hRequest, EMatchMakingServerResponse response) override;
#endif
	double StartTime;
	float Var_TimeOut = 10.0f;
	
};
