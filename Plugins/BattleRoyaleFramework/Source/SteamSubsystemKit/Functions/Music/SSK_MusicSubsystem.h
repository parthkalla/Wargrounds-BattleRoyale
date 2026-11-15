// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_MusicSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlaybackStatusHasChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVolumeHasChanged, float, Volume);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_MusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	USSK_MusicSubsystem();
	~USSK_MusicSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	FPlaybackStatusHasChanged PlaybackStatusHasChanged;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	FVolumeHasChanged VolumeHasChanged;

private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_MusicSubsystem, OnPlaybackStatusHasChanged, PlaybackStatusHasChanged_t, m_CallbackPlaybackStatusHasChanged);
	STEAM_CALLBACK_MANUAL(USSK_MusicSubsystem, OnVolumeHasChanged, VolumeHasChanged_t, m_CallbackVolumeHasChanged);
#endif
};
