// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_PartiesLibrary.generated.h"

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_PartiesLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintCallable, DisplayName = "Get Num Available Beacon Locations", meta=(Keywords="GetNumAvailableBeaconLocations"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static bool GetNumAvailableBeaconLocations(int32& NumLocations);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Available Beacon Locations", meta=(Keywords="GetAvailableBeaconLocations"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static bool GetAvailableBeaconLocations(int32 MaxNumberOfLocations, TArray<FSSK_SteamPartyBeaconLocation>& Locations);

	UFUNCTION(BlueprintCallable, DisplayName = "On Reservation Completed", meta=(Keywords="OnReservationCompleted"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static void OnReservationCompleted(FSSK_PartyBeaconID BeaconID, FSSK_SteamId UserSteamID);

	UFUNCTION(BlueprintCallable, DisplayName = "Destroy Beacon", meta=(Keywords="DestroyBeacon"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static bool DestroyBeacon(FSSK_PartyBeaconID BeaconID);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Num Active Beacons", meta=(Keywords="GetNumActiveBeacons"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static void GetNumActiveBeacons(int32& NumActiveBeacons);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Beacon By Index", meta=(Keywords="GetBeaconByIndex"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static FSSK_PartyBeaconID GetBeaconByIndex(int32 Index);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Beacon Details", meta=(Keywords="GetBeaconDetails"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static bool GetBeaconDetails(FSSK_PartyBeaconID BeaconID, FSSK_SteamId& CreatorId, FSSK_SteamPartyBeaconLocation& Location, FString& MetaData);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Beacon Location Data", meta=(Keywords="GetBeaconLocationData"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static bool GetBeaconLocationData(FSSK_SteamPartyBeaconLocation BeaconLocation, TEnumAsByte<ESSK_SteamPartyBeaconLocationType>& LocationType, FString& LocationString);
};
