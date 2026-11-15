// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_MusicSubsystem.h"

#include "Async/Async.h"


USSK_MusicSubsystem::USSK_MusicSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackPlaybackStatusHasChanged.Register(this, &USSK_MusicSubsystem::OnPlaybackStatusHasChanged);
	m_CallbackVolumeHasChanged.Register(this, &USSK_MusicSubsystem::OnVolumeHasChanged);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackPlaybackStatusHasChanged.SetGameserverFlag();
	m_CallbackVolumeHasChanged.SetGameserverFlag();
}
#endif
}

USSK_MusicSubsystem::~USSK_MusicSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackPlaybackStatusHasChanged.Unregister();
	m_CallbackVolumeHasChanged.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_MusicSubsystem::OnPlaybackStatusHasChanged(PlaybackStatusHasChanged_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		PlaybackStatusHasChanged.Broadcast();
	});
}

void USSK_MusicSubsystem::OnVolumeHasChanged(VolumeHasChanged_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		VolumeHasChanged.Broadcast(Param.m_flNewVolume);
	});
}
#endif