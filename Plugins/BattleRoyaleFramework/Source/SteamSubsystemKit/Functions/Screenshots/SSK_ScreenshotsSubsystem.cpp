// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_ScreenshotsSubsystem.h"

#include "Async/Async.h"


USSK_ScreenshotsSubsystem::USSK_ScreenshotsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackScreenshotReady.Register(this, &USSK_ScreenshotsSubsystem::OnScreenshotReadyCallback);
	m_CallbackScreenshotRequested.Register(this, &USSK_ScreenshotsSubsystem::OnScreenshotRequestedCallback);
 	if(IsRunningDedicatedServer())
 	{
	m_CallbackScreenshotReady.SetGameserverFlag();
	m_CallbackScreenshotRequested.SetGameserverFlag();
}
#endif
}

USSK_ScreenshotsSubsystem::~USSK_ScreenshotsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackScreenshotReady.Unregister();
	m_CallbackScreenshotRequested.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)

void USSK_ScreenshotsSubsystem::OnScreenshotReadyCallback(ScreenshotReady_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnScreenshotReady.Broadcast(Param.m_hLocal, static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_ScreenshotsSubsystem::OnScreenshotRequestedCallback(ScreenshotRequested_t* Callback)
{
	auto Param = *Callback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnScreenshotRequested.Broadcast();
	});
}
#endif