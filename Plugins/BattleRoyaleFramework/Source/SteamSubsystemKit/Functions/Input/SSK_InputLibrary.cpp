// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_InputLibrary.h"
#include "HAL/Platform.h"
#include "Misc/ScopeLock.h"

void USSK_InputLibrary::ActivateActionSet(FSSK_InputHandle InputHandle, FSSK_InputActionSetHandle ActionSetHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->ActivateActionSet(InputHandle.Result, ActionSetHandle.Result);
#endif
}

void USSK_InputLibrary::ActivateActionSetLayer(FSSK_InputHandle InputHandle,
	FSSK_InputActionSetHandle ActionSetLayerHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->ActivateActionSetLayer(InputHandle.Result, ActionSetLayerHandle.Result);
#endif
}

void USSK_InputLibrary::DeactivateActionSetLayer(FSSK_InputHandle InputHandle,
	FSSK_InputActionSetHandle ActionSetLayerHandle)
{
	#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->DeactivateActionSetLayer(InputHandle.Result, ActionSetLayerHandle.Result);
#endif
}

void USSK_InputLibrary::DeactivateAllActionSetLayers(FSSK_InputHandle InputHandle)
{
}

int64 USSK_InputLibrary::GetActiveActionSetLayers(FSSK_InputHandle InputHandle,	TArray<FSSK_InputActionSetHandle>& ActionSetHandles)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return 0;
	}
	TArray<InputActionSetHandle_t> LocalHandle;
	LocalHandle.SetNum(STEAM_INPUT_MAX_ACTIVE_LAYERS);
	auto Result = SteamInput()->GetActiveActionSetLayers(InputHandle.Result, LocalHandle.GetData());
	for(auto Handle : LocalHandle)
	{
		ActionSetHandles.Add(Handle);
	}
	return Result;
#else
	return 0;
#endif
}

FSSK_InputActionSetHandle USSK_InputLibrary::GetActionSetHandle(FString ActionSetName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputActionSetHandle();
	}
	return FSSK_InputActionSetHandle(SteamInput()->GetActionSetHandle(TCHAR_TO_ANSI(*ActionSetName)));
#else
	return FSSK_InputActionSetHandle();
#endif
}

FSSK_InputAnalogActionData USSK_InputLibrary::GetAnalogActionData(FSSK_InputHandle InputHandle,
	FSSK_InputAnalogActionHandle AnalogActionHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputAnalogActionData();
	}
	return SteamInput()->GetAnalogActionData(InputHandle.Result, AnalogActionHandle.Result);
#else
	return FSSK_InputAnalogActionData();
#endif
}

FSSK_InputAnalogActionHandle USSK_InputLibrary::GetAnalogActionHandle(FString AnalogActionName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputAnalogActionHandle();
	}
	return FSSK_InputAnalogActionHandle(SteamInput()->GetAnalogActionHandle(TCHAR_TO_ANSI(*AnalogActionName)));
#else
	return FSSK_InputAnalogActionHandle();
#endif
}

int64 USSK_InputLibrary::GetAnalogActionOrigins(FSSK_InputHandle InputHandle, FSSK_InputActionSetHandle ActionSetHandle,
	FSSK_InputAnalogActionHandle AnalogActionHandle, TArray<TEnumAsByte<ESSK_InputActionOrigin>>& OriginsOut)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return 0;
	}
	// Clear output array first to avoid stale data
	OriginsOut.Empty();
	
	TArray<EInputActionOrigin> LocalOrigins;
	LocalOrigins.SetNum(STEAM_INPUT_MAX_ORIGINS);
	// Initialize array to None to ensure no uninitialized values
	for(int32 i = 0; i < LocalOrigins.Num(); i++)
	{
		LocalOrigins[i] = k_EInputActionOrigin_None;
	}
	
	auto Result = SteamInput()->GetAnalogActionOrigins(InputHandle.Result, ActionSetHandle.Result, AnalogActionHandle.Result, LocalOrigins.GetData());
	
	// Debug logging to see what Steam is actually returning - Will be removed in future when we are sure it is working
	UE_LOG(LogTemp, Warning, TEXT("[SIK] GetAnalogActionOrigins: Result count = %d, InputHandle = %llu, ActionSetHandle = %llu, AnalogActionHandle = %llu"), 
		Result, InputHandle.Result, ActionSetHandle.Result, AnalogActionHandle.Result);
	
	// Only process the valid origins returned by Steam (Result contains the count)
	for(int32 i = 0; i < Result && i < LocalOrigins.Num(); i++)
	{
		// Debug logging for each origin
		UE_LOG(LogTemp, Warning, TEXT("[SIK] GetAnalogActionOrigins: Origin[%d] = %d (raw Steam value)"), i, (int32)LocalOrigins[i]);
		
		if(LocalOrigins[i] != k_EInputActionOrigin_None)
		{
			ESSK_InputActionOrigin ConvertedOrigin = static_cast<ESSK_InputActionOrigin>(LocalOrigins[i]);
			UE_LOG(LogTemp, Warning, TEXT("[SIK] GetAnalogActionOrigins: Adding origin[%d] = %d (converted to ESIK enum)"), i, (int32)ConvertedOrigin);
			OriginsOut.Add(ConvertedOrigin);
		}
	}
	return Result;
