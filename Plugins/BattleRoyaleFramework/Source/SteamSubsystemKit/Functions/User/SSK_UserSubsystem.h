// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_UserSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FSSK_ClientGameServerDenyDelegate, int32, AppID, FString, GameServerIP, int32, GameServerPort, int32, Secure, int32, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_DurationControlDelegate, int32, AppID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_EncryptedAppTicketResponseDelegate, int32, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_GameWebCallbackDelegate, FString, URL);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_GetAuthSessionTicketResponseDelegate, int32, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FSSK_GetTicketForWebApiResponseDelegate, int32, Result, int32, AuthTicket,const TArray<uint8>&, TicketData, const FString&, TicketAsStr);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_IPCFailureDelegate, int32, FailureType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSSK_LicensesUpdatedDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSSK_MicroTxnAuthorizationResponseDelegate, int32, AppID, int32, OrderID, bool, Authorized);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_SteamServerConnectFailureDelegate, int32, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSSK_SteamServersConnectedDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSSK_SteamServersDisconnectedDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_StoreAuthURLResponseDelegate, FString, URL);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSSK_ValidateAuthTicketResponseDelegate, FSSK_SteamId, SteamID, int32, AuthSessionResponse, FSSK_SteamId, OwnerSteamID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_UserSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	USSK_UserSubsystem();
	~USSK_UserSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_ClientGameServerDenyDelegate OnClientGameServerDenyCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_DurationControlDelegate OnDurationControlCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_EncryptedAppTicketResponseDelegate OnEncryptedAppTicketResponseCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_GameWebCallbackDelegate OnGameWebCallbackCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_GetAuthSessionTicketResponseDelegate OnGetAuthSessionTicketResponseCallback;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_GetTicketForWebApiResponseDelegate OnGetTicketForWebApiResponseCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_IPCFailureDelegate OnIPCFailureCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_LicensesUpdatedDelegate OnLicensesUpdatedCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_MicroTxnAuthorizationResponseDelegate OnMicroTxnAuthorizationResponseCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_SteamServerConnectFailureDelegate OnSteamServerConnectFailureCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_SteamServersConnectedDelegate OnSteamServersConnectedCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_SteamServersDisconnectedDelegate OnSteamServersDisconnectedCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_StoreAuthURLResponseDelegate OnStoreAuthURLResponseCallback;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || SDK Functions || User")
	FSSK_ValidateAuthTicketResponseDelegate OnValidateAuthTicketResponseCallback;


private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnClientGameServerDeny, ClientGameServerDeny_t, m_CallbackClientGameServerDeny);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnDurationControl, DurationControl_t, m_CallbackDurationControl);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnGameWebCallback, GameWebCallback_t, m_CallbackGameWebCallback);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnGetAuthSessionTicketResponse, GetAuthSessionTicketResponse_t, m_CallbackGetAuthSessionTicketResponse);
#if WITH_ENGINE_STEAM && ENGINE_MINOR_VERSION <= 3
#else
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnGetTicketForWebApiResponse, GetTicketForWebApiResponse_t, m_CallbackGetTicketForWebApiResponse);
#endif
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnIPCFailure, IPCFailure_t, m_CallbackIPCFailure);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnLicensesUpdated, LicensesUpdated_t, m_CallbackLicensesUpdated);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnMicroTxnAuthorizationResponse, MicroTxnAuthorizationResponse_t, m_CallbackMicroTxnAuthorizationResponse);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnSteamServerConnectFailure, SteamServerConnectFailure_t, m_CallbackSteamServerConnectFailure);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnSteamServersConnected, SteamServersConnected_t, m_CallbackSteamServersConnected);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnSteamServersDisconnected, SteamServersDisconnected_t, m_CallbackSteamServersDisconnected);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnStoreAuthURLResponse, StoreAuthURLResponse_t, m_CallbackStoreAuthURLResponse);
	STEAM_CALLBACK_MANUAL(USSK_UserSubsystem, OnValidateAuthTicketResponse, ValidateAuthTicketResponse_t, m_CallbackValidateAuthTicketResponse);
#endif
	
};
