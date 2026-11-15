// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GetFollowerCount_AsyncFunction.h"

#include "Async/Async.h"

USSK_GetFollowerCount_AsyncFunction* USSK_GetFollowerCount_AsyncFunction::GetFollowerCount(const FSSK_SteamId& SteamId)
{
	USSK_GetFollowerCount_AsyncFunction* Node = NewObject<USSK_GetFollowerCount_AsyncFunction>();
	Node->m_SteamId = SteamId;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_GetFollowerCount_AsyncFunction::OnGetFollowerCount(FriendsGetFollowerCount_t* FriendsGetFollowerCount, bool bIOFailure)
{
	auto Param = *FriendsGetFollowerCount;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(-1, FSSK_SteamId());
		}
		else
		{
			if(Param.m_eResult == k_EResultOK)
			{
				OnSuccess.Broadcast(Param.m_nCount, m_SteamId);
			}
			else
			{
				OnFailure.Broadcast(-1, FSSK_SteamId());
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_GetFollowerCount_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() == nullptr)
	{
		OnFailure.Broadcast(0, FSSK_SteamId());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamFriends()->GetFollowerCount(m_SteamId.GetSteamID());
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(0, FSSK_SteamId());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_Callback.Set(m_CallbackHandle, this, &USSK_GetFollowerCount_AsyncFunction::OnGetFollowerCount);
#else
	OnFailure.Broadcast(0, FSSK_SteamId());
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
