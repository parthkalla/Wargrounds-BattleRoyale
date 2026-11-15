// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_PartiesLibrary.h"


bool USSK_PartiesLibrary::GetNumAvailableBeaconLocations(int32& NumLocations)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return false;
	}
	uint32 NumLocations_t;
	auto Response =  SteamParties()->GetNumAvailableBeaconLocations(&NumLocations_t);
	NumLocations = NumLocations_t;
	return Response;
#else
	return false;
#endif
}

bool USSK_PartiesLibrary::GetAvailableBeaconLocations(int32 MaxNumberOfLocations, TArray<FSSK_SteamPartyBeaconLocation>& Locations)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return false;
	}
	SteamPartyBeaconLocation_t Locations_t[50];
	TArray<FSSK_SteamPartyBeaconLocation> LocationsOut;
	auto Rsponse = SteamParties()->GetAvailableBeaconLocations(Locations_t,MaxNumberOfLocations);
	for(int i = 0; i < MaxNumberOfLocations; i++)
	{
		FSSK_SteamPartyBeaconLocation Location = FSSK_SteamPartyBeaconLocation(Locations_t[i]);
		LocationsOut.Add(Location);
	}
	Locations = LocationsOut;
	return Rsponse;
#else
	return false;
#endif
}

void USSK_PartiesLibrary::OnReservationCompleted(FSSK_PartyBeaconID BeaconID, FSSK_SteamId UserSteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return;
	}
	SteamParties()->OnReservationCompleted(BeaconID.GetPartyBeaconID(), UserSteamID.GetSteamID());
#endif
}

bool USSK_PartiesLibrary::DestroyBeacon(FSSK_PartyBeaconID BeaconID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return false;
	}
	return SteamParties()->DestroyBeacon(BeaconID.GetPartyBeaconID());
#else
	return false;
#endif
}

void USSK_PartiesLibrary::GetNumActiveBeacons(int32& NumActiveBeacons)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return;
	}
	NumActiveBeacons = SteamParties()->GetNumActiveBeacons();
#endif
}

FSSK_PartyBeaconID USSK_PartiesLibrary::GetBeaconByIndex(int32 Index)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return FSSK_PartyBeaconID();
	}
	return SteamParties()->GetBeaconByIndex(Index);
#else
	return FSSK_PartyBeaconID();
#endif
}

bool USSK_PartiesLibrary::GetBeaconDetails(FSSK_PartyBeaconID BeaconID, FSSK_SteamId& CreatorId,
	FSSK_SteamPartyBeaconLocation& Location, FString& MetaData)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return false;
	}
	SteamPartyBeaconLocation_t Location_t;
	char MetaData_t[1024];
	CSteamID CreatorId_t;
	bool Response = SteamParties()->GetBeaconDetails(BeaconID.GetPartyBeaconID(), &CreatorId_t, &Location_t, MetaData_t, 1024);
	CreatorId = CreatorId_t;
	Location = FSSK_SteamPartyBeaconLocation(Location_t);
	MetaData = FString(MetaData_t);
	return Response;
#else
	return false;
#endif
}

bool USSK_PartiesLibrary::GetBeaconLocationData(FSSK_SteamPartyBeaconLocation BeaconLocation,
	TEnumAsByte<ESSK_SteamPartyBeaconLocationType>& LocationType, FString& LocationString)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamParties())
	{
		return false;
	}
	ESteamPartyBeaconLocationData LocationType_t = ESteamPartyBeaconLocationData::k_ESteamPartyBeaconLocationDataName;
	char LocationString_t[1024];
	bool Response = SteamParties()->GetBeaconLocationData(BeaconLocation.GetSteamPartyBeaconLocation(), LocationType_t, LocationString_t, 1024);
	LocationType = static_cast<ESSK_SteamPartyBeaconLocationType>(LocationType_t);
	LocationString = FString(LocationString_t);
	return Response;
#else
	return false;
#endif
}
