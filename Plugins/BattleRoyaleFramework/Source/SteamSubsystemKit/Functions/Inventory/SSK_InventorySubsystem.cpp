// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_InventorySubsystem.h"

#include "Async/Async.h"

USSK_InventorySubsystem::USSK_InventorySubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackSteamInventoryDefinitionUpdate.Register(this, &USSK_InventorySubsystem::OnSteamInventoryDefinitionUpdateCallback);
	m_CallbackSteamInventoryEligiblePromoItemDefIDs.Register(this, &USSK_InventorySubsystem::OnSteamInventoryEligiblePromoItemDefIDsCallback);
	m_CallbackSteamInventoryFullUpdate.Register(this, &USSK_InventorySubsystem::OnSteamInventoryFullUpdateCallback);
	m_CallbackSteamInventoryResultReady.Register(this, &USSK_InventorySubsystem::OnSteamInventoryResultReadyCallback);
	m_CallbackSteamInventoryStartPurchaseResult.Register(this, &USSK_InventorySubsystem::OnSteamInventoryStartPurchaseResultCallback);
	m_CallbackSteamInventoryRequestPricesResult.Register(this, &USSK_InventorySubsystem::OnSteamInventoryRequestPricesResultCallback);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackSteamInventoryDefinitionUpdate.SetGameserverFlag();
	m_CallbackSteamInventoryEligiblePromoItemDefIDs.SetGameserverFlag();
	m_CallbackSteamInventoryFullUpdate.SetGameserverFlag();
	m_CallbackSteamInventoryResultReady.SetGameserverFlag();
	m_CallbackSteamInventoryStartPurchaseResult.SetGameserverFlag();
	m_CallbackSteamInventoryRequestPricesResult.SetGameserverFlag();
}
#endif
}

USSK_InventorySubsystem::~USSK_InventorySubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackSteamInventoryDefinitionUpdate.Unregister();
	m_CallbackSteamInventoryEligiblePromoItemDefIDs.Unregister();
	m_CallbackSteamInventoryFullUpdate.Unregister();
	m_CallbackSteamInventoryResultReady.Unregister();
	m_CallbackSteamInventoryStartPurchaseResult.Unregister();
	m_CallbackSteamInventoryRequestPricesResult.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_InventorySubsystem::OnSteamInventoryDefinitionUpdateCallback(SteamInventoryDefinitionUpdate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnSteamInventoryDefinitionUpdate.Broadcast();
	});
}

void USSK_InventorySubsystem::OnSteamInventoryEligiblePromoItemDefIDsCallback(SteamInventoryEligiblePromoItemDefIDs_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> result = static_cast<ESSK_Result>(Param.m_result);
		OnSteamInventoryEligiblePromoItemDefIDs.Broadcast(result, Param.m_steamID.ConvertToUint64(), Param.m_numEligiblePromoItemDefs, Param.m_bCachedData);
	});
}

void USSK_InventorySubsystem::OnSteamInventoryFullUpdateCallback(SteamInventoryFullUpdate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnSteamInventoryFullUpdate.Broadcast(Param.m_handle);
	});
}

void USSK_InventorySubsystem::OnSteamInventoryResultReadyCallback(SteamInventoryResultReady_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> resultType = static_cast<ESSK_Result>(Param.m_result);
		OnSteamInventoryResultReady.Broadcast(Param.m_handle, resultType);
	});
}

void USSK_InventorySubsystem::OnSteamInventoryStartPurchaseResultCallback(SteamInventoryStartPurchaseResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> result = static_cast<ESSK_Result>(Param.m_result);
		OnSteamInventoryStartPurchaseResult.Broadcast(result, Param.m_ulOrderID, Param.m_ulTransID);
	});
}

void USSK_InventorySubsystem::OnSteamInventoryRequestPricesResultCallback(SteamInventoryRequestPricesResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> result = static_cast<ESSK_Result>(Param.m_result);
		OnSteamInventoryRequestPricesResult.Broadcast(result, Param.m_rgchCurrency);
	});
}
#endif