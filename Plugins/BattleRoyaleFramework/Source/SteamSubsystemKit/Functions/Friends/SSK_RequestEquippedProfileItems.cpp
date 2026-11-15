// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestEquippedProfileItems.h"

USSK_RequestEquippedProfileItems* USSK_RequestEquippedProfileItems::RequestEquippedProfileItems(
	const FSSK_SteamId& SteamId)
{
	USSK_RequestEquippedProfileItems* Node = NewObject<USSK_RequestEquippedProfileItems>();
	Node->m_SteamId = SteamId;
	return Node;
}

void USSK_RequestEquippedProfileItems::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() == nullptr)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), false, false, false, false);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamFriends()->RequestUserInformation(m_SteamId.GetSteamID(), true);
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), false, false, false, false);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
#if !WITH_ENGINE_STEAM
	m_Callback.Set(m_CallbackHandle, this, &USSK_RequestEquippedProfileItems::OnRequestEquippedProfileItems);
#endif
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), false, false, false, false);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if !WITH_ENGINE_STEAM
void USSK_RequestEquippedProfileItems::OnRequestEquippedProfileItems(EquippedProfileItems_t* EquippedProfileItemsResponse, bool bIOFailure)
{
	auto Param = *EquippedProfileItemsResponse;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), false, false, false, false);
		}
		else
		{
			if(Param.m_eResult == EResult::k_EResultOK)
			{
				FSSK_SteamId SteamId(Param.m_steamID);
				OnSuccess.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), SteamId, Param.m_bHasAvatarFrame, Param.m_bHasProfileModifier, Param.m_bHasProfileBackground, Param.m_bHasMiniProfileBackground);
			}
			else
			{
				OnFailure.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), FSSK_SteamId(), false, false, false, false);
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif
#endif