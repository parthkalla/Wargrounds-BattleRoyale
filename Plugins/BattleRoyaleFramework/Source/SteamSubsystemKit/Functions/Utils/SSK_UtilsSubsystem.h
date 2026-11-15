// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_UtilsSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGamepadTextInputDismissed, bool, bSubmitted, int32, nSubmittedText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnIPCountry);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLowBatteryPower, int32, nMinutesBatteryLeft);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAppResumingFromSuspend);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSteamShutdown);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UtilsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_UtilsSubsystem();
	~USSK_UtilsSubsystem();
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | Utils")
	FOnGamepadTextInputDismissed OnGamepadTextInputDismissed;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | Utils")
	FOnIPCountry OnIPCountry;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | Utils")
	FOnLowBatteryPower OnLowBatteryPower;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | Utils")
	FOnAppResumingFromSuspend OnAppResumingFromSuspend;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | Utils")
	FOnSteamShutdown OnSteamShutdown;
	
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_UtilsSubsystem, OnGamepadTextInputDismissedCallbck, GamepadTextInputDismissed_t, m_CallbackGamepadTextInputDismissed);
	STEAM_CALLBACK_MANUAL(USSK_UtilsSubsystem, OnIPCountryCallbck, IPCountry_t, m_CallbackIPCountry);
	STEAM_CALLBACK_MANUAL(USSK_UtilsSubsystem, OnLowBatteryPowerCallbck, LowBatteryPower_t, m_CallbackLowBatteryPower);
	STEAM_CALLBACK_MANUAL(USSK_UtilsSubsystem, OnAppResumingFromSuspendCallbck, AppResumingFromSuspend_t, m_CallbackAppResumingFromSuspend);
	STEAM_CALLBACK_MANUAL(USSK_UtilsSubsystem, OnSteamShutdownCallbck, SteamShutdown_t, m_CallbackSteamShutdown);
#endif
};
