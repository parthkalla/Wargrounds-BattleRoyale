// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_NetworkingLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_NetworkingLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool AcceptP2PSessionWithUser(FSSK_SteamId SteamIDRemote);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool AllowP2PPacketRelay(bool Allow);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool CloseP2PChannelWithUser(FSSK_SteamId SteamIDRemote, int32 Channel);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool CloseP2PSessionWithUser(FSSK_SteamId SteamIDRemote);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool GetP2PSessionState(FSSK_SteamId SteamIDRemote, FSSK_P2PSessionState& OutP2PSessionState);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool IsP2PPacketAvailable(int32& MsgSize, int32 Channel);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool ReadP2PPacket(TArray<uint8>& OutMsg, int32 MsgSize, FSSK_SteamId& OutSteamIDRemote, int32 Channel);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking")
	static bool SendP2PPacket(FSSK_SteamId SteamIDRemote, const TArray<uint8>& Msg, int32 Channel, TEnumAsByte<ESSK_P2PSend> SendType);

};
