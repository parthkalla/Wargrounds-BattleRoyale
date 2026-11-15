// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GameServerLibrary.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"

TEnumAsByte<ESSK_BeginAuthSessionResult> USSK_GameServerLibrary::BeginAuthSession(const TArray<uint8>& Token,
	FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return ESSK_BeginAuthSessionResult::BeginAuthSessionResultFailure;
	}
	return static_cast<ESSK_BeginAuthSessionResult>(SteamGameServer()->BeginAuthSession(Token.GetData(), Token.Num(), SteamId.GetSteamID()));
#else
	return ESSK_BeginAuthSessionResult::BeginAuthSessionResultFailure;
#endif
}

bool USSK_GameServerLibrary::LoggedOn()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return false;
	}
	return SteamGameServer()->BLoggedOn();
#else
	return false;
#endif
}

bool USSK_GameServerLibrary::Secure()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return false;
	}
	return SteamGameServer()->BSecure();
#else
	return false;
#endif
}

bool USSK_GameServerLibrary::UpdateUserData(FSSK_SteamId SteamId, const FString& PlayerName, int32 Score)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return false;
	}
	return SteamGameServer()->BUpdateUserData(SteamId.GetSteamID(), TCHAR_TO_ANSI(*PlayerName), Score);
#else
	return false;
#endif
}

void USSK_GameServerLibrary::CancelAuthTicket(FSSK_AuthTicket AuthTicket)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->CancelAuthTicket(AuthTicket.GetAuthTicket());
#endif
}

void USSK_GameServerLibrary::ClearAllKeyValues()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->ClearAllKeyValues();
#endif
}

FSSK_SteamId USSK_GameServerLibrary::CreateUnauthenticatedUserConnection()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return FSSK_SteamId();
	}
	return SteamGameServer()->CreateUnauthenticatedUserConnection();
#else
	return FSSK_SteamId();
#endif
}

void USSK_GameServerLibrary::EndAuthSession(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->EndAuthSession(SteamId.GetSteamID());
#endif
}

TArray<uint8> USSK_GameServerLibrary::GetAuthSessionTicket()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return TArray<uint8>();
	}
	void* Ticket = nullptr;
	int cbMaxTicket = 0;
	uint32* pcbTicket = nullptr;
	SteamNetworkingIdentity Identity;
	Identity.m_eType = ESteamNetworkingIdentityType::k_ESteamNetworkingIdentityType_IPAddress;
	SteamNetworkingIPAddr IPAddr;
	IPAddr.SetIPv4(0,0);
	Identity.SetIPAddr(IPAddr);
	uint32 TicketSize;
#if !WITH_ENGINE_STEAM || ENGINE_MINOR_VERSION > 3
	TicketSize = SteamGameServer()->GetAuthSessionTicket(Ticket, cbMaxTicket, pcbTicket, &Identity);
#else
	TicketSize = SteamGameServer()->GetAuthSessionTicket(Ticket, cbMaxTicket, &TicketSize);
#endif
	TArray<uint8> TicketArray;
	TicketArray.SetNum(TicketSize);
	FMemory::Memcpy(TicketArray.GetData(), Ticket, TicketSize);
	return TicketArray;
#else
	return TArray<uint8>();
#endif
}

FSSK_SteamIPAddress USSK_GameServerLibrary::GetPublicIP()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return FSSK_SteamIPAddress();
	}
	return SteamGameServer()->GetPublicIP();
#else
	return FSSK_SteamIPAddress();
#endif
}

FSSK_SteamId USSK_GameServerLibrary::GetSteamID()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return FSSK_SteamId();
	}
	return SteamGameServer()->GetSteamID();
#else
	return FSSK_SteamId();
#endif
}

void USSK_GameServerLibrary::LogOff()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->LogOff();
#endif
}

void USSK_GameServerLibrary::LogOn(const FString& Token)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->LogOn(TCHAR_TO_ANSI(*Token));
#endif
}

void USSK_GameServerLibrary::LogOnAnonymous()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->LogOnAnonymous();
#endif
}