#else
	return 0;
#endif
}

int64 USSK_InputLibrary::GetConnectedControllers(TArray<FSSK_InputHandle>& HandlesOut)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return 0;
	}
	TArray<InputHandle_t> LocalHandles;
	LocalHandles.SetNum(STEAM_INPUT_MAX_COUNT);
	auto Result = SteamInput()->GetConnectedControllers(LocalHandles.GetData());
	for(auto Handle : LocalHandles)
	{
		HandlesOut.Add(Handle);
	}
	return Result;
#else
	return 0;
#endif
}

FSSK_InputHandle USSK_InputLibrary::GetControllerForGamepadIndex(int32 Index)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputHandle();
	}
	return SteamInput()->GetControllerForGamepadIndex(Index);
#else
	return FSSK_InputHandle();
#endif
}

FSSK_InputActionSetHandle USSK_InputLibrary::GetCurrentActionSet(FSSK_InputHandle InputHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputActionSetHandle();
	}
	return FSSK_InputActionSetHandle(SteamInput()->GetCurrentActionSet(InputHandle.Result));
#else
	return FSSK_InputActionSetHandle();
#endif
}

FSSK_InputDigitalActionData USSK_InputLibrary::GetDigitalActionData(FSSK_InputHandle InputHandle,
                                                                    FSSK_InputDigitalActionHandle DigitalActionHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputDigitalActionData();
	}
	return SteamInput()->GetDigitalActionData(InputHandle.Result, DigitalActionHandle.Result);
#else
	return FSSK_InputDigitalActionData();
#endif
}

FSSK_InputDigitalActionHandle USSK_InputLibrary::GetDigitalActionHandle(FString DigitalActionName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputDigitalActionHandle();
	}
	return SteamInput()->GetDigitalActionHandle(TCHAR_TO_ANSI(*DigitalActionName));
#else
	return FSSK_InputDigitalActionHandle();
#endif
}

int64 USSK_InputLibrary::GetGamepadIndexForController(FSSK_InputHandle InputHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return 0;
	}
	return SteamInput()->GetGamepadIndexForController(InputHandle.Result);
#else
	return 0;
#endif
}

FString USSK_InputLibrary::GetGlyphForActionOrigin(TEnumAsByte<ESSK_InputActionOrigin> Origin)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FString();
	}
	return TCHAR_TO_UTF8(SteamInput()->GetGlyphForActionOrigin_Legacy(static_cast<EInputActionOrigin>(Origin.GetValue())));
#else
	return FString();
#endif
}

ESSK_SteamInputType USSK_InputLibrary::GetInputTypeForHandle(FSSK_InputHandle InputHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return ESSK_SteamInputType::ESSK_SteamInputType_Unknown;
	}
	return static_cast<ESSK_SteamInputType>(SteamInput()->GetInputTypeForHandle(InputHandle.Result));
#else
	return ESSK_SteamInputType::ESSK_SteamInputType_Unknown;
#endif
}

FSSK_InputMotionData USSK_InputLibrary::GetMotionData(FSSK_InputHandle InputHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FSSK_InputMotionData();
	}
	return SteamInput()->GetMotionData(InputHandle.Result);
#else
	return FSSK_InputMotionData();
#endif
}

