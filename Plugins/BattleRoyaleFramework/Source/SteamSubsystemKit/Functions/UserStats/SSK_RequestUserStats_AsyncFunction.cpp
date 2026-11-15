// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestUserStats_AsyncFunction.h"

#include "Async/Async.h"

USSK_RequestUserStats_AsyncFunction* USSK_RequestUserStats_AsyncFunction::RequestUserStats(FSSK_SteamId SteamID)
{
	USSK_RequestUserStats_AsyncFunction* BlueprintNode = NewObject<USSK_RequestUserStats_AsyncFunction>();
	BlueprintNode->m_SteamID = SteamID;
	return BlueprintNode;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_RequestUserStats_AsyncFunction::OnUserStatsReceived(UserStatsReceived_t* UserStatsReceived, bool bIOFailure)
{
	auto Param = *UserStatsReceived;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail);
		}
		else
		{
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
			if(Result == ESSK_Result::ResultOK)
			{
				OnSuccess.Broadcast(Result);
			}
			else
			{
				OnFailure.Broadcast(Result);
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_RequestUserStats_AsyncFunction::Activate()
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
	m_CallbackHandle = SteamUserStats()->RequestUserStats(m_SteamID.GetSteamID());
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_OnUserStatsReceived.Set(m_CallbackHandle, this, &USSK_RequestUserStats_AsyncFunction::OnUserStatsReceived);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
