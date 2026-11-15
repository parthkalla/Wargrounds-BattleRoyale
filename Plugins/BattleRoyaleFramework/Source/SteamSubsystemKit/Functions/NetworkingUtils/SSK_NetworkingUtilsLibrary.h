// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_NetworkingUtilsLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_NetworkingUtilsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static void InitRelayNetworkAccess();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static TEnumAsByte<ESSK_SteamNetworkingAvailability> GetRelayNetworkStatus();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static float GetLocalPingLocation(FSSK_SteamNetworkPingLocation& OutPingLocation);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static int32 EstimatePingTimeBetweenTwoLocations(const FSSK_SteamNetworkPingLocation& Location1, const FSSK_SteamNetworkPingLocation& Location2);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static int32 EstimatePingTimeFromLocalHost(const FSSK_SteamNetworkPingLocation& Location);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static FString ConvertPingLocationToString(const FSSK_SteamNetworkPingLocation& Location);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static bool ParsePingLocationString(const FString& PingLocationString, FSSK_SteamNetworkPingLocation& OutPingLocation);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static bool CheckPingDataUpToDate(float MaxAgeSeconds);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static int32 GetPingToDataCenter(FSSK_SteamNetworkingPOPID PopID, FSSK_SteamNetworkingPOPID& ViaRelayPoP);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static int32 GetDirectPingToPOP(FSSK_SteamNetworkingPOPID PopID);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static int32 GetPOPCount();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Networking Utils")
	static int32 GetPOPList(int32 ListSize, TArray<FSSK_SteamNetworkingPOPID>& OutPOPIDList);
	

};
