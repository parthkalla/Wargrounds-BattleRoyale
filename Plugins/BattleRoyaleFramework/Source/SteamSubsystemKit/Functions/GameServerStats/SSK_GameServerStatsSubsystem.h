// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_GameServerStatsSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSStatsReceivedDelegate, FSSK_SteamId, SteamID, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSStatsStoredDelegate, FSSK_SteamId, SteamID, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGSStatsUnloadedDelegate, FSSK_SteamId, SteamID);
UCLASS() 
class STEAMSUBSYSTEMKIT_API USSK_GameServerStatsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_GameServerStatsSubsystem();
	~USSK_GameServerStatsSubsystem();
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server Stats")
	FGSStatsReceivedDelegate OnGSStatsReceived;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server Stats")
	FGSStatsStoredDelegate OnGSStatsStored;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server Stats")
	FGSStatsUnloadedDelegate OnGSStatsUnloaded;
	
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_GameServerStatsSubsystem, OnGSStatsReceivedCallbck, GSStatsReceived_t, m_CallbackGSStatsReceived);
	STEAM_CALLBACK_MANUAL(USSK_GameServerStatsSubsystem, OnGSStatsStoredCallbck, GSStatsStored_t, m_CallbackGSStatsStored);
	STEAM_CALLBACK_MANUAL(USSK_GameServerStatsSubsystem, OnGSStatsUnloadedCallbck, GSStatsUnloaded_t, m_CallbackGSStatsUnloaded);
#endif
};
