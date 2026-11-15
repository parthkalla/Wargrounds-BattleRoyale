// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_MusicRemoteSubsystem.h"

#include "Async/Async.h"


USSK_MusicRemoteSubsystem::USSK_MusicRemoteSubsystem()
{
#if 0
	m_CallbackMusicPlayerRemoteToFront.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerRemoteToFrontCallbck);
	m_CallbackMusicPlayerRemoteWillActivate.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerRemoteWillActivateCallbck);
	m_CallbackMusicPlayerRemoteWillDeactivate.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerRemoteWillDeactivateCallbck);
	m_CallbackMusicPlayerSelectsPlaylistEntry.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerSelectsPlaylistEntryCallbck);
	m_CallbackMusicPlayerSelectsQueueEntry.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerSelectsQueueEntryCallbck);
	m_CallbackMusicPlayerWantsLooped.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsLoopedCallbck);
	m_CallbackMusicPlayerWantsPause.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPauseCallbck);
	m_CallbackMusicPlayerWantsPlayingRepeatStatus.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayingRepeatStatusCallbck);
	m_CallbackMusicPlayerWantsPlayNext.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayNextCallbck);
	m_CallbackMusicPlayerWantsPlayPrevious.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayPreviousCallbck);
	m_CallbackMusicPlayerWantsPlay.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayCallbck);
	m_CallbackMusicPlayerWantsShuffled.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsShuffledCallbck);
	m_CallbackMusicPlayerWantsVolume.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWantsVolumeCallbck);
	m_CallbackMusicPlayerWillQuit.Register(this, &USSK_MusicRemoteSubsystem::OnMusicPlayerWillQuitCallbck);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackMusicPlayerRemoteToFront.SetGameserverFlag();
	m_CallbackMusicPlayerRemoteWillActivate.SetGameserverFlag();
	m_CallbackMusicPlayerRemoteWillDeactivate.SetGameserverFlag();
	m_CallbackMusicPlayerSelectsPlaylistEntry.SetGameserverFlag();
	m_CallbackMusicPlayerSelectsQueueEntry.SetGameserverFlag();
	m_CallbackMusicPlayerWantsLooped.SetGameserverFlag();
	m_CallbackMusicPlayerWantsPause.SetGameserverFlag();
	m_CallbackMusicPlayerWantsPlayingRepeatStatus.SetGameserverFlag();
	m_CallbackMusicPlayerWantsPlayNext.SetGameserverFlag();
	m_CallbackMusicPlayerWantsPlayPrevious.SetGameserverFlag();
	m_CallbackMusicPlayerWantsPlay.SetGameserverFlag();
	m_CallbackMusicPlayerWantsShuffled.SetGameserverFlag();
	m_CallbackMusicPlayerWantsVolume.SetGameserverFlag();
	m_CallbackMusicPlayerWillQuit.SetGameserverFlag();
}
#endif
}


USSK_MusicRemoteSubsystem::~USSK_MusicRemoteSubsystem()
{
#if 0
	m_CallbackMusicPlayerRemoteToFront.Unregister();
	m_CallbackMusicPlayerRemoteWillActivate.Unregister();
	m_CallbackMusicPlayerRemoteWillDeactivate.Unregister();
	m_CallbackMusicPlayerSelectsPlaylistEntry.Unregister();
	m_CallbackMusicPlayerSelectsQueueEntry.Unregister();
	m_CallbackMusicPlayerWantsLooped.Unregister();
	m_CallbackMusicPlayerWantsPause.Unregister();
	m_CallbackMusicPlayerWantsPlayingRepeatStatus.Unregister();
	m_CallbackMusicPlayerWantsPlayNext.Unregister();
	m_CallbackMusicPlayerWantsPlayPrevious.Unregister();
	m_CallbackMusicPlayerWantsPlay.Unregister();
	m_CallbackMusicPlayerWantsShuffled.Unregister();
	m_CallbackMusicPlayerWantsVolume.Unregister();
	m_CallbackMusicPlayerWillQuit.Unregister();
#endif
}

#if 0
void USSK_MusicRemoteSubsystem::OnMusicPlayerRemoteToFrontCallbck(MusicPlayerRemoteToFront_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerRemoteToFront.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerRemoteWillActivateCallbck(MusicPlayerRemoteWillActivate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerRemoteWillActivate.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerRemoteWillDeactivateCallbck(MusicPlayerRemoteWillDeactivate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerRemoteWillDeactivate.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerSelectsPlaylistEntryCallbck(MusicPlayerSelectsPlaylistEntry_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerSelectsPlaylistEntry.Broadcast(Param.nID);
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerSelectsQueueEntryCallbck(MusicPlayerSelectsQueueEntry_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerSelectsQueueEntry.Broadcast(Param.nID);
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsLoopedCallbck(MusicPlayerWantsLooped_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsLooped.Broadcast(Param.m_bLooped);
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPauseCallbck(MusicPlayerWantsPause_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsPause.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayingRepeatStatusCallbck(MusicPlayerWantsPlayingRepeatStatus_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsPlayingRepeatStatus.Broadcast(Param.m_nPlayingRepeatStatus);
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayNextCallbck(MusicPlayerWantsPlayNext_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsPlayNext.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayPreviousCallbck(MusicPlayerWantsPlayPrevious_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsPlayPrevious.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsPlayCallbck(MusicPlayerWantsPlay_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsPlay.Broadcast();
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsShuffledCallbck(MusicPlayerWantsShuffled_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsShuffled.Broadcast(Param.m_bShuffled);
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWantsVolumeCallbck(MusicPlayerWantsVolume_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWantsVolume.Broadcast(Param.m_flNewVolume);
	});
}

void USSK_MusicRemoteSubsystem::OnMusicPlayerWillQuitCallbck(MusicPlayerWillQuit_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnMusicPlayerWillQuit.Broadcast();
	});
}
#endif