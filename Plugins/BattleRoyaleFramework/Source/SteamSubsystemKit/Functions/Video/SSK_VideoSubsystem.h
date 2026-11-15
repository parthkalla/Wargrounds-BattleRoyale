// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_VideoSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGetOPFSettingsResult, FSSK_AppId, AppID, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGetVideoURLResult, FSSK_AppId, AppID, TEnumAsByte<ESSK_Result>, Result, FString, URL);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_VideoSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	USSK_VideoSubsystem();
	~USSK_VideoSubsystem();
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | SDK Functions | Video")
	FOnGetOPFSettingsResult OnGetOPFSettingsResult;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | SDK Functions | Video")
	FOnGetVideoURLResult OnGetVideoURLResult;

	
	
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	//GetOPFSettingsResult_t
	STEAM_CALLBACK_MANUAL(USSK_VideoSubsystem, OnGetOPFSettingsResultCallbck, GetOPFSettingsResult_t, m_CallbackGetOPFSettingsResult);
	//GetVideoURLResult_t
	STEAM_CALLBACK_MANUAL(USSK_VideoSubsystem, OnGetVideoURLResultCallbck, GetVideoURLResult_t, m_CallbackGetVideoURLResult);
#endif
};
