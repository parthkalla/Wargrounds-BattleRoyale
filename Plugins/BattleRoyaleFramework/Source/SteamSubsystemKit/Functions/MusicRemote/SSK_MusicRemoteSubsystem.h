// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_SharedFile.h"
#include "SSK_MusicRemoteSubsystem.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerRemoteToFront);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerRemoteWillActivate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerRemoteWillDeactivate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMusicPlayerSelectsPlaylistEntry, int32, nID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMusicPlayerSelectsQueueEntry, int32, nID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMusicPlayerWantsLooped, bool, bEnable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerWantsPause);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMusicPlayerWantsPlayingRepeatStatus, int32, nStatus);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerWantsPlayNext);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerWantsPlayPrevious);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerWantsPlay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMusicPlayerWantsShuffled, bool, bShuffled);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMusicPlayerWantsVolume, float, NewVolume);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMusicPlayerWillQuit);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_MusicRemoteSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_MusicRemoteSubsystem();
	~USSK_MusicRemoteSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerRemoteToFront OnMusicPlayerRemoteToFront;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerRemoteWillActivate OnMusicPlayerRemoteWillActivate;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerRemoteWillDeactivate OnMusicPlayerRemoteWillDeactivate;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerSelectsPlaylistEntry OnMusicPlayerSelectsPlaylistEntry;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerSelectsQueueEntry OnMusicPlayerSelectsQueueEntry;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsLooped OnMusicPlayerWantsLooped;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsPause OnMusicPlayerWantsPause;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsPlayingRepeatStatus OnMusicPlayerWantsPlayingRepeatStatus;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsPlayNext OnMusicPlayerWantsPlayNext;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsPlayPrevious OnMusicPlayerWantsPlayPrevious;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsPlay OnMusicPlayerWantsPlay;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsShuffled OnMusicPlayerWantsShuffled;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWantsVolume OnMusicPlayerWantsVolume;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Music Remote")
	FOnMusicPlayerWillQuit OnMusicPlayerWillQuit;

private:
#if 0
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerRemoteToFrontCallbck, MusicPlayerRemoteToFront_t, m_CallbackMusicPlayerRemoteToFront);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerRemoteWillActivateCallbck, MusicPlayerRemoteWillActivate_t, m_CallbackMusicPlayerRemoteWillActivate);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerRemoteWillDeactivateCallbck, MusicPlayerRemoteWillDeactivate_t, m_CallbackMusicPlayerRemoteWillDeactivate);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerSelectsPlaylistEntryCallbck, MusicPlayerSelectsPlaylistEntry_t, m_CallbackMusicPlayerSelectsPlaylistEntry);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerSelectsQueueEntryCallbck, MusicPlayerSelectsQueueEntry_t, m_CallbackMusicPlayerSelectsQueueEntry);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsLoopedCallbck, MusicPlayerWantsLooped_t, m_CallbackMusicPlayerWantsLooped);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsPauseCallbck, MusicPlayerWantsPause_t, m_CallbackMusicPlayerWantsPause);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsPlayingRepeatStatusCallbck, MusicPlayerWantsPlayingRepeatStatus_t, m_CallbackMusicPlayerWantsPlayingRepeatStatus);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsPlayNextCallbck, MusicPlayerWantsPlayNext_t, m_CallbackMusicPlayerWantsPlayNext);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsPlayPreviousCallbck, MusicPlayerWantsPlayPrevious_t, m_CallbackMusicPlayerWantsPlayPrevious);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsPlayCallbck, MusicPlayerWantsPlay_t, m_CallbackMusicPlayerWantsPlay);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsShuffledCallbck, MusicPlayerWantsShuffled_t, m_CallbackMusicPlayerWantsShuffled);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWantsVolumeCallbck, MusicPlayerWantsVolume_t, m_CallbackMusicPlayerWantsVolume);
	STEAM_CALLBACK_MANUAL(USSK_MusicRemoteSubsystem, OnMusicPlayerWillQuitCallbck, MusicPlayerWillQuit_t, m_CallbackMusicPlayerWillQuit);
#endif
};
