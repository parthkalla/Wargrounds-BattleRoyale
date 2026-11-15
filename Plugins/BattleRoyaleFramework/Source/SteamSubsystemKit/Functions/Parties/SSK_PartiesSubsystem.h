// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_PartiesSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FSSK_JoinPartyDelegate, TEnumAsByte<ESSK_Result>, Result, FSSK_PartyBeaconID, PartyBeaconID, FSSK_SteamId, BeaconOwner, FString, ConnectString);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCreateBeaconDelegate1, TEnumAsByte<ESSK_Result>, Result, FSSK_PartyBeaconID, BeaconID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FReservationNotificationDelegate, FSSK_PartyBeaconID, BeaconID, FSSK_SteamId, SteamID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChangeNumOpenSlotsDelegate1, const TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAvailableBeaconLocationsUpdatedDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FActiveBeaconsUpdatedDelegate);
UCLASS(DisplayName="Parties Subsystem", meta=(BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || Parties")
class STEAMSUBSYSTEMKIT_API USSK_PartiesSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_PartiesSubsystem();
	~USSK_PartiesSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Parties")
	FSSK_JoinPartyDelegate OnJoinPartyResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Parties")
	FCreateBeaconDelegate1 OnCreateBeaconResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Parties")
	FReservationNotificationDelegate OnReservationNotification;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Parties")
	FChangeNumOpenSlotsDelegate1 OnChangeNumOpenSlots;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Parties")
	FAvailableBeaconLocationsUpdatedDelegate OnAvailableBeaconLocationsUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || Parties")
	FActiveBeaconsUpdatedDelegate OnActiveBeaconsUpdated;

private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_PartiesSubsystem, OnJoinPartyCallback, JoinPartyCallback_t, m_CallbackJoinParty);
	STEAM_CALLBACK_MANUAL(USSK_PartiesSubsystem, OnCreateBeaconCallback, CreateBeaconCallback_t, m_CallbackCreateBeacon);
	STEAM_CALLBACK_MANUAL(USSK_PartiesSubsystem, OnReservationNotificationCallback, ReservationNotificationCallback_t, m_CallbackReservationNotification);
	STEAM_CALLBACK_MANUAL(USSK_PartiesSubsystem, OnChangeNumOpenSlotsCallback, ChangeNumOpenSlotsCallback_t, m_CallbackChangeNumOpenSlots);
	STEAM_CALLBACK_MANUAL(USSK_PartiesSubsystem, OnAvailableBeaconLocationsUpdatedCallback, AvailableBeaconLocationsUpdated_t, m_CallbackAvailableBeaconLocationsUpdated);
	STEAM_CALLBACK_MANUAL(USSK_PartiesSubsystem, OnActiveBeaconsUpdatedCallback, ActiveBeaconsUpdated_t, m_CallbackActiveBeaconsUpdated);
#endif
};
