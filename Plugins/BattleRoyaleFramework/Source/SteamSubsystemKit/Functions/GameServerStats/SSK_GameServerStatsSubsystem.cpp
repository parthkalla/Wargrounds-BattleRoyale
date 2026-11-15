// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GameServerStatsSubsystem.h"


USSK_GameServerStatsSubsystem::USSK_GameServerStatsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackGSStatsReceived.Register(this, &USSK_GameServerStatsSubsystem::OnGSStatsReceivedCallbck);
	m_CallbackGSStatsStored.Register(this, &USSK_GameServerStatsSubsystem::OnGSStatsStoredCallbck);
	m_CallbackGSStatsUnloaded.Register(this, &USSK_GameServerStatsSubsystem::OnGSStatsUnloadedCallbck);

	if (IsRunningDedicatedServer())
	{
		m_CallbackGSStatsReceived.SetGameserverFlag();
		m_CallbackGSStatsStored.SetGameserverFlag();
		m_CallbackGSStatsUnloaded.SetGameserverFlag();
	}
#endif
}

USSK_GameServerStatsSubsystem::~USSK_GameServerStatsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackGSStatsReceived.Unregister();
	m_CallbackGSStatsStored.Unregister();
	m_CallbackGSStatsUnloaded.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)

void USSK_GameServerStatsSubsystem::OnGSStatsReceivedCallbck(GSStatsReceived_t* pCallback)
{
	FSSK_SteamId SteamID = pCallback->m_steamIDUser;
	TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(pCallback->m_eResult);
	OnGSStatsReceived.Broadcast(SteamID, Result);
}

void USSK_GameServerStatsSubsystem::OnGSStatsStoredCallbck(GSStatsStored_t* pCallback)
{
	FSSK_SteamId SteamID = pCallback->m_steamIDUser;
	TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(pCallback->m_eResult);
	OnGSStatsStored.Broadcast(SteamID, Result);
}

void USSK_GameServerStatsSubsystem::OnGSStatsUnloadedCallbck(GSStatsUnloaded_t* pCallback)
{
	FSSK_SteamId SteamID = pCallback->m_steamIDUser;
	OnGSStatsUnloaded.Broadcast(SteamID);
}
#endif