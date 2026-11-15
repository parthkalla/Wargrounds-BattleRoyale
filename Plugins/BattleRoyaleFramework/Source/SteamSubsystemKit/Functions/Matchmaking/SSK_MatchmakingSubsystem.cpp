// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_MatchmakingSubsystem.h"

#include "Async/Async.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "steam/steam_api.h"
#include "Containers/StringConv.h"


USSK_MatchmakingSubsystem::USSK_MatchmakingSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackFavoritesListAccountsUpdated.Register(this, &USSK_MatchmakingSubsystem::OnFavoritesListAccountsCallbck);
	m_CallbackFavoritesListChanged.Register(this, &USSK_MatchmakingSubsystem::OnFavoritesListChangedCallback);
	m_CallbackLobbyChatMsg.Register(this, &USSK_MatchmakingSubsystem::OnLobbyChatMsgCallback);
	m_CallbackLobbyChatUpdate.Register(this, &USSK_MatchmakingSubsystem::OnLobbyChatUpdateCallback);
	m_CallbackLobbyCreated.Register(this, &USSK_MatchmakingSubsystem::OnLobbyCreatedCallback);
	m_CallbackLobbyDataUpdate.Register(this, &USSK_MatchmakingSubsystem::OnLobbyDataUpdateCallback);
	m_CallbackLobbyEnter.Register(this, &USSK_MatchmakingSubsystem::OnLobbyEnterCallback);
	m_CallbackLobbyGameCreated.Register(this, &USSK_MatchmakingSubsystem::OnLobbyGameCreatedCallback);
	m_CallbackLobbyInvite.Register(this, &USSK_MatchmakingSubsystem::OnLobbyInviteCallback);
	m_CallbackLobbyKicked.Register(this, &USSK_MatchmakingSubsystem::OnLobbyKickedCallback);
	m_CallbackLobbyMatchList.Register(this, &USSK_MatchmakingSubsystem::OnLobbyMatchListCallback);

 	if(IsRunningDedicatedServer())
 	{
	m_CallbackFavoritesListAccountsUpdated.SetGameserverFlag();
	m_CallbackFavoritesListChanged.SetGameserverFlag();
	m_CallbackLobbyChatMsg.SetGameserverFlag();
	m_CallbackLobbyChatUpdate.SetGameserverFlag();
	m_CallbackLobbyCreated.SetGameserverFlag();
	m_CallbackLobbyDataUpdate.SetGameserverFlag();
	m_CallbackLobbyEnter.SetGameserverFlag();
	m_CallbackLobbyGameCreated.SetGameserverFlag();
	m_CallbackLobbyInvite.SetGameserverFlag();
	m_CallbackLobbyKicked.SetGameserverFlag();
	m_CallbackLobbyMatchList.SetGameserverFlag();
}
#endif
}

USSK_MatchmakingSubsystem::~USSK_MatchmakingSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackFavoritesListAccountsUpdated.Unregister();
	m_CallbackFavoritesListChanged.Unregister();
	m_CallbackLobbyChatMsg.Unregister();
	m_CallbackLobbyChatUpdate.Unregister();
	m_CallbackLobbyCreated.Unregister();
	m_CallbackLobbyDataUpdate.Unregister();
	m_CallbackLobbyEnter.Unregister();
	m_CallbackLobbyGameCreated.Unregister();
	m_CallbackLobbyInvite.Unregister();
	m_CallbackLobbyKicked.Unregister();
	m_CallbackLobbyMatchList.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_MatchmakingSubsystem::OnFavoritesListAccountsCallbck(FavoritesListAccountsUpdated_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
		OnFavoritesListAccountsUpdated.Broadcast(Result);
	});
}

