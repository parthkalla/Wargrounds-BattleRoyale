// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_TimelineLibrary.h"
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
#else
#include "isteamtimeline.h"
#endif
#endif

void USSK_TimelineLibrary::SetTimelineStateDescription(FString pchDescription, float flTimeDelta)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	UE_LOG(LogTemp, Warning, TEXT("Steam Subsystem Kit: SetTimelineStateDescription is not available with Github version of the plugin as the SDK Version is older than 1.60"));
#else
	if(!SteamTimeline())
	{
		return;
	}
	SteamTimeline()->SetTimelineStateDescription(TCHAR_TO_ANSI(*pchDescription), flTimeDelta);
#endif
#endif
}

void USSK_TimelineLibrary::ClearTimelineStateDescription(float flTimeDelta)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	UE_LOG(LogTemp, Warning, TEXT("Steam Subsystem Kit: SetTimelineStateDescription is not available with Github version of the plugin as the SDK Version is older than 1.60"));
#else
	if(!SteamTimeline())
	{
		return;
	}
	SteamTimeline()->ClearTimelineStateDescription(flTimeDelta);
#endif
#endif
}

void USSK_TimelineLibrary::AddTimelineEvent(FString pchIcon, FString pchTitle, FString pchDescription, int32 unPriority,
	float flStartOffsetSeconds, float flDurationSecondsm, TEnumAsByte<ESSK_TimelineEventClipPriority> ePossibleClip)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	UE_LOG(LogTemp, Warning, TEXT("Steam Subsystem Kit: SetTimelineStateDescription is not available with Github version of the plugin as the SDK Version is older than 1.60"));
#else
	if(!SteamTimeline())
	{
		return;
	}
	SteamTimeline()->AddTimelineEvent(TCHAR_TO_ANSI(*pchIcon), TCHAR_TO_ANSI(*pchTitle), TCHAR_TO_ANSI(*pchDescription), unPriority, flStartOffsetSeconds, flDurationSecondsm, static_cast<ETimelineEventClipPriority>(ePossibleClip.GetValue()));
#endif
#endif
}

void USSK_TimelineLibrary::SetTimelineGameMode(TEnumAsByte<ESSK_TimelineGameMode> eMode)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	UE_LOG(LogTemp, Warning, TEXT("Steam Subsystem Kit: SetTimelineStateDescription is not available with Github version of the plugin as the SDK Version is older than 1.60"));
#else
	if(!SteamTimeline())
	{
		return;
	}
	SteamTimeline()->SetTimelineGameMode(static_cast<ETimelineGameMode>(eMode.GetValue()));
#endif
#endif
}
