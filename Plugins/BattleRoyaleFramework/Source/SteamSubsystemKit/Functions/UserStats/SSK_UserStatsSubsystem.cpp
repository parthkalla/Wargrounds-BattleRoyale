// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

 // Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_UserStatsSubsystem.h"

#include "Async/Async.h"


 USSK_UserStatsSubsystem::USSK_UserStatsSubsystem()
 {
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
 	m_CallbackGlobalAchievementPercentagesReady.Register(this, &USSK_UserStatsSubsystem::OnGlobalAchievementPercentagesReadyCallbck);
 	m_CallbackGlobalStatsReceived.Register(this, &USSK_UserStatsSubsystem::OnGlobalStatsReceivedCallbck);
 	m_CallbackLeaderboardFindResult.Register(this, &USSK_UserStatsSubsystem::OnLeaderboardFindResultCallbck);
 	m_CallbackLeaderboardScoresDownloaded.Register(this, &USSK_UserStatsSubsystem::OnLeaderboardScoresDownloadedCallbck);
 	m_CallbackLeaderboardScoreUploaded.Register(this, &USSK_UserStatsSubsystem::OnLeaderboardScoreUploadedCallbck);
 	m_CallbackNumberOfCurrentPlayers.Register(this, &USSK_UserStatsSubsystem::OnNumberOfCurrentPlayersCallbck);
 	m_CallbackUserAchievementIconFetched.Register(this, &USSK_UserStatsSubsystem::OnUserAchievementIconFetchedCallbck);
 	m_CallbackUserAchievementStored.Register(this, &USSK_UserStatsSubsystem::OnUserAchievementStoredCallbck);
 	m_CallbackUserStatsReceived.Register(this, &USSK_UserStatsSubsystem::OnUserStatsReceivedCallbck);
 	m_CallbackUserStatsStored.Register(this, &USSK_UserStatsSubsystem::OnUserStatsStoredCallbck);
 	m_CallbackUserStatsUnloaded.Register(this, &USSK_UserStatsSubsystem::OnUserStatsUnloadedCallbck);

 	if(IsRunningDedicatedServer())
 	{
 		m_CallbackGlobalAchievementPercentagesReady.SetGameserverFlag();
 		m_CallbackGlobalStatsReceived.SetGameserverFlag();
 		m_CallbackLeaderboardFindResult.SetGameserverFlag();
 		m_CallbackLeaderboardScoresDownloaded.SetGameserverFlag();
 		m_CallbackLeaderboardScoreUploaded.SetGameserverFlag();
 		m_CallbackNumberOfCurrentPlayers.SetGameserverFlag();
 		m_CallbackUserAchievementIconFetched.SetGameserverFlag();
 		m_CallbackUserAchievementStored.SetGameserverFlag();
 		m_CallbackUserStatsReceived.SetGameserverFlag();
 		m_CallbackUserStatsStored.SetGameserverFlag();
 		m_CallbackUserStatsUnloaded.SetGameserverFlag();
 	}
#endif
 }

 USSK_UserStatsSubsystem::~USSK_UserStatsSubsystem()
 {
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
 	m_CallbackGlobalAchievementPercentagesReady.Unregister();
 	m_CallbackGlobalStatsReceived.Unregister();
 	m_CallbackLeaderboardFindResult.Unregister();
 	m_CallbackLeaderboardScoresDownloaded.Unregister();
 	m_CallbackLeaderboardScoreUploaded.Unregister();
 	m_CallbackNumberOfCurrentPlayers.Unregister();
 	m_CallbackUserAchievementIconFetched.Unregister();
 	m_CallbackUserAchievementStored.Unregister();
 	m_CallbackUserStatsReceived.Unregister();
 	m_CallbackUserStatsStored.Unregister();
 	m_CallbackUserStatsUnloaded.Unregister();
#endif
 }

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_UserStatsSubsystem::OnGlobalAchievementPercentagesReadyCallbck(GlobalAchievementPercentagesReady_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGlobalAchievementPercentagesReady.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nGameID);
	});
}

void USSK_UserStatsSubsystem::OnGlobalStatsReceivedCallbck(GlobalStatsReceived_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGlobalStatsReceived.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_nGameID);
	});
}

void USSK_UserStatsSubsystem::OnLeaderboardFindResultCallbck(LeaderboardFindResult_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnLeaderboardFindResult.Broadcast(Param.m_hSteamLeaderboard, Param.m_bLeaderboardFound == 1);
	});
}

void USSK_UserStatsSubsystem::OnLeaderboardScoresDownloadedCallbck(LeaderboardScoresDownloaded_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnLeaderboardScoresDownloaded.Broadcast(Param.m_hSteamLeaderboard, Param.m_hSteamLeaderboardEntries, Param.m_cEntryCount);
	});
}

void USSK_UserStatsSubsystem::OnLeaderboardScoreUploadedCallbck(LeaderboardScoreUploaded_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		bool bSuccess = Param.m_bSuccess == 1;
		OnLeaderboardScoreUploaded.Broadcast(bSuccess, Param.m_hSteamLeaderboard, Param.m_nScore, Param.m_bScoreChanged == 1, Param.m_nGlobalRankNew, Param.m_nGlobalRankPrevious);
	});
}

void USSK_UserStatsSubsystem::OnNumberOfCurrentPlayersCallbck(NumberOfCurrentPlayers_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnNumberOfCurrentPlayers.Broadcast(Param.m_cPlayers);
	});
}


void USSK_UserStatsSubsystem::OnUserAchievementIconFetchedCallbck(UserAchievementIconFetched_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserAchievementIconFetched.Broadcast(Param.m_nGameID.ToUint64(), Param.m_rgchAchievementName, Param.m_bAchieved, Param.m_nIconHandle);
	});
}

void USSK_UserStatsSubsystem::OnUserAchievementStoredCallbck(UserAchievementStored_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserAchievementStored.Broadcast(Param.m_nGameID, Param.m_bGroupAchievement, Param.m_rgchAchievementName, Param.m_nCurProgress, Param.m_nMaxProgress);
	});
}

void USSK_UserStatsSubsystem::OnUserStatsReceivedCallbck(UserStatsReceived_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserStatsReceived.Broadcast(Param.m_nGameID, static_cast<ESSK_Result>(Param.m_eResult), Param.m_steamIDUser);
	});
}

void USSK_UserStatsSubsystem::OnUserStatsStoredCallbck(UserStatsStored_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserStatsStored.Broadcast(Param.m_nGameID, static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_UserStatsSubsystem::OnUserStatsUnloadedCallbck(UserStatsUnloaded_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnUserStatsUnloaded.Broadcast(Param.m_steamIDUser);
	});
}
#endif