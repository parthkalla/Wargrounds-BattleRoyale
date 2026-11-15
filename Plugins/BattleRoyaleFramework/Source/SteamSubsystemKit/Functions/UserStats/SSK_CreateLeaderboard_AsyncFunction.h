// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_CreateLeaderboard_AsyncFunction.generated.h"

UENUM(BlueprintType)
enum ESSK_LeaderboardSortMethod
{
	LeaderboardSortMethodNone = 0 UMETA(DisplayName = "None"),	// no special display rules
	LeaderboardSortMethodAscending = 1 UMETA(DisplayName = "Ascending"),		// top-score is lowest number
	LeaderboardSortMethodDescending = 2 UMETA(DisplayName = "Descending"),	// top-score is highest number
};

UENUM(BlueprintType)
enum ESSK_LeaderboardDisplayType
{
	LeaderboardDisplayTypeNone = 0 UMETA(DisplayName = "None"),	// no special display rules
	LeaderboardDisplayTypeNumeric = 1 UMETA(DisplayName = "Numeric"),		// lower score is better
	LeaderboardDisplayTypeTimeSeconds = 2 UMETA(DisplayName = "TimeSeconds"),	// the duration is in seconds, the lower the value the better
	LeaderboardDisplayTypeTimeMilliSeconds = 3 UMETA(DisplayName = "TimeMilliSeconds"),	// the duration is in milliseconds, the lower the value the better,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCreateorFindLeaderboard_Delegate, int32, LeaderboardID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_CreateLeaderboard_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, DisplayName="Create or Find Steam Leaderboard",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || User Stats")
	static USSK_CreateLeaderboard_AsyncFunction* CreateLeaderboard(const FString& LeaderboardName,TEnumAsByte<ESSK_LeaderboardSortMethod> SortMethod, TEnumAsByte<ESSK_LeaderboardDisplayType> DisplayType);

	UPROPERTY(BlueprintAssignable)
	FCreateorFindLeaderboard_Delegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FCreateorFindLeaderboard_Delegate OnFailure;

	
private:
	FString Var_LeaderboardName;
	TEnumAsByte<ESSK_LeaderboardSortMethod> Var_SortMethod;
	TEnumAsByte<ESSK_LeaderboardDisplayType> Var_DisplayType;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	SteamAPICall_t CallbackHandle;
	void OnFindLeaderboard( LeaderboardFindResult_t *pResult, bool bIOFailure);
	CCallResult<USSK_CreateLeaderboard_AsyncFunction, LeaderboardFindResult_t> OnFindLeaderboardCallResult;
#endif
	virtual void Activate() override;
};