void USSK_MatchmakingSubsystem::OnFavoritesListChangedCallback(FavoritesListChanged_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FString IP = FIPv4Address(Param.m_nIP).ToString();
		int32 QueryPort = Param.m_nQueryPort;
		int32 ConnPort = Param.m_nConnPort;
		FSSK_AppId AppID = Param.m_nAppID;
		int32 Flags = Param.m_nFlags;
		bool Add = Param.m_bAdd;
		int32 AccountId = Param.m_unAccountId;
		OnFavoritesListChanged.Broadcast(IP, QueryPort, ConnPort, AppID, Flags, Add, AccountId);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyChatMsgCallback(LobbyChatMsg_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		FSSK_SteamId UserId = Param.m_ulSteamIDUser;
		TEnumAsByte<ESSK_LobbyChatEntryType> ChatEntryType = static_cast<ESSK_LobbyChatEntryType>(Param.m_eChatEntryType);
		int32 ChatID = Param.m_iChatID;
		
		// Check if this is a kick message
		if (ChatEntryType == ESSK_LobbyChatEntryType::ChatEntryTypeChatMsg)
		{
			// Get the chat message content
			char pchText[4096];
			CSteamID pchSteamIDUser;
			EChatEntryType peChatEntryType;
			if (SteamMatchmaking() && SteamMatchmaking()->GetLobbyChatEntry(LobbyId.GetSteamID(), ChatID, &pchSteamIDUser, pchText, sizeof(pchText), &peChatEntryType))
			{
				FString Message = UTF8_TO_TCHAR(pchText);
				
				// Check if this is a kick message (format: "SSK_KICK:<SteamID>")
				if (Message.StartsWith(TEXT("SSK_KICK:")))
				{
					// Extract the target Steam ID from the message
					FString TargetSteamIDString = Message.RightChop(9); // Remove "SSK_KICK:" prefix
					uint64 TargetSteamIDValue = FCString::Atoi64(*TargetSteamIDString);
					CSteamID TargetSteamID(TargetSteamIDValue);
					
					// Check if the local player is being kicked
					if (SteamUser() && SteamUser()->GetSteamID() == TargetSteamID)
					{
						UE_LOG(LogTemp, Warning, TEXT("[SSK_MatchmakingSubsystem] Local player was kicked from lobby. Leaving lobby automatically."));
						
						// Automatically leave the lobby
						if (SteamMatchmaking())
						{
							SteamMatchmaking()->LeaveLobby(LobbyId.GetSteamID());
						}
						
						// Broadcast the OnLobbyKicked event
						FSSK_SteamId AdminId = UserId; // The user who sent the kick message
						OnLobbyKicked.Broadcast(LobbyId, AdminId, false);
						
						// Don't broadcast the chat message as it's an internal kick command
						return;
					}
				}
			}
		}
		
		// Broadcast the normal chat message
		OnLobbyChatMsg.Broadcast(LobbyId, UserId, ChatEntryType, ChatID);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyChatUpdateCallback(LobbyChatUpdate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		FSSK_SteamId UserId = Param.m_ulSteamIDUserChanged;
		FSSK_SteamId MemberIDMakingChange = Param.m_ulSteamIDMakingChange;
		TEnumAsByte<ESSK_LobbyChatMemberStateChange> ChatMemberStateChange = static_cast<ESSK_LobbyChatMemberStateChange>(Param.m_rgfChatMemberStateChange);
		OnLobbyChatUpdate.Broadcast(LobbyId, UserId, MemberIDMakingChange, ChatMemberStateChange);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyCreatedCallback(LobbyCreated_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
		OnLobbyCreated.Broadcast(LobbyId, Result);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyDataUpdateCallback(LobbyDataUpdate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		FSSK_SteamId UserId = Param.m_ulSteamIDMember;
		bool Success = Param.m_bSuccess != 0;
		OnLobbyDataUpdate.Broadcast(LobbyId, UserId, Success);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyEnterCallback(LobbyEnter_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		bool bLocked = Param.m_bLocked;
		TEnumAsByte<ESSK_ChatRoomEnterResponse> Response = static_cast<ESSK_ChatRoomEnterResponse>(Param.m_EChatRoomEnterResponse);
		OnLobbyEnter.Broadcast(LobbyId, bLocked, Response);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyGameCreatedCallback(LobbyGameCreated_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		FSSK_SteamId GameServerId = Param.m_ulSteamIDGameServer;
		FString GameServerIP = FIPv4Address(Param.m_unIP).ToString();
		int32 GameServerPort = Param.m_usPort;
		OnLobbyGameCreated.Broadcast(LobbyId, GameServerId, GameServerIP, GameServerPort);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyInviteCallback(LobbyInvite_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		FSSK_SteamId SenderUserId = Param.m_ulSteamIDUser;
		FSSK_AppId AppId = Param.m_ulGameID;
		OnLobbyInvite.Broadcast(LobbyId, SenderUserId, AppId);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyKickedCallback(LobbyKicked_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		FSSK_SteamId LobbyId = Param.m_ulSteamIDLobby;
		FSSK_SteamId AdminId = Param.m_ulSteamIDAdmin;
		bool bKickedDueToDisconnect = Param.m_bKickedDueToDisconnect != 0;
		OnLobbyKicked.Broadcast(LobbyId, AdminId, bKickedDueToDisconnect);
	});
}

void USSK_MatchmakingSubsystem::OnLobbyMatchListCallback(LobbyMatchList_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		int32 LobbyCount = Param.m_nLobbiesMatching;
		OnLobbyMatchList.Broadcast(LobbyCount);
	});
}
#endif