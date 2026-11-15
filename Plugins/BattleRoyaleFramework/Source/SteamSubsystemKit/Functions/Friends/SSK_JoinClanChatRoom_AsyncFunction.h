// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_FriendsLibrary.h"
#include "SSK_SharedFile.h"
#include "SSK_JoinClanChatRoom_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FJoinClanChatRoomDelegate);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_JoinClanChatRoom_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Join Steam Clan Chat Room",meta = (BlueprintInternalUseOnly = "true",Keywords="JoinClanChatRoom"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_JoinClanChatRoom_AsyncFunction* JoinClanChatRoom(FSSK_SteamId ClanId);

	UPROPERTY(BlueprintAssignable)
	FJoinClanChatRoomDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FJoinClanChatRoomDelegate OnFailure;
private:
	FSSK_SteamId m_ClanId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnJoinClanChatRoom(GameConnectedChatJoin_t* GameConnectedChatJoin, bool bIOFailure);
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_JoinClanChatRoom_AsyncFunction, GameConnectedChatJoin_t> m_Callback;
#endif
};
