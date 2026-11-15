// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_PartiesSubsystem.h"

#include "Async/Async.h"

USSK_PartiesSubsystem::USSK_PartiesSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackJoinParty.Register(this, &USSK_PartiesSubsystem::OnJoinPartyCallback);
	m_CallbackCreateBeacon.Register(this, &USSK_PartiesSubsystem::OnCreateBeaconCallback);
	m_CallbackReservationNotification.Register(this, &USSK_PartiesSubsystem::OnReservationNotificationCallback);
	m_CallbackChangeNumOpenSlots.Register(this, &USSK_PartiesSubsystem::OnChangeNumOpenSlotsCallback);
	m_CallbackAvailableBeaconLocationsUpdated.Register(this, &USSK_PartiesSubsystem::OnAvailableBeaconLocationsUpdatedCallback);
	m_CallbackActiveBeaconsUpdated.Register(this, &USSK_PartiesSubsystem::OnActiveBeaconsUpdatedCallback);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackJoinParty.SetGameserverFlag();
	m_CallbackCreateBeacon.SetGameserverFlag();
	m_CallbackReservationNotification.SetGameserverFlag();
	m_CallbackChangeNumOpenSlots.SetGameserverFlag();
	m_CallbackAvailableBeaconLocationsUpdated.SetGameserverFlag();
	m_CallbackActiveBeaconsUpdated.SetGameserverFlag();

}
#endif
}

USSK_PartiesSubsystem::~USSK_PartiesSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackJoinParty.Unregister();
	m_CallbackCreateBeacon.Unregister();
	m_CallbackReservationNotification.Unregister();
	m_CallbackChangeNumOpenSlots.Unregister();
	m_CallbackAvailableBeaconLocationsUpdated.Unregister();
	m_CallbackActiveBeaconsUpdated.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_PartiesSubsystem::OnJoinPartyCallback(JoinPartyCallback_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
		FSSK_PartyBeaconID PartyBeaconID = Param.m_ulBeaconID;
		FSSK_SteamId BeaconOwner = Param.m_SteamIDBeaconOwner;
		FString ConnectString = FString(UTF8_TO_TCHAR(Param.m_rgchConnectString));
		OnJoinPartyResult.Broadcast(Result, PartyBeaconID, BeaconOwner, ConnectString);
	});
	
		
}

void USSK_PartiesSubsystem::OnCreateBeaconCallback(CreateBeaconCallback_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
		FSSK_PartyBeaconID BeaconID = Param.m_ulBeaconID;
		OnCreateBeaconResult.Broadcast(Result, BeaconID);
	});
}

void USSK_PartiesSubsystem::OnReservationNotificationCallback(ReservationNotificationCallback_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_PartyBeaconID BeaconID = Param.m_ulBeaconID;
		FSSK_SteamId SteamID = Param.m_steamIDJoiner;
		OnReservationNotification.Broadcast(BeaconID, SteamID);
	});
}

void USSK_PartiesSubsystem::OnChangeNumOpenSlotsCallback(ChangeNumOpenSlotsCallback_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
		OnChangeNumOpenSlots.Broadcast(Result);
	});
}

void USSK_PartiesSubsystem::OnAvailableBeaconLocationsUpdatedCallback(AvailableBeaconLocationsUpdated_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnAvailableBeaconLocationsUpdated.Broadcast();
	});
}

void USSK_PartiesSubsystem::OnActiveBeaconsUpdatedCallback(ActiveBeaconsUpdated_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnActiveBeaconsUpdated.Broadcast();
	});
}
#endif