// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_SteamCreateLobby_AsyncFunction.h"

#include "Async/Async.h"

USSK_SteamCreateLobby_AsyncFunction* USSK_SteamCreateLobby_AsyncFunction::CreateLobby(int32 MaxMembers,
                                                                                      TEnumAsByte<ESSK_LobbyType> LobbyType)
{
	USSK_SteamCreateLobby_AsyncFunction* CreateLobby = NewObject<USSK_SteamCreateLobby_AsyncFunction>();
	CreateLobby->Var_nMaxMembers = MaxMembers;
	CreateLobby->Var_LobbyType = LobbyType;
	return CreateLobby;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_SteamCreateLobby_AsyncFunction::OnCreateLobbyCallback(LobbyCreated_t* LobbyCreated, bool bIOFailure)
{
	auto Param = *LobbyCreated;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(0));
		}
		else
		{
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
			if(Param.m_eResult == k_EResultOK)
			{
				OnSuccess.Broadcast(Result, FSSK_SteamId(Param.m_ulSteamIDLobby));
			}
			else
			{
				OnFailure.Broadcast(Result, FSSK_SteamId(Param.m_ulSteamIDLobby));
			}
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_SteamCreateLobby_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(0));
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamMatchmaking()->CreateLobby(static_cast<ELobbyType>(Var_LobbyType.GetValue()), Var_nMaxMembers);
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(0));
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnCreateLobbyCallResult.Set(CallbackHandle, this, &USSK_SteamCreateLobby_AsyncFunction::OnCreateLobbyCallback);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(0));
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
