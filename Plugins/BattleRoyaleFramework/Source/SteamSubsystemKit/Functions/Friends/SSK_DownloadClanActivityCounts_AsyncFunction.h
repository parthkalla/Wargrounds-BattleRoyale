// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_FriendsLibrary.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_DownloadClanActivityCounts_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDownloadClanActivityCountsComplete);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_DownloadClanActivityCounts_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Download Steam Clan Activity Counts",meta = (BlueprintInternalUseOnly = "true",Keywords="DownloadClanActivityCounts"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_DownloadClanActivityCounts_AsyncFunction* DownloadClanActivityCounts(const TArray<int64>& ClanIds);


	UPROPERTY(BlueprintAssignable)
	FOnDownloadClanActivityCountsComplete OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnDownloadClanActivityCountsComplete OnFailure;
private:
	TArray<int64> Var_ClanIds;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnDownloadClanActivityCounts(DownloadClanActivityCountsResult_t* DownloadClanActivityCountsResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_DownloadClanActivityCounts_AsyncFunction, DownloadClanActivityCountsResult_t> OnDownloadClanActivityCountsCallResult;
#endif
};
