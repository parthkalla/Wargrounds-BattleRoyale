// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UtilsSubsystem.h"

#include "SSK_SharedFile.h"
#include "Async/Async.h"

USSK_UtilsSubsystem::USSK_UtilsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackGamepadTextInputDismissed.Register(this, &USSK_UtilsSubsystem::OnGamepadTextInputDismissedCallbck);
	m_CallbackIPCountry.Register(this, &USSK_UtilsSubsystem::OnIPCountryCallbck);
	m_CallbackLowBatteryPower.Register(this, &USSK_UtilsSubsystem::OnLowBatteryPowerCallbck);
	m_CallbackAppResumingFromSuspend.Register(this, &USSK_UtilsSubsystem::OnAppResumingFromSuspendCallbck);
	m_CallbackSteamShutdown.Register(this, &USSK_UtilsSubsystem::OnSteamShutdownCallbck);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackGamepadTextInputDismissed.SetGameserverFlag();
	m_CallbackIPCountry.SetGameserverFlag();
	m_CallbackLowBatteryPower.SetGameserverFlag();
	m_CallbackAppResumingFromSuspend.SetGameserverFlag();
	m_CallbackSteamShutdown.SetGameserverFlag();
}
#endif
}

USSK_UtilsSubsystem::~USSK_UtilsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackGamepadTextInputDismissed.SetGameserverFlag();
	m_CallbackIPCountry.SetGameserverFlag();
	m_CallbackLowBatteryPower.SetGameserverFlag();
	m_CallbackAppResumingFromSuspend.SetGameserverFlag();
	m_CallbackSteamShutdown.SetGameserverFlag();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)

void USSK_UtilsSubsystem::OnGamepadTextInputDismissedCallbck(GamepadTextInputDismissed_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGamepadTextInputDismissed.Broadcast(Param.m_bSubmitted, Param.m_unSubmittedText);
	});
}

void USSK_UtilsSubsystem::OnIPCountryCallbck(IPCountry_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
		{
			OnIPCountry.Broadcast();
		});
}

void USSK_UtilsSubsystem::OnLowBatteryPowerCallbck(LowBatteryPower_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
		{
			OnLowBatteryPower.Broadcast(Param.m_nMinutesBatteryLeft);
		});
}

void USSK_UtilsSubsystem::OnAppResumingFromSuspendCallbck(AppResumingFromSuspend_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
		{
			OnAppResumingFromSuspend.Broadcast();
		});
}

void USSK_UtilsSubsystem::OnSteamShutdownCallbck(SteamShutdown_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
		{
			OnSteamShutdown.Broadcast();
		});
}

#endif