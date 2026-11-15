// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_ScreenshotsLibrary.h"

FSSK_ScreenshotHandle USSK_ScreenshotsLibrary::AddScreenshotToLibrary(FString FileName, FString ThumbnailFileName, int32 Width,
	int32 Height)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return FSSK_ScreenshotHandle();
	}
	return SteamScreenshots()->AddScreenshotToLibrary(TCHAR_TO_ANSI(*FileName), TCHAR_TO_ANSI(*ThumbnailFileName), Width, Height);
#else
	return FSSK_ScreenshotHandle();
#endif
}

FSSK_ScreenshotHandle USSK_ScreenshotsLibrary::AddVRScreenshotToLibrary(TEnumAsByte<ESSK_VRScreenshotType> Type,
	FString FileName, FString VR_Filename)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return FSSK_ScreenshotHandle();
	}
	return SteamScreenshots()->AddVRScreenshotToLibrary(static_cast<EVRScreenshotType>(Type.GetValue()), TCHAR_TO_ANSI(*FileName), TCHAR_TO_ANSI(*VR_Filename));
#else
	return FSSK_ScreenshotHandle();
#endif
}

void USSK_ScreenshotsLibrary::HookScreenshots(bool bHook)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return;
	}
	SteamScreenshots()->HookScreenshots(bHook);
#endif
}

bool USSK_ScreenshotsLibrary::IsScreenshotsHooked()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return false;
	}
	return SteamScreenshots()->IsScreenshotsHooked();
#else
	return false;
#endif
}

bool USSK_ScreenshotsLibrary::SetLocation(FSSK_ScreenshotHandle Handle, FString Location)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return false;
	}
	return SteamScreenshots()->SetLocation(Handle.GetScreenshotHandle(), TCHAR_TO_ANSI(*Location));
#else
	return false;
#endif
}

bool USSK_ScreenshotsLibrary::TagPublishedFile(FSSK_ScreenshotHandle Handle, FSSK_PublishedFileId PublishedFileID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return false;
	}
	return SteamScreenshots()->TagPublishedFile(Handle.GetScreenshotHandle(), PublishedFileID.GetPublishedFileId());
#else
	return false;
#endif
}

bool USSK_ScreenshotsLibrary::TagUser(FSSK_ScreenshotHandle Handle, FSSK_SteamId SteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return false;
	}
	return SteamScreenshots()->TagUser(Handle.GetScreenshotHandle(), SteamID.GetSteamID());
#else
	return false;
#endif
}

void USSK_ScreenshotsLibrary::TriggerScreenshot()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return;
	}
	SteamScreenshots()->TriggerScreenshot();
#endif
}

FSSK_ScreenshotHandle USSK_ScreenshotsLibrary::WriteScreenshot(TArray<uint8> Data, int32 Width, int32 Height)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamScreenshots())
	{
		return FSSK_ScreenshotHandle();
	}
	return SteamScreenshots()->WriteScreenshot(Data.GetData(), Data.Num(), Width, Height);
#else
	return FSSK_ScreenshotHandle();
#endif
}


