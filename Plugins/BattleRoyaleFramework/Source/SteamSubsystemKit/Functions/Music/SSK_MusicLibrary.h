// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_MusicLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_MusicLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static bool IsEnabled();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static bool IsPlaying();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static TEnumAsByte<ESSK_AudioPlayback_Status> GetPlaybackStatus();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static float GetVolume();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static void Pause();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static void Play();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static void PlayNext();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static void PlayPrevious();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Music")
	static void SetVolume(float Volume);


};
