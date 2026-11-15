// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_NetworkingSubsystem.h"

#include "Async/Async.h"


USSK_NetworkingSubsystem::USSK_NetworkingSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackP2PSessionConnectFail.Register(this, &USSK_NetworkingSubsystem::OnP2PSessionConnectFailCallbck);
	m_CallbackP2PSessionRequest.Register(this, &USSK_NetworkingSubsystem::OnP2PSessionRequestCallback);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackP2PSessionConnectFail.SetGameserverFlag();
	m_CallbackP2PSessionRequest.SetGameserverFlag();
}
#endif
}

USSK_NetworkingSubsystem::~USSK_NetworkingSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackP2PSessionConnectFail.Unregister();
	m_CallbackP2PSessionRequest.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_NetworkingSubsystem::OnP2PSessionConnectFailCallbck(P2PSessionConnectFail_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId SteamID = Param.m_steamIDRemote;
		TEnumAsByte<ESSK_P2PSessionError> Error = static_cast<ESSK_P2PSessionError>(Param.m_eP2PSessionError);
		OnP2PSessionConnectFail.Broadcast(SteamID, Error);
	});
}

void USSK_NetworkingSubsystem::OnP2PSessionRequestCallback(P2PSessionRequest_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId SteamID = Param.m_steamIDRemote;
		OnP2PSessionRequest.Broadcast(SteamID);
	});
}
#endif