// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestClanOfficerList_AsyncFunction.h"

#include "Async/Async.h"

USSK_RequestClanOfficerList_AsyncFunction* USSK_RequestClanOfficerList_AsyncFunction::RequestClanOfficerList(
	const FSSK_SteamId& ClanId)
{
	USSK_RequestClanOfficerList_AsyncFunction* BlueprintNode = NewObject<USSK_RequestClanOfficerList_AsyncFunction>();
	BlueprintNode->m_ClanId = ClanId;
	return BlueprintNode;
}

void USSK_RequestClanOfficerList_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() == nullptr)
	{
		OnFailure.Broadcast(-1);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamFriends()->RequestClanOfficerList(m_ClanId.GetSteamID());
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(-1);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_Callback.Set(m_CallbackHandle, this, &USSK_RequestClanOfficerList_AsyncFunction::OnRequestClanOfficerList);
#else
	OnFailure.Broadcast(-1);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_RequestClanOfficerList_AsyncFunction::OnRequestClanOfficerList(ClanOfficerListResponse_t* ClanOfficerListResponse, bool bIOFailure)
{
	auto Param = *ClanOfficerListResponse;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(-1);
		}
		else
		{
			if(Param.m_bSuccess)
			{
				OnSuccess.Broadcast(Param.m_cOfficers);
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