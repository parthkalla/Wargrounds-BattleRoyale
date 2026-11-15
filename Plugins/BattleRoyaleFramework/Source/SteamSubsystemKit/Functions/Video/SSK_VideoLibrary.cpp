// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_VideoLibrary.h"


void USSK_VideoLibrary::GetOPFSettings(FSSK_AppId AppID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamVideo())
	{
		return;
	}
	SteamVideo()->GetOPFSettings(AppID.GetAppID());
#endif
}

bool USSK_VideoLibrary::GetOPFStringForApp(FSSK_AppId AppID, FString& OutString)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamVideo())
	{
		return false;
	}
	char* Buffer = new char[1024];
	int* BufferSize = new int(1024);
	bool bResult = SteamVideo()->GetOPFStringForApp(AppID.GetAppID(), Buffer, BufferSize);
	OutString = Buffer;
	delete[] Buffer;
	return bResult;
#else
	return false;
#endif
}

void USSK_VideoLibrary::GetVideoURL(FSSK_AppId AppID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamVideo())
	{
		return;
	}
	SteamVideo()->GetVideoURL(AppID.GetAppID());
#endif
}

bool USSK_VideoLibrary::IsBroadcasting(int32& OutNumViewers)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamVideo())
	{
		return false;
	}
	return SteamVideo()->IsBroadcasting(&OutNumViewers);
#else
	return false;
#endif
}
