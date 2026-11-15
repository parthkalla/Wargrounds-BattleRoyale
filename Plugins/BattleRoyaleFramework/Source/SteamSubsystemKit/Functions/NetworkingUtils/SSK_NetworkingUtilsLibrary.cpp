// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_NetworkingUtilsLibrary.h"

void USSK_NetworkingUtilsLibrary::InitRelayNetworkAccess()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return;
	}
	SteamNetworkingUtils()->InitRelayNetworkAccess();
#endif
}

TEnumAsByte<ESSK_SteamNetworkingAvailability> USSK_NetworkingUtilsLibrary::GetRelayNetworkStatus()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return ESSK_SteamNetworkingAvailability::SteamNetworkingAvailability_Unknown;
	}
	return static_cast<ESSK_SteamNetworkingAvailability>(SteamNetworkingUtils()->GetRelayNetworkStatus(nullptr));
#else
	return ESSK_SteamNetworkingAvailability::SteamNetworkingAvailability_Unknown;
#endif
}

float USSK_NetworkingUtilsLibrary::GetLocalPingLocation(FSSK_SteamNetworkPingLocation& OutPingLocation)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1.0f;
	}
	SteamNetworkPingLocation_t SteamPingLocation;
	auto Result = SteamNetworkingUtils()->GetLocalPingLocation(SteamPingLocation);
	OutPingLocation = SteamPingLocation;
	return Result;
#else
	return -1.0f;
#endif
}

int32 USSK_NetworkingUtilsLibrary::EstimatePingTimeBetweenTwoLocations(const FSSK_SteamNetworkPingLocation& Location1,
	const FSSK_SteamNetworkPingLocation& Location2)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1;
	}
	return SteamNetworkingUtils()->EstimatePingTimeBetweenTwoLocations(Location1.GetSteamNetworkPingLocation(), Location2.GetSteamNetworkPingLocation());
#else
	return -1;
#endif
}

int32 USSK_NetworkingUtilsLibrary::EstimatePingTimeFromLocalHost(const FSSK_SteamNetworkPingLocation& Location)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1;
	}
	return SteamNetworkingUtils()->EstimatePingTimeFromLocalHost(Location.GetSteamNetworkPingLocation());
#else
	return -1;
#endif
}

FString USSK_NetworkingUtilsLibrary::ConvertPingLocationToString(const FSSK_SteamNetworkPingLocation& Location)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return FString();
	}
	TArray<char> Buffer;
	Buffer.SetNum(k_cchMaxSteamNetworkingPingLocationString);
	SteamNetworkingUtils()->ConvertPingLocationToString(Location.GetSteamNetworkPingLocation(),Buffer.GetData(),Buffer.Num());
	return UTF8_TO_TCHAR(Buffer.GetData());
#else
	return FString();
#endif
}

bool USSK_NetworkingUtilsLibrary::ParsePingLocationString(const FString& PingLocationString,
	FSSK_SteamNetworkPingLocation& OutPingLocation)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return false;
	}
	SteamNetworkPingLocation_t SteamPingLocation;
	auto Result = SteamNetworkingUtils()->ParsePingLocationString(TCHAR_TO_ANSI(*PingLocationString),SteamPingLocation);
	OutPingLocation = SteamPingLocation;
	return Result;
#else
	return false;
#endif
}

bool USSK_NetworkingUtilsLibrary::CheckPingDataUpToDate(float MaxAgeSeconds)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return false;
	}
	return SteamNetworkingUtils()->CheckPingDataUpToDate(MaxAgeSeconds);
#else
	return false;
#endif
}

int32 USSK_NetworkingUtilsLibrary::GetPingToDataCenter(FSSK_SteamNetworkingPOPID PopID,
	FSSK_SteamNetworkingPOPID& ViaRelayPoP)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1;
	}
	SteamNetworkingPOPID Var_ViaRelayPoP;
	auto Result = SteamNetworkingUtils()->GetPingToDataCenter(PopID.GetSteamNetworkingPOPID(),&Var_ViaRelayPoP);
	ViaRelayPoP = Var_ViaRelayPoP;
	return Result;
#else
	return -1;
#endif
}

int32 USSK_NetworkingUtilsLibrary::GetDirectPingToPOP(FSSK_SteamNetworkingPOPID PopID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1;
	}
	return SteamNetworkingUtils()->GetDirectPingToPOP(PopID.GetSteamNetworkingPOPID());
#else
	return -1;
#endif
}

int32 USSK_NetworkingUtilsLibrary::GetPOPCount()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1;
	}
	return SteamNetworkingUtils()->GetPOPCount();
#else
	return -1;
#endif
}

int32 USSK_NetworkingUtilsLibrary::GetPOPList(int32 ListSize, TArray<FSSK_SteamNetworkingPOPID>& OutPOPIDList)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamNetworkingUtils())
	{
		return -1;
	}
	SteamNetworkingPOPID* POPIDList = new SteamNetworkingPOPID[ListSize];
	auto Result = SteamNetworkingUtils()->GetPOPList(POPIDList,ListSize);
	for(int i = 0; i < ListSize; i++)
	{
		OutPOPIDList.Add(POPIDList[i]);
	}
	delete[] POPIDList;
	return Result;
#else
	return -1;
#endif
}
