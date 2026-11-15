// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction.h"

#include "Async/Async.h"

USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction* USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction::
RequestEligiblePromoItemDefinitionsIDs(FSSK_SteamId SteamID)
{
	USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction* Node = NewObject<USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction>();
	Node->Var_SteamID = SteamID;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction::OnEligiblePromoItemDefinitionsIDsReceived(
	SteamInventoryEligiblePromoItemDefIDs_t* SteamInventoryEligiblePromoItemDefIDs, bool bIOFailure)
{
	auto Param = *SteamInventoryEligiblePromoItemDefIDs;
	AsyncTask(ENamedThreads::GameThread, [this, Param,bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), -1, false);
		}
		else
		{
			OnSuccess.Broadcast(ESSK_Result::ResultOK, Param.m_steamID, Param.m_numEligiblePromoItemDefs, Param.m_bCachedData);
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInventory())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), -1, false);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamInventory()->RequestEligiblePromoItemDefinitionsIDs(Var_SteamID.GetSteamID());
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), -1, false);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallResult.Set(CallbackHandle, this, &USSK_RequestEligiblePromoItemDefinitionsIDs_AsyncFunction::OnEligiblePromoItemDefinitionsIDsReceived);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail, FSSK_SteamId(), -1, false);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
	
}
