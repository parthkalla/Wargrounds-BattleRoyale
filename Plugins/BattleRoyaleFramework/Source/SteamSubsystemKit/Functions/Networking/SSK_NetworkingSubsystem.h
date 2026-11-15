// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_NetworkingSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnP2PSessionConnectFail, FSSK_SteamId, SteamID, TEnumAsByte<ESSK_P2PSessionError>, Error);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnP2PSessionRequest, FSSK_SteamId, SteamID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_NetworkingSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_NetworkingSubsystem();
	~USSK_NetworkingSubsystem();

	/*
	Called when packets can't get through to the specified user.
	All queued packets unsent at this point will be dropped, further attempts to send will retry making the connection (but will be dropped if we fail again).
	 */
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	FOnP2PSessionConnectFail OnP2PSessionConnectFail;

	/*
	 A user wants to communicate with us over the P2P channel via the SendP2PPacket. In response, a call to AcceptP2PSessionWithUser needs to be made, if you want to open the network channel with them.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	FOnP2PSessionRequest OnP2PSessionRequest;

private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_NetworkingSubsystem, OnP2PSessionConnectFailCallbck, P2PSessionConnectFail_t, m_CallbackP2PSessionConnectFail);
	STEAM_CALLBACK_MANUAL(USSK_NetworkingSubsystem, OnP2PSessionRequestCallback, P2PSessionRequest_t, m_CallbackP2PSessionRequest);
#endif
};