FString USSK_InputLibrary::GetStringForActionOrigin(TEnumAsByte<ESSK_InputActionOrigin> Origin)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return FString();
	}
	return SteamInput()->GetStringForActionOrigin(static_cast<EInputActionOrigin>(Origin.GetValue()));
#else
	return FString();
#endif
}

bool USSK_InputLibrary::Init(bool bExplicitlyCallRunFrame)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return false;
	}
	return SteamInput()->Init(bExplicitlyCallRunFrame);
#else
	return false;
#endif
}

void USSK_InputLibrary::RunFrame()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->RunFrame();
#endif
}

void USSK_InputLibrary::SetDualSenseTriggerEffect(FSSK_InputHandle InputHandle, FSSK_ScePadTriggerEffectCommand L2,
	FSSK_ScePadTriggerEffectCommand R2)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	ScePadTriggerEffectParam LocalParam;
	LocalParam.command[SCE_PAD_TRIGGER_EFFECT_PARAM_INDEX_FOR_R2] = R2.ToStruct();
	LocalParam.command[SCE_PAD_TRIGGER_EFFECT_PARAM_INDEX_FOR_L2] = L2.ToStruct();
	SteamInput()->SetDualSenseTriggerEffect(InputHandle.Result, &LocalParam);
#endif
}

void USSK_InputLibrary::SetLEDColor(FSSK_InputHandle InputHandle, FLinearColor Color,
	TEnumAsByte<ESSK_SteamControllerLEDFlag> LEDFlag)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->SetLEDColor(InputHandle.Result, Color.R, Color.G, Color.B, static_cast<ESteamControllerLEDFlag>(LEDFlag.GetValue()));
#endif
}

bool USSK_InputLibrary::ShowBindingPanel(FSSK_InputHandle InputHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return false;
	}
	return SteamInput()->ShowBindingPanel(InputHandle.Result);
#else
	return false;
#endif
}

bool USSK_InputLibrary::Shutdown()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return false;
	}
	return SteamInput()->Shutdown();
#else
	return false;
#endif
}

void USSK_InputLibrary::StopAnalogActionMomentum(FSSK_InputHandle InputHandle,
	FSSK_InputAnalogActionHandle AnalogActionHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->StopAnalogActionMomentum(InputHandle.Result, AnalogActionHandle.Result);
#endif
}

void USSK_InputLibrary::TriggerHapticPulse(FSSK_InputHandle InputHandle, TEnumAsByte<ESSK_SteamControllerPad> TargetPad,
	uint8 DurationMicroSec)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->Legacy_TriggerHapticPulse(InputHandle.Result, static_cast<ESteamControllerPad>(TargetPad.GetValue()), DurationMicroSec);
#endif
}

void USSK_InputLibrary::TriggerRepeatedHapticPulse(FSSK_InputHandle InputHandle,
	TEnumAsByte<ESSK_SteamControllerPad> TargetPad, uint8 DurationMicroSec, uint8 OffMicroSec, uint8 Repeat,
	uint8 Flags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->Legacy_TriggerRepeatedHapticPulse(InputHandle.Result, static_cast<ESteamControllerPad>(TargetPad.GetValue()), DurationMicroSec, OffMicroSec, Repeat, Flags);
#endif
}

void USSK_InputLibrary::TriggerVibration(FSSK_InputHandle InputHandle, uint8 LeftSpeed, uint8 RightSpeed)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->TriggerVibration(InputHandle.Result, LeftSpeed, RightSpeed);
#endif
}

void USSK_InputLibrary::TriggerVibrationExtended(FSSK_InputHandle InputHandle, uint8 LeftSpeed, uint8 RightSpeed,
	uint8 LeftTriggerSpeed, uint8 RightTriggerSpeed)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return;
	}
	SteamInput()->TriggerVibrationExtended(InputHandle.Result, LeftSpeed, RightSpeed, LeftTriggerSpeed, RightTriggerSpeed);
#endif
}

TEnumAsByte<ESSK_InputActionOrigin> USSK_InputLibrary::GetActionOriginFromXboxOrigin(FSSK_InputHandle InputHandle,
	TEnumAsByte<ESSK_XboxOrigin> XboxOrigin)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return ESSK_InputActionOrigin::ESSK_InputActionOrigin_None;
	}
	return static_cast<ESSK_InputActionOrigin>(SteamInput()->GetActionOriginFromXboxOrigin(InputHandle.Result, static_cast<EXboxOrigin>(XboxOrigin.GetValue())));
