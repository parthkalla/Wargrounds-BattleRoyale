// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_JoinParty_AsyncFunction.h"
#include "Async/Async.h"

USSK_JoinParty_AsyncFunction* USSK_JoinParty_AsyncFunction::JoinParty(FSSK_PartyBeaconID SteamId)
{
	USSK_JoinParty_AsyncFunction* Node = NewObject<USSK_JoinParty_AsyncFunction>();
	Node->Var_SteamId = SteamId;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_JoinParty_AsyncFunction::OnJoinPartyCallback(JoinPartyCallback_t* JoinPartyCallback, bool bIOFailure)
{
	auto Param = *JoinPartyCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PartyBeaconID(), FSSK_SteamId(0), TEXT(""));
		}
		else
		{
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
			FSSK_PartyBeaconID PartyBeaconID = Param.m_ulBeaconID;
			FSSK_SteamId BeaconOwner = Param.m_SteamIDBeaconOwner;
			FString ConnectString = FString(UTF8_TO_TCHAR(Param.m_rgchConnectString));
			OnSuccess.Broadcast(Result, PartyBeaconID, BeaconOwner, ConnectString);
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_JoinParty_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamParties())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PartyBeaconID(), FSSK_SteamId(0), TEXT(""));
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamParties()->JoinParty(Var_SteamId.GetPartyBeaconID());
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PartyBeaconID(), FSSK_SteamId(0), TEXT(""));
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	JoinPartyCallResult.Set(CallbackHandle, this, &USSK_JoinParty_AsyncFunction::OnJoinPartyCallback);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_PartyBeaconID(), FSSK_SteamId(0), TEXT(""));
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
