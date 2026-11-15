// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GameServerStatsLibrary.h"


bool USSK_GameServerStatsLibrary::ClearUserAchievement(FSSK_SteamId SteamId, FString AchievementName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->ClearUserAchievement(SteamId.GetSteamID(), TCHAR_TO_ANSI(*AchievementName));
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::GetUserAchievement(FSSK_SteamId SteamId, FString AchievementName, bool& bAchieved)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->GetUserAchievement(SteamId.GetSteamID(), TCHAR_TO_ANSI(*AchievementName), &bAchieved);
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::GetIntUserStat(FSSK_SteamId SteamId, FString StatName, int32& Data)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->GetUserStat(SteamId.GetSteamID(), TCHAR_TO_ANSI(*StatName), &Data);
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::GetFloatUserStat(FSSK_SteamId SteamId, FString StatName, float& Data)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->GetUserStat(SteamId.GetSteamID(), TCHAR_TO_ANSI(*StatName), &Data);
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::RequestUserStats(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	SteamAPICall_t Val = SteamGameServerStats()->RequestUserStats(SteamId.GetSteamID());
	if(Val == k_uAPICallInvalid)
	{
		return false;
	}
	return true;
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::SetUserAchievement(FSSK_SteamId SteamId, FString AchievementName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->SetUserAchievement(SteamId.GetSteamID(), TCHAR_TO_ANSI(*AchievementName));
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::SetIntUserStat(FSSK_SteamId SteamId, FString StatName, int32 Data)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->SetUserStat(SteamId.GetSteamID(), TCHAR_TO_ANSI(*StatName), Data);
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::SetFloatUserStat(FSSK_SteamId SteamId, FString StatName, float Data)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->SetUserStat(SteamId.GetSteamID(), TCHAR_TO_ANSI(*StatName), Data);
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::StoreUserStats(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	SteamAPICall_t Api = SteamGameServerStats()->StoreUserStats(SteamId.GetSteamID());
	if(Api == k_uAPICallInvalid)
	{
		return false;
	}
	return true;
#else
	return false;
#endif
}

bool USSK_GameServerStatsLibrary::UpdateUserAvgRateStat(FSSK_SteamId SteamId, FString StatName, float CountThisSession,
	float SessionLength)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServerStats())
	{
		return false;
	}
	return SteamGameServerStats()->UpdateUserAvgRateStat(SteamId.GetSteamID(), TCHAR_TO_ANSI(*StatName), CountThisSession, SessionLength);
#else
	return false;
#endif
}
