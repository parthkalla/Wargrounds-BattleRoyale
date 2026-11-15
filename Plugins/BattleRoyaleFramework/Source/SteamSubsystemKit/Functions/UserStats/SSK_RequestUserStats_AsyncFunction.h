// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_RequestUserStats_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRequestUserStats_Delegate, TEnumAsByte<ESSK_Result>, Result);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestUserStats_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
	
public:

	UFUNCTION(BlueprintCallable, DisplayName = "Request Steam User Stats", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || User Stats")
	static USSK_RequestUserStats_AsyncFunction* RequestUserStats(FSSK_SteamId SteamID);
	
	UPROPERTY(BlueprintAssignable)
	FRequestUserStats_Delegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FRequestUserStats_Delegate OnFailure;

private:
	FSSK_SteamId m_SteamID;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnUserStatsReceived(UserStatsReceived_t* UserStatsReceived, bool bIOFailure);
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_RequestUserStats_AsyncFunction, UserStatsReceived_t> m_OnUserStatsReceived;
#endif
	virtual void Activate() override;

};
