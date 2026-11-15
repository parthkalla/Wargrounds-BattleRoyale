// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_UploadLeaderboardScore_AsyncFunction.generated.h"

UENUM(BlueprintType)
enum ESSK_LeaderboardUploadScoreMethod
{
	LeaderboardUploadScoreMethodNone = 0 UMETA(DisplayName = "None"),
	LeaderboardUploadScoreMethodKeepBest = 1 UMETA(DisplayName = "Keep Best"),		// Leaderboard will keep user's best score
	LeaderboardUploadScoreMethodForceUpdate = 2 UMETA(DisplayName = "Force Update"),	// Leaderboard will always update user's score
};

USTRUCT(BlueprintType)
struct FSSK_LeaderboardScoreUploaded
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Steam Subsystem Kit || User Stats")
	int32 LeaderboardId = 0;

	UPROPERTY(BlueprintReadOnly, Category="Steam Subsystem Kit || User Stats")
	int32 Score = 0;

	UPROPERTY(BlueprintReadOnly, Category="Steam Subsystem Kit || User Stats")
	bool bScoreChanged = false;

	UPROPERTY(BlueprintReadOnly, Category="Steam Subsystem Kit || User Stats")
	int32 GlobalRankNew = -1;

	UPROPERTY(BlueprintReadOnly, Category="Steam Subsystem Kit || User Stats")
	int32 GlobalRankPrevious = -1;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLeaderboardScoreUploaded_Delegate, const FSSK_LeaderboardScoreUploaded&, LeaderboardScoreUploaded);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UploadLeaderboardScore_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Upload Steam Leaderboard Score",meta = (BlueprintInternalUseOnly = "true",Keywords="UploadLeaderboardScore"), Category="Steam Subsystem Kit || SDK Functions || User Stats")
	static USSK_UploadLeaderboardScore_AsyncFunction* UploadLeaderboardScore(int32 LeaderboardId, TEnumAsByte<ESSK_LeaderboardUploadScoreMethod> UploadScoreMethod, int32 Score, const TArray<int32>& ScoreDetails);

	UPROPERTY(BlueprintAssignable)
	FLeaderboardScoreUploaded_Delegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FLeaderboardScoreUploaded_Delegate OnFailure;
	
private:
	TEnumAsByte<ESSK_LeaderboardUploadScoreMethod> Var_UploadScoreMethod;
	int32 Var_LeaderboardId;
	int32 Var_Score;
	TArray<int32> Var_ScoreDetails;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnUploadLeaderboardScore(LeaderboardScoreUploaded_t* LeaderboardScoreUploaded, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_UploadLeaderboardScore_AsyncFunction, LeaderboardScoreUploaded_t> OnUploadLeaderboardScoreCallResult;
#endif
};
