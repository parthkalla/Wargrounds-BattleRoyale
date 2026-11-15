// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestEncryptedAppTicket_AsyncFunction.h"

#include "Async/Async.h"

USSK_RequestEncryptedAppTicket_AsyncFunction* USSK_RequestEncryptedAppTicket_AsyncFunction::RequestEncryptedAppTicket(
	const TArray<uint8>& EncryptedAppTicket)
{
	USSK_RequestEncryptedAppTicket_AsyncFunction* BlueprintNode = NewObject<USSK_RequestEncryptedAppTicket_AsyncFunction>();
	BlueprintNode->m_EncryptedAppTicket = EncryptedAppTicket;
	return BlueprintNode;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_RequestEncryptedAppTicket_AsyncFunction::OnRequestEncryptedAppTicket(
	EncryptedAppTicketResponse_t* EncryptedAppTicketResponse, bool bIOFailure)
{
	auto Param = *EncryptedAppTicketResponse;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if (bIOFailure)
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

void USSK_RequestEncryptedAppTicket_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if (!SteamUser())
	{
		OnFailure.Broadcast(ESSK_Result::ResultBusy);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	void *pData = m_EncryptedAppTicket.GetData();
	int cbData = m_EncryptedAppTicket.Num();
	m_SteamAPICall = SteamUser()->RequestEncryptedAppTicket(pData, cbData);
	if(m_SteamAPICall == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_Callback.Set(m_SteamAPICall, this, &USSK_RequestEncryptedAppTicket_AsyncFunction::OnRequestEncryptedAppTicket);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
