// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "SSK_UploadLeaderboardScore_AsyncFunction.h"
#include "Async/Async.h"

USSK_UploadLeaderboardScore_AsyncFunction* USSK_UploadLeaderboardScore_AsyncFunction::UploadLeaderboardScore(
	int32 LeaderboardId, TEnumAsByte<ESSK_LeaderboardUploadScoreMethod> UploadScoreMethod, int32 Score, const TArray<int32>& ScoreDetails)
{
	USSK_UploadLeaderboardScore_AsyncFunction* Node = NewObject<USSK_UploadLeaderboardScore_AsyncFunction>();
	Node->Var_LeaderboardId = LeaderboardId;
	Node->Var_UploadScoreMethod = UploadScoreMethod;
	Node->Var_Score = Score;
	Node->Var_ScoreDetails = ScoreDetails;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_UploadLeaderboardScore_AsyncFunction::OnUploadLeaderboardScore(
	LeaderboardScoreUploaded_t* LeaderboardScoreUploaded, bool bIOFailure)
{
	auto Param = *LeaderboardScoreUploaded;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(FSSK_LeaderboardScoreUploaded());
			SetReadyToDestroy();
			MarkAsGarbage();
			return;
		}
		if(Param.m_bSuccess == 0)
		{
			OnFailure.Broadcast(FSSK_LeaderboardScoreUploaded());
			SetReadyToDestroy();
			MarkAsGarbage();
			return;
		}
		FSSK_LeaderboardScoreUploaded Result;
		Result.LeaderboardId = Param.m_hSteamLeaderboard;
		Result.Score = Param.m_nScore;
		Result.bScoreChanged = Param.m_bScoreChanged != 0;
		Result.GlobalRankNew = Param.m_nGlobalRankNew;
		Result.GlobalRankPrevious = Param.m_nGlobalRankPrevious;
		OnSuccess.Broadcast(Result);
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_UploadLeaderboardScore_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamUserStats())
	{
		OnFailure.Broadcast(FSSK_LeaderboardScoreUploaded());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	
	ELeaderboardUploadScoreMethod Var_ScoreMethod = static_cast<ELeaderboardUploadScoreMethod>(Var_UploadScoreMethod.GetValue());
	
	int32* ScoreDetailsPtr = nullptr;
	int32 ScoreDetailsCount = 0;
	
	// If we have score details, use them
	if(Var_ScoreDetails.Num() > 0)
	{
		ScoreDetailsPtr = Var_ScoreDetails.GetData();
		ScoreDetailsCount = Var_ScoreDetails.Num();
	}
	
	CallbackHandle = SteamUserStats()->UploadLeaderboardScore(Var_LeaderboardId, Var_ScoreMethod, Var_Score, ScoreDetailsPtr, ScoreDetailsCount);
	
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(FSSK_LeaderboardScoreUploaded());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnUploadLeaderboardScoreCallResult.Set(CallbackHandle, this, &USSK_UploadLeaderboardScore_AsyncFunction::OnUploadLeaderboardScore);
#else
	OnFailure.Broadcast(FSSK_LeaderboardScoreUploaded());
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}