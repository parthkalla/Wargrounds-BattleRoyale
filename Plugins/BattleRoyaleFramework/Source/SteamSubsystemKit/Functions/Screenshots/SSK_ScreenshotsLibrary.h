// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SSK_ScreenshotsLibrary.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_ScreenshotsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static FSSK_ScreenshotHandle AddScreenshotToLibrary(FString FileName, FString ThumbnailFileName, int32 Width, int32 Height);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static FSSK_ScreenshotHandle AddVRScreenshotToLibrary(TEnumAsByte<ESSK_VRScreenshotType> Type, FString FileName, FString VR_Filename);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static void HookScreenshots(bool bHook);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static bool IsScreenshotsHooked();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static bool SetLocation(FSSK_ScreenshotHandle Handle, FString Location);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static bool TagPublishedFile(FSSK_ScreenshotHandle Handle, FSSK_PublishedFileId PublishedFileID);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static bool TagUser(FSSK_ScreenshotHandle Handle, FSSK_SteamId SteamID);

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static void TriggerScreenshot();

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	static FSSK_ScreenshotHandle WriteScreenshot(TArray<uint8> Data, int32 Width, int32 Height);

};
