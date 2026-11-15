// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OnlineAsyncTaskManager.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_RequestLANServerList_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRequestLANServerListDelegate, TEnumAsByte<ESSK_MatchMakingServerResponse>, Response, const TArray<FSSK_FoundServers>&, ServerList);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestLANServerList_AsyncFunction : public UBlueprintAsyncActionBase
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	, public ISteamMatchmakingServerListResponse
#endif
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, DisplayName="Request LAN Server List", Category = "Steam Subsystem Kit || SDK Functions || Matchmaking Servers",meta=(BlueprintInternalUseOnly = "true"))
	static USSK_RequestLANServerList_AsyncFunction* RequestLANServerList(FSSK_AppId AppId, float TimeOut = 10.0f);

	UPROPERTY(BlueprintAssignable)
	FRequestLANServerListDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FRequestLANServerListDelegate OnFailure;
	
private:
	FSSK_AppId VarAppId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	virtual void ServerResponded(HServerListRequest hRequest, int iServer) override;
	virtual void ServerFailedToRespond(HServerListRequest hRequest, int iServer) override;
	virtual void RefreshComplete(HServerListRequest hRequest, EMatchMakingServerResponse response) override;
#endif
	double StartTime;
	float Var_TimeOut = 10.0f;
	
};
