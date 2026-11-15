// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_UserStatsSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGlobalAchievementPercentagesReady, TEnumAsByte<ESSK_Result>, Result, int64, GameID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGlobalStatsReceived, TEnumAsByte<ESSK_Result>, Result, int64, GameID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLeaderboardFindResult, FSSK_SteamLeaderboard, Leaderboard, bool, bLeaderboardFound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnLeaderboardScoresDownloaded, FSSK_SteamLeaderboard, Leaderboard, FSSK_SteamLeaderboardEntries, Entries, int32, EntryCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FOnLeaderboardScoreUploaded, bool, bSuccess, FSSK_SteamLeaderboard, Leaderboard, int32, Score, bool, bScoreChanged, int32, GlobalRank, int32, PreviousGlobalRank);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNumberOfCurrentPlayers, int32, NumberOfPlayers);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnUserAchievementIconFetched, int32, Gameid, FString, AchievementName, bool, bIconFound, int32, IconHandle);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnUserAchievementStored, int64, GameID, bool, bGroupAchievement, FString, AchievementName, int32, CurProgress, int32, MaxProgress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnUserStatsReceived, int64, GameID, TEnumAsByte<ESSK_Result>, Result, FSSK_SteamId, steamIDUser);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnUserStatsStored, int64, GameID, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUserStatsUnloaded, FSSK_SteamId, steamIDUser);



UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UserStatsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_UserStatsSubsystem();
	~USSK_UserStatsSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnGlobalAchievementPercentagesReady OnGlobalAchievementPercentagesReady;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnGlobalStatsReceived OnGlobalStatsReceived;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnLeaderboardFindResult OnLeaderboardFindResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnLeaderboardScoresDownloaded OnLeaderboardScoresDownloaded;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnLeaderboardScoreUploaded OnLeaderboardScoreUploaded;
	

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnNumberOfCurrentPlayers OnNumberOfCurrentPlayers;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnUserAchievementIconFetched OnUserAchievementIconFetched;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnUserAchievementStored OnUserAchievementStored;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnUserStatsReceived OnUserStatsReceived;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnUserStatsStored OnUserStatsStored;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User Stats")
	FOnUserStatsUnloaded OnUserStatsUnloaded;
	
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	//GlobalAchievementPercentagesReady_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnGlobalAchievementPercentagesReadyCallbck, GlobalAchievementPercentagesReady_t, m_CallbackGlobalAchievementPercentagesReady);
	//GlobalStatsReceived_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnGlobalStatsReceivedCallbck, GlobalStatsReceived_t, m_CallbackGlobalStatsReceived);
	//LeaderboardFindResult_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnLeaderboardFindResultCallbck, LeaderboardFindResult_t, m_CallbackLeaderboardFindResult);
	//LeaderboardScoresDownloaded_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnLeaderboardScoresDownloadedCallbck, LeaderboardScoresDownloaded_t, m_CallbackLeaderboardScoresDownloaded);
	//LeaderboardScoreUploaded_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnLeaderboardScoreUploadedCallbck, LeaderboardScoreUploaded_t, m_CallbackLeaderboardScoreUploaded);
	//NumberOfCurrentPlayers_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnNumberOfCurrentPlayersCallbck, NumberOfCurrentPlayers_t, m_CallbackNumberOfCurrentPlayers);
	//UserAchievementIconFetched_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnUserAchievementIconFetchedCallbck, UserAchievementIconFetched_t, m_CallbackUserAchievementIconFetched);
	//UserAchievementStored_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnUserAchievementStoredCallbck, UserAchievementStored_t, m_CallbackUserAchievementStored);
	//UserStatsReceived_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnUserStatsReceivedCallbck, UserStatsReceived_t, m_CallbackUserStatsReceived);
	//UserStatsStored_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnUserStatsStoredCallbck, UserStatsStored_t, m_CallbackUserStatsStored);
	//UserStatsUnloaded_t
	STEAM_CALLBACK_MANUAL(USSK_UserStatsSubsystem, OnUserStatsUnloadedCallbck, UserStatsUnloaded_t, m_CallbackUserStatsUnloaded);
#endif
};
