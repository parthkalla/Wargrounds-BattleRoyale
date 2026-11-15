// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestGlobalStats_AsyncFunction.h"

#include "SSK_SharedFile.h"
#include "Async/Async.h"


USSK_RequestGlobalStats_AsyncFunction* USSK_RequestGlobalStats_AsyncFunction::RequestGlobalStats(int32 HistoryDays)
{
	USSK_RequestGlobalStats_AsyncFunction* Node = NewObject<USSK_RequestGlobalStats_AsyncFunction>();
	Node->Var_HistoryDays = HistoryDays;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_RequestGlobalStats_AsyncFunction::OnRequestGlobalStats(GlobalStatsReceived_t* GlobalStatsReceived,
                                                                 bool bIOFailure)
{
	auto Param = *GlobalStatsReceived;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail);
		}
		else
		{
			ESSK_Result Result = static_cast<ESSK_Result>(Param.m_eResult);
			if(Result != ESSK_Result::ResultOK)
			{
				OnFailure.Broadcast(Result);
				return;
			}
			OnSuccess.Broadcast(Result);
		}
	});
	m_OnRequestGlobalStatsCallResult.Cancel();
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_RequestGlobalStats_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamUserStats())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamUserStats()->RequestGlobalStats(Var_HistoryDays);
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_OnRequestGlobalStatsCallResult.Set(m_CallbackHandle, this, &USSK_RequestGlobalStats_AsyncFunction::OnRequestGlobalStats);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
