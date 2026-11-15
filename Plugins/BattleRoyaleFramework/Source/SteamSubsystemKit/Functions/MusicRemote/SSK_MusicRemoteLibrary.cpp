// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_MusicRemoteLibrary.h"



bool USSK_MusicRemoteLibrary::ActivationSuccess(bool bValue)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->BActivationSuccess(bValue);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::IsCurrentMusicRemote()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->BIsCurrentMusicRemote();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::CurrentEntryDidChange()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->CurrentEntryDidChange();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::CurrentEntryIsAvailable(bool bAvailable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->CurrentEntryIsAvailable(bAvailable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::CurrentEntryWillChange()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->CurrentEntryWillChange();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::DeregisterSteamMusicRemote()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->DeregisterSteamMusicRemote();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::EnableLooped(bool bEnable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->EnableLooped(bEnable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::EnablePlaylists(bool bEnable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->EnablePlaylists(bEnable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::EnablePlayNext(bool bEnable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->EnablePlayNext(bEnable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::EnablePlayPrevious(bool bEnable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->EnablePlayPrevious(bEnable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::EnableQueue(bool bEnable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->EnableQueue(bEnable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::EnableShuffled(bool bEnable)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->EnableShuffled(bEnable);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::PlaylistDidChange()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->PlaylistDidChange();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::PlaylistWillChange()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->PlaylistWillChange();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::QueueDidChange()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->QueueDidChange();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::QueueWillChange()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->QueueWillChange();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::RegisterSteamMusicRemote(const FString& Name)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->RegisterSteamMusicRemote(TCHAR_TO_ANSI(*Name));
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::ResetPlaylistEntries()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->ResetPlaylistEntries();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::ResetQueueEntries()
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->ResetQueueEntries();
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::SetCurrentPlaylistEntry(int32 nID)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->SetCurrentPlaylistEntry(nID);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::SetCurrentQueueEntry(int32 nID)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->SetCurrentQueueEntry(nID);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::SetDisplayName(const FString& DisplayName)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->SetDisplayName(TCHAR_TO_ANSI(*DisplayName));
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::SetPlaylistEntry(int32 nID, int32 nPosition, const FString& EntryText)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->SetPlaylistEntry(nID, nPosition, TCHAR_TO_ANSI(*EntryText));
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::SetPNGIcon_64x64(TArray<uint8> PNGData)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->SetPNGIcon_64x64(PNGData.GetData(), PNGData.Num());
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::SetQueueEntry(int32 nID, int32 nPosition, const FString& EntryText)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->SetQueueEntry(nID, nPosition, TCHAR_TO_ANSI(*EntryText));
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdateCurrentEntryCoverArt(TArray<uint8> PNGData)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdateCurrentEntryCoverArt(PNGData.GetData(), PNGData.Num());
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdateCurrentEntryElapsedSeconds(int32 nValue)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdateCurrentEntryElapsedSeconds(nValue);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdateCurrentEntryText(const FString& Text)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdateCurrentEntryText(TCHAR_TO_ANSI(*Text));
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdateLooped(bool bLooped)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdateLooped(bLooped);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdatePlaybackStatus(TEnumAsByte<ESSK_AudioPlayback_Status> Status)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdatePlaybackStatus(static_cast<AudioPlayback_Status>(Status.GetValue()));
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdateShuffled(bool bShuffled)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdateShuffled(bShuffled);
#else
	return false;
#endif
}

bool USSK_MusicRemoteLibrary::UpdateVolume(float flValue)
{
#if 0
	if(!SteamMusicRemote())
	{
		return false;
	}
	return SteamMusicRemote()->UpdateVolume(flValue);
#else
	return false;
#endif
}






