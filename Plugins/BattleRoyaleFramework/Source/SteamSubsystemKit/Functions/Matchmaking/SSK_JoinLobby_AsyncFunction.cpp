// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_JoinLobby_AsyncFunction.h"

#include "Async/Async.h"

USSK_JoinLobby_AsyncFunction* USSK_JoinLobby_AsyncFunction::JoinLobby(FSSK_SteamId LobbyId)
{
	USSK_JoinLobby_AsyncFunction* JoinLobby = NewObject<USSK_JoinLobby_AsyncFunction>();
	JoinLobby->Var_LobbyId = LobbyId;
	return JoinLobby;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_JoinLobby_AsyncFunction::OnLobbyEnter(LobbyEnter_t* LobbyEnter, bool bIOFailure)
{
	auto Param = *LobbyEnter;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail, false, ESSK_ChatRoomEnterResponse::None);
		}
		else
		{
			TEnumAsByte<ESSK_ChatRoomEnterResponse> ChatRoomEnterResponse = static_cast<ESSK_ChatRoomEnterResponse>(Param.m_EChatRoomEnterResponse);
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_EChatRoomEnterResponse);
			if(Param.m_EChatRoomEnterResponse == k_EChatRoomEnterResponseSuccess)
			{
				OnSuccess.Broadcast(Result, Param.m_bLocked, ChatRoomEnterResponse);
			}
			else
			{
				OnFailure.Broadcast(ESSK_Result::ResultFail, false, ChatRoomEnterResponse);
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif
	

void USSK_JoinLobby_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, false, ESSK_ChatRoomEnterResponse::None);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamMatchmaking()->JoinLobby(Var_LobbyId.GetSteamID());
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, false, ESSK_ChatRoomEnterResponse::None);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallResult.Set(CallbackHandle, this, &USSK_JoinLobby_AsyncFunction::OnLobbyEnter);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail, false, ESSK_ChatRoomEnterResponse::None);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
