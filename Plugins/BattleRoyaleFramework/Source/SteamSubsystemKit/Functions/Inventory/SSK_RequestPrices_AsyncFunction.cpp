// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_RequestPrices_AsyncFunction.h"

#include "Async/Async.h"

USSK_RequestPrices_AsyncFunction* USSK_RequestPrices_AsyncFunction::RequestPrices()
{
	USSK_RequestPrices_AsyncFunction* Node = NewObject<USSK_RequestPrices_AsyncFunction>();
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_RequestPrices_AsyncFunction::OnPricesReceived(
	SteamInventoryRequestPricesResult_t* SteamInventoryRequestPricesResult, bool bIOFailure)
{
	auto *RefData = SteamInventoryRequestPricesResult;
	AsyncTask(ENamedThreads::GameThread, [this, RefData, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail, TEXT(""));
		}
		else
		{
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(RefData->m_result);
			OnSuccess.Broadcast(Result, RefData->m_rgchCurrency);
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_RequestPrices_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamInventory())
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, TEXT(""));
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamInventory()->RequestPrices();
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(ESSK_Result::ResultFail, TEXT(""));
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallResult.Set(CallbackHandle, this, &USSK_RequestPrices_AsyncFunction::OnPricesReceived);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail, TEXT(""));
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
