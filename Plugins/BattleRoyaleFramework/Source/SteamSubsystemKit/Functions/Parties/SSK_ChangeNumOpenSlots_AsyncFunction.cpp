// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_ChangeNumOpenSlots_AsyncFunction.h"

#include "Async/Async.h"


USSK_ChangeNumOpenSlots_AsyncFunction* USSK_ChangeNumOpenSlots_AsyncFunction::ChangeNumOpenSlots(
	const FSSK_PartyBeaconID& PartyBeaconID, int32 OpenSlots)
{
	USSK_ChangeNumOpenSlots_AsyncFunction* Node = NewObject<USSK_ChangeNumOpenSlots_AsyncFunction>();
	Node->Var_nOpenSlots = OpenSlots;
	Node->PartyBeaconID = PartyBeaconID;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_ChangeNumOpenSlots_AsyncFunction::OnChangeNumOpenSlots(
	ChangeNumOpenSlotsCallback_t* ChangeNumOpenSlotsCallback, bool bIOFailure)
{
	auto Param = *ChangeNumOpenSlotsCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		OnChangeNumOpenSlotsCallResult.Cancel();
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail);
		}
		else
		{
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
			OnSuccess.Broadcast(Result);
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_ChangeNumOpenSlots_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamParties())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamParties()->ChangeNumOpenSlots(PartyBeaconID.GetPartyBeaconID(), Var_nOpenSlots);
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnChangeNumOpenSlotsCallResult.Set(CallbackHandle, this, &USSK_ChangeNumOpenSlots_AsyncFunction::OnChangeNumOpenSlots);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
