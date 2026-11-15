// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GetNumberOfCurrentPlayers_AsyncFunction.h"

#include "Async/Async.h"

USSK_GetNumberOfCurrentPlayers_AsyncFunction* USSK_GetNumberOfCurrentPlayers_AsyncFunction::GetNumberOfCurrentPlayers()
{
	auto* Node = NewObject<USSK_GetNumberOfCurrentPlayers_AsyncFunction>();
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_GetNumberOfCurrentPlayers_AsyncFunction::OnNumberOfCurrentPlayersReceived(NumberOfCurrentPlayers_t* NumberOfCurrentPlayers, bool bIOFailure)
{
	auto Param = *NumberOfCurrentPlayers;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if (bIOFailure)
		{
			OnFailure.Broadcast(0);
		}
		else
		{
			if(Param.m_bSuccess == 1)
			{
				OnSuccess.Broadcast(Param.m_cPlayers);
			}
			else
			{
				OnFailure.Broadcast(-1);
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_GetNumberOfCurrentPlayers_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamUserStats())
	{
		OnFailure.Broadcast(-1);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamUserStats()->GetNumberOfCurrentPlayers();
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(-1);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_OnNumberOfCurrentPlayersReceived.Set(m_CallbackHandle, this, &USSK_GetNumberOfCurrentPlayers_AsyncFunction::OnNumberOfCurrentPlayersReceived);
#else
	OnFailure.Broadcast(-1);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
