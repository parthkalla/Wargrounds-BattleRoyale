// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_JoinLobby_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnJoinLobby, TEnumAsByte<ESSK_Result>, Result, bool, bLocked, TEnumAsByte<ESSK_ChatRoomEnterResponse>, ChatRoomEnterResponse);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_JoinLobby_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Join Lobby",meta = (BlueprintInternalUseOnly = "true"), Category= "Steam Subsystem Kit || SDK Functions || Matchmaking" )
	static USSK_JoinLobby_AsyncFunction* JoinLobby(FSSK_SteamId LobbyId);
	
	UPROPERTY(BlueprintAssignable)
	FOnJoinLobby OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnJoinLobby OnFailure;
private:
	FSSK_SteamId Var_LobbyId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnLobbyEnter(LobbyEnter_t* LobbyEnter, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_JoinLobby_AsyncFunction, LobbyEnter_t> CallResult;
#endif
};
