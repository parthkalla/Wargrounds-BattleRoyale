// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_RequestGlobalStats_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_RequestGlobalStatsDel, TEnumAsByte<ESSK_Result>, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestGlobalStats_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName = "Request Steam Global Stats", meta = (BlueprintInternalUseOnly = "true"), Category = "Steam Subsystem Kit || SDK Functions || User Stats")
	static USSK_RequestGlobalStats_AsyncFunction* RequestGlobalStats(int32 HistoryDays);
	
	UPROPERTY(BlueprintAssignable)
	FSSK_RequestGlobalStatsDel OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FSSK_RequestGlobalStatsDel OnFailure;
private:
	int32 Var_HistoryDays;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnRequestGlobalStats(GlobalStatsReceived_t* GlobalStatsReceived, bool bIOFailure);
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_RequestGlobalStats_AsyncFunction, GlobalStatsReceived_t> m_OnRequestGlobalStatsCallResult;
#endif
	
};
