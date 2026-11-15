// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_VideoLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_VideoLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	UFUNCTION(BlueprintCallable, DisplayName = "Get OPF Settings", meta=(Keywords="GetOPFSettings"), Category="Steam Subsystem Kit || SDK Functions || Video")
	static void GetOPFSettings(FSSK_AppId AppID);

	UFUNCTION(BlueprintCallable, DisplayName = "Get OPF String For App", meta=(Keywords="GetOPFStringForApp"), Category="Steam Subsystem Kit || SDK Functions || Video")
	static bool GetOPFStringForApp(FSSK_AppId AppID, FString& OutString);

	UFUNCTION(BlueprintCallable, DisplayName = "Get Video URL", meta=(Keywords="GetVideoURL"), Category="Steam Subsystem Kit || SDK Functions || Video")
	static void GetVideoURL(FSSK_AppId AppID);

	UFUNCTION(BlueprintCallable, DisplayName = "Is Broadcasting", meta=(Keywords="IsBroadcasting"), Category="Steam Subsystem Kit || SDK Functions || Video")
	static bool IsBroadcasting(int32& OutNumViewers);

	
};
