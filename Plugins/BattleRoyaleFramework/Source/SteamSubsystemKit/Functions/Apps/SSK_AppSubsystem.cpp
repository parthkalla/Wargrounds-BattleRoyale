// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_AppSubsystem.h"

#include "Async/Async.h"

USSK_AppSubsystem::USSK_AppSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackDlcInstalled.Register(this, &USSK_AppSubsystem::OnDlcInstalledCallbck);
	m_CallbackFileDetails.Register(this, &USSK_AppSubsystem::OnFileDetailsCallbck);
	m_CallbackNewUrlLaunchParameters.Register(this, &USSK_AppSubsystem::OnNewUrlLaunchParametersCallbck);
	m_CallbackTimedTrialStatus.Register(this, &USSK_AppSubsystem::OnTimedTrialStatusCallbck);

 	if(IsRunningDedicatedServer())
 	{
 		m_CallbackDlcInstalled.SetGameserverFlag();
 		m_CallbackFileDetails.SetGameserverFlag();
 		m_CallbackNewUrlLaunchParameters.SetGameserverFlag();
 		m_CallbackTimedTrialStatus.SetGameserverFlag();
 	}
#endif
}

USSK_AppSubsystem::~USSK_AppSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackDlcInstalled.Unregister();
	m_CallbackFileDetails.Unregister();
	m_CallbackNewUrlLaunchParameters.Unregister();
	m_CallbackTimedTrialStatus.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_AppSubsystem::OnDlcInstalledCallbck(DlcInstalled_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnDlcInstalled.Broadcast(Param.m_nAppID);
	});
}

void USSK_AppSubsystem::OnFileDetailsCallbck(FileDetailsResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TArray<uint8> SHA;
		for (int i = 0; i < 20; i++)
		{
			SHA[i] = Param.m_FileSHA[i];
		}
		OnFileDetails.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_ulFileSize, Param.m_unFlags, SHA);
	});
}

void USSK_AppSubsystem::OnNewUrlLaunchParametersCallbck(NewUrlLaunchParameters_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnNewUrlLaunchParameters.Broadcast();
	});
}

void USSK_AppSubsystem::OnTimedTrialStatusCallbck(TimedTrialStatus_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnTimedTrialStatus.Broadcast(Param.m_unAppID, Param.m_bIsOffline, Param.m_unSecondsAllowed, Param.m_unSecondsPlayed);
	});
}
#endif