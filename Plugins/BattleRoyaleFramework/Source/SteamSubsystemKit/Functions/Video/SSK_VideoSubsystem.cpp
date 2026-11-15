// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_VideoSubsystem.h"


USSK_VideoSubsystem::USSK_VideoSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackGetOPFSettingsResult.Register(this, &USSK_VideoSubsystem::OnGetOPFSettingsResultCallbck);
	m_CallbackGetVideoURLResult.Register(this, &USSK_VideoSubsystem::OnGetVideoURLResultCallbck);
	if(IsRunningDedicatedServer())
	{
		m_CallbackGetOPFSettingsResult.SetGameserverFlag();
		m_CallbackGetVideoURLResult.SetGameserverFlag();
	}
#endif
}
USSK_VideoSubsystem::~USSK_VideoSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackGetOPFSettingsResult.Unregister();
	m_CallbackGetVideoURLResult.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_VideoSubsystem::OnGetOPFSettingsResultCallbck(GetOPFSettingsResult_t* pParam)
{
	OnGetOPFSettingsResult.Broadcast(FSSK_AppId(pParam->m_unVideoAppID), static_cast<ESSK_Result>(pParam->m_eResult));
}

void USSK_VideoSubsystem::OnGetVideoURLResultCallbck(GetVideoURLResult_t* pParam)
{
	OnGetVideoURLResult.Broadcast(FSSK_AppId(pParam->m_unVideoAppID), static_cast<ESSK_Result>(pParam->m_eResult), pParam->m_rgchURL);
}
#endif