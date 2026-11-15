// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_FindLeaderboard_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFindLeaderboard_Delegate, int32, LeaderboardID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_FindLeaderboard_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Find Steam Leaderboard",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || User Stats")
	static USSK_FindLeaderboard_AsyncFunction* FindLeaderboard(const FString& LeaderboardName);
	
	UPROPERTY(BlueprintAssignable)
	FFindLeaderboard_Delegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FFindLeaderboard_Delegate OnFailure;
private:
	virtual void Activate() override;
	FString Var_LeaderboardName;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	SteamAPICall_t CallbackHandle;
	void OnFindLeaderboard(LeaderboardFindResult_t* pResult, bool bIOFailure);
	CCallResult<USSK_FindLeaderboard_AsyncFunction, LeaderboardFindResult_t> OnFindLeaderboardCallResult;
#endif
};