bool USSK_GameServerLibrary::RequestUserGroupStatus(FSSK_SteamId SteamId, FSSK_SteamId GroupId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return false;
	}
	return SteamGameServer()->RequestUserGroupStatus(SteamId.GetSteamID(), GroupId.GetSteamID());
#else
	return false;
#endif
}

void USSK_GameServerLibrary::SetBotPlayerCount(int32 BotPlayerCount)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetBotPlayerCount(BotPlayerCount);
#endif
}

void USSK_GameServerLibrary::SetDedicatedServer(bool bDedicated)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetDedicatedServer(bDedicated);
#endif
}

void USSK_GameServerLibrary::SetGameData(const FString& GameData)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetGameData(TCHAR_TO_ANSI(*GameData));
#endif
}

void USSK_GameServerLibrary::SetGameDescription(const FString& GameDescription)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetGameDescription(TCHAR_TO_ANSI(*GameDescription));
#endif
}

void USSK_GameServerLibrary::SetGameTags(const FString& GameTags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetGameTags(TCHAR_TO_ANSI(*GameTags));
#endif
}

void USSK_GameServerLibrary::SetKeyValue(const FString& Key, const FString& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetKeyValue(TCHAR_TO_ANSI(*Key), TCHAR_TO_ANSI(*Value));
#endif
}

void USSK_GameServerLibrary::SetMapName(const FString& MapName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetMapName(TCHAR_TO_ANSI(*MapName));
#endif
}

void USSK_GameServerLibrary::SetMaxPlayerCount(int32 MaxPlayerCount)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetMaxPlayerCount(MaxPlayerCount);
#endif
}

void USSK_GameServerLibrary::SetModDir(const FString& ModDir)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetModDir(TCHAR_TO_ANSI(*ModDir));
#endif
}

void USSK_GameServerLibrary::SetPasswordProtected(bool bPasswordProtected)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetPasswordProtected(bPasswordProtected);
#endif
}

void USSK_GameServerLibrary::SetProduct(const FString& Product)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetProduct(TCHAR_TO_ANSI(*Product));
#endif
}

void USSK_GameServerLibrary::SetRegion(const FString& Region)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetRegion(TCHAR_TO_ANSI(*Region));
#endif
}

void USSK_GameServerLibrary::SetServerName(const FString& ServerName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetServerName(TCHAR_TO_ANSI(*ServerName));
#endif
}

void USSK_GameServerLibrary::SetSpectatorPort(int32 SpectatorPort)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetSpectatorPort(SpectatorPort);
#endif
}

void USSK_GameServerLibrary::SetSpectatorServerName(const FString& SpectatorServerName)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return;
	}
	SteamGameServer()->SetSpectatorServerName(TCHAR_TO_ANSI(*SpectatorServerName));
#endif
}

TEnumAsByte<ESSK_UserHasLicenseForAppResult> USSK_GameServerLibrary::UserHasLicenseForApp(FSSK_SteamId SteamId, int32 AppId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return ESSK_UserHasLicenseForAppResult::UserHasLicenseResultNoAuth;
	}
	return static_cast<ESSK_UserHasLicenseForAppResult>(SteamGameServer()->UserHasLicenseForApp(SteamId.GetSteamID(), AppId));
#else
	return ESSK_UserHasLicenseForAppResult::UserHasLicenseResultNoAuth;
#endif
}

bool USSK_GameServerLibrary::WasRestartRequested()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamGameServer())
	{
		return false;
	}
	return SteamGameServer()->WasRestartRequested();
#else
	return false;
#endif
}

bool USSK_GameServerLibrary::ServerTravel(UObject* WorldContextObject, const FString& MapURL, bool bSeamless, bool bAbsolute)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if(!World || World->GetNetMode() == NM_Client)
	{
		return false;
	}

	AGameModeBase* GameMode = World->GetAuthGameMode<AGameModeBase>();
	if(!GameMode)
	{
		return false;
	}

	const bool bOldSeamless = GameMode->bUseSeamlessTravel;
	GameMode->bUseSeamlessTravel = bSeamless;

	World->ServerTravel(MapURL, bAbsolute);

	GameMode->bUseSeamlessTravel = bOldSeamless;
	return true;
}
