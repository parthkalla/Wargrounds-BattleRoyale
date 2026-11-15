// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_AssociateWithClan_AsyncFunction.h"

#include "Async/Async.h"

USSK_AssociateWithClan_AsyncFunction* USSK_AssociateWithClan_AsyncFunction::AssociateWithClan(
	const FSSK_SteamId& SteamIdClan)
{
	USSK_AssociateWithClan_AsyncFunction* Node = NewObject<USSK_AssociateWithClan_AsyncFunction>();
	Node->SteamIdClan = SteamIdClan;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_AssociateWithClan_AsyncFunction::OnAssociateWithClanCallBack(
	AssociateWithClanResult_t* AssociateWithClanResult, bool bIOFailure)
{
	auto Param = *AssociateWithClanResult;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if (bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail);
		}
		else
		{
			const TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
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

void USSK_AssociateWithClan_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamGameServer()->AssociateWithClan(SteamIdClan.GetSteamID());
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnAssociateWithClanCallResult.Set(CallbackHandle, this, &USSK_AssociateWithClan_AsyncFunction::OnAssociateWithClanCallBack);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
