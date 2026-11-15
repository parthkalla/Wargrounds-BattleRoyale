// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "SSK_SoundWaveProcedural.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SoundWaveProcedural : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || User", meta = (DisplayName = "Queue Audio"))
	void SSK_QueueAudio(const TArray<uint8>& AudioData);
	
};
