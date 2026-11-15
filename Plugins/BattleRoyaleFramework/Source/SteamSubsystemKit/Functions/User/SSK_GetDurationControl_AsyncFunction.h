// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_GetDurationControl_AsyncFunction.generated.h"

UENUM(BlueprintType)
enum ESSK_DurationControlNotification
{
	DurationControlNotification_None = 0 UMETA(DisplayName = "None"),
	DurationControlNotification_1Hour = 1 UMETA(DisplayName = "1 Hour"),
	DurationControlNotification_3Hours = 2 UMETA(DisplayName = "3 Hours"),
	DurationControlNotification_HalfProgress = 3 UMETA(DisplayName = "Half Progress"),
	DurationControlNotification_ExitSoon_3h = 4 UMETA(DisplayName = "Exit Soon 3h"),
	DurationControlNotification_ExitSoon_5h = 4 UMETA(DisplayName = "Exit Soon 5h"),
	DurationControlNotification_ExitSoon_Night = 4 UMETA(DisplayName = "Exit Soon Night"),
};

UENUM(BlueprintType)
enum ESSK_DurationControlProgress
{
	DurationControlProgress_Full = 0 UMETA(DisplayName = "Full"),
	DurationControlProgress_Half = 1 UMETA(DisplayName = "Half"),
	DurationControlProgress_None = 2 UMETA(DisplayName = "None"),
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnDurationControl,TEnumAsByte<ESSK_Result>,Result, TEnumAsByte<ESSK_DurationControlNotification>,Notification, TEnumAsByte<ESSK_DurationControlProgress>,Progress, int32, SecsLast5h,bool, bApplicable, int32, AppID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_GetDurationControl_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Get Duration Control",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || User")
	static USSK_GetDurationControl_AsyncFunction* GetDurationControl();

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User")
	FOnDurationControl OnSuccess;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User")
	FOnDurationControl OnFailure;
private:
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	SteamAPICall_t m_SteamAPICall;
	CCallResult<USSK_GetDurationControl_AsyncFunction, DurationControl_t> m_Callback;
	void OnDurationControl(DurationControl_t* DurationControl, bool bIOFailure);
#endif
};
