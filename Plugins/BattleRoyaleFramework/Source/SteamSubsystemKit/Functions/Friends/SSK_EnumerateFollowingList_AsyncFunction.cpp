// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_EnumerateFollowingList_AsyncFunction.h"

#include "Async/Async.h"

USSK_EnumerateFollowingList_AsyncFunction* USSK_EnumerateFollowingList_AsyncFunction::EnumerateFollowingList(
	int32 StartIndex)
{
	USSK_EnumerateFollowingList_AsyncFunction* Node = NewObject<USSK_EnumerateFollowingList_AsyncFunction>();
	Node->m_StartIndex = StartIndex;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_EnumerateFollowingList_AsyncFunction::OnEnumerateFollowingList(
	FriendsEnumerateFollowingList_t* FriendsEnumerateFollowings, bool bIOFailure)
{
	auto Param = *FriendsEnumerateFollowings;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(TArray<FSSK_SteamId>(), 0, 0);
		}
		else
		{
			TArray<FSSK_SteamId> FollowingList;
			if(Param.m_eResult == k_EResultOK)
			{
				for(int32 i = 0; i < Param.m_nResultsReturned; i++)
				{
					FollowingList.Add(Param.m_rgSteamID[i]);
				}
				OnSuccess.Broadcast(FollowingList, Param.m_nResultsReturned, Param.m_nTotalResultCount);
			}
			else
			{
				OnFailure.Broadcast(FollowingList, Param.m_nResultsReturned, Param.m_nTotalResultCount);
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_EnumerateFollowingList_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() == nullptr)
	{
		OnFailure.Broadcast(TArray<FSSK_SteamId>(), 0, 0);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamFriends()->EnumerateFollowingList(m_StartIndex);
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(TArray<FSSK_SteamId>(), 0, 0);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_Callback.Set(m_CallbackHandle, this, &USSK_EnumerateFollowingList_AsyncFunction::OnEnumerateFollowingList);
#else
	OnFailure.Broadcast(TArray<FSSK_SteamId>(), 0, 0);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}