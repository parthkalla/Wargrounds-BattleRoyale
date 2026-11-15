// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_MusicLibrary.h"

bool USSK_MusicLibrary::IsEnabled()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return false;
	}
	return SteamMusic()->BIsEnabled();
#else
	return false;
#endif
}

bool USSK_MusicLibrary::IsPlaying()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return false;
	}
	return SteamMusic()->BIsPlaying();
#else
	return false;
#endif
}

TEnumAsByte<ESSK_AudioPlayback_Status> USSK_MusicLibrary::GetPlaybackStatus()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return ESSK_AudioPlayback_Status::Playback_Undefined;
	}
	return static_cast<ESSK_AudioPlayback_Status>(SteamMusic()->GetPlaybackStatus());
#else
	return ESSK_AudioPlayback_Status::Playback_Undefined;
#endif
}

float USSK_MusicLibrary::GetVolume()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return 0.0f;
	}
	return SteamMusic()->GetVolume();
#else
	return 0.0f;
#endif
}

void USSK_MusicLibrary::Pause()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return;
	}
	SteamMusic()->Pause();
#endif
}

void USSK_MusicLibrary::Play()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return;
	}
	SteamMusic()->Play();
#endif
}

void USSK_MusicLibrary::PlayNext()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return;
	}
	SteamMusic()->PlayNext();
#endif
}

void USSK_MusicLibrary::PlayPrevious()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return;
	}
	SteamMusic()->PlayPrevious();
#endif
}

void USSK_MusicLibrary::SetVolume(float Volume)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMusic())
	{
		return;
	}
	SteamMusic()->SetVolume(Volume);
#endif
}
