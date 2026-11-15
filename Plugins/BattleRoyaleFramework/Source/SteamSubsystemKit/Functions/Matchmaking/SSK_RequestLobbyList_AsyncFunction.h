// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_RequestLobbyList_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRequestLobbyList, int32, LobbiesMatching);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestLobbyList_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, DisplayName="Request Lobby List",meta = (BlueprintInternalUseOnly = "true"), Category= "Steam Subsystem Kit || SDK Functions || Matchmaking")
	static USSK_RequestLobbyList_AsyncFunction* RequestLobbyList();
	
	UPROPERTY(BlueprintAssignable)
	FOnRequestLobbyList OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnRequestLobbyList OnFailure;
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnLobbyListReceived(LobbyMatchList_t* LobbyMatches, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_RequestLobbyList_AsyncFunction, LobbyMatchList_t> CallResult;
#endif
	virtual void Activate() override;

};