#else
	return ESSK_InputActionOrigin::ESSK_InputActionOrigin_None;
#endif
}

bool USSK_InputLibrary::GetDeviceBindingRevision(FSSK_InputHandle InputHandle, int32& Major, int32& Minor)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return false;
	}
	int LocalMajor;
	int LocalMinor;
	auto Result = SteamInput()->GetDeviceBindingRevision(InputHandle.Result, &LocalMajor, &LocalMinor);
	Major = LocalMajor;
	Minor = LocalMinor;
	return Result;
#else
	return false;
#endif
}

int64 USSK_InputLibrary::GetRemotePlaySessionID(FSSK_InputHandle InputHandle)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return 0;
	}
	return SteamInput()->GetRemotePlaySessionID(InputHandle.Result);
#else
	return 0;
#endif
}

TEnumAsByte<ESSK_InputActionOrigin> USSK_InputLibrary::TranslateActionOrigin(TEnumAsByte<ESSK_SteamInputType> eDestinationInputType, TEnumAsByte<ESSK_InputActionOrigin> eSourceActionOrigin)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		return ESSK_InputActionOrigin::ESSK_InputActionOrigin_None;
	}
	return static_cast<ESSK_InputActionOrigin>(SteamInput()->TranslateActionOrigin(static_cast<ESteamInputType>(eDestinationInputType.GetValue()), static_cast<EInputActionOrigin>(eSourceActionOrigin.GetValue())));
#else
	return ESSK_InputActionOrigin::ESSK_InputActionOrigin_None;
#endif
}

int64 USSK_InputLibrary::GetDigitalActionOrigins(FSSK_InputHandle InputHandle,
                                                 FSSK_InputActionSetHandle ActionSetHandle, FSSK_InputDigitalActionHandle DigitalActionHandle,
                                                 TArray<TEnumAsByte<ESSK_InputActionOrigin>>& OriginsOut)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInput())
	{
		OriginsOut.Empty();
		return 0;
	}
	// Clear output array first to avoid stale data
	OriginsOut.Empty();
	
	TArray<EInputActionOrigin> LocalOrigins;
	LocalOrigins.SetNum(STEAM_INPUT_MAX_ORIGINS);
	// Initialize array to None to ensure no uninitialized values
	for(int32 i = 0; i < LocalOrigins.Num(); i++)
	{
		LocalOrigins[i] = k_EInputActionOrigin_None;
	}
	
	auto Result = SteamInput()->GetDigitalActionOrigins(InputHandle.Result, ActionSetHandle.Result, DigitalActionHandle.Result, LocalOrigins.GetData());
	
	// Debug logging to see what Steam is actually returning
	UE_LOG(LogTemp, Warning, TEXT("[SIK] GetDigitalActionOrigins: Result count = %d, InputHandle = %llu, ActionSetHandle = %llu, DigitalActionHandle = %llu"), 
		Result, InputHandle.Result, ActionSetHandle.Result, DigitalActionHandle.Result);
	
	// Only process the valid origins returned by Steam (Result contains the count)
	// Steam API returns the number of origins filled in the array
	for(int32 i = 0; i < Result && i < LocalOrigins.Num(); i++)
	{
		// Debug logging for each origin
		UE_LOG(LogTemp, Warning, TEXT("[SIK] GetDigitalActionOrigins: Origin[%d] = %d (raw Steam value)"), i, (int32)LocalOrigins[i]);
		
		// Only add non-None origins
		if(LocalOrigins[i] != k_EInputActionOrigin_None)
		{
			ESSK_InputActionOrigin ConvertedOrigin = static_cast<ESSK_InputActionOrigin>(LocalOrigins[i]);
			UE_LOG(LogTemp, Warning, TEXT("[SIK] GetDigitalActionOrigins: Adding origin[%d] = %d (converted to ESIK enum)"), i, (int32)ConvertedOrigin);
			OriginsOut.Add(ConvertedOrigin);
		}
	}
	return Result;
#else
	OriginsOut.Empty();
	return 0;
#endif
}
