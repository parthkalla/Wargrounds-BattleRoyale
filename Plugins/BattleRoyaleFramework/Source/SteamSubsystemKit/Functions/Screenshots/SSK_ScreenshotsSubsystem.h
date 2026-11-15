// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_ScreenshotsSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnScreenshotReady, FSSK_ScreenshotHandle, ScreenshotHandle, const TEnumAsByte<ESSK_Result>&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnScreenshotRequested);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_ScreenshotsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_ScreenshotsSubsystem();
	~USSK_ScreenshotsSubsystem();
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	FOnScreenshotReady OnScreenshotReady;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Screenshots")
	FOnScreenshotRequested OnScreenshotRequested;

private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_ScreenshotsSubsystem, OnScreenshotReadyCallback, ScreenshotReady_t, m_CallbackScreenshotReady);
	STEAM_CALLBACK_MANUAL(USSK_ScreenshotsSubsystem, OnScreenshotRequestedCallback, ScreenshotRequested_t, m_CallbackScreenshotRequested);
#endif
};
