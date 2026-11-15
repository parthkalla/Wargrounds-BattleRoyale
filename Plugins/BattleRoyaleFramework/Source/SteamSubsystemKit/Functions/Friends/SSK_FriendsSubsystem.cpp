// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_FriendsSubsystem.h"
#include "Async/Async.h"


USSK_FriendsSubsystem::USSK_FriendsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		m_CallbackAvatarImageLoaded.Register(this, &USSK_FriendsSubsystem::OnAvatarImageLoadedCallback);
		m_CallbackFriendRichPresenceUpdate.Register(this, &USSK_FriendsSubsystem::OnFriendRichPresenceUpdateCallback);
		m_CallbackDownloadClanActivityCountsResult.Register(this, &USSK_FriendsSubsystem::OnDownloadClanActivityCountsResultCallback);
		m_CallbackFriendEnumerateFollowingList.Register(this, &USSK_FriendsSubsystem::OnFriendEnumerateFollowingListCallback);
		m_CallbackFriendsGetFollowerCount.Register(this, &USSK_FriendsSubsystem::OnFriendsGetFollowerCountCallback);
		m_CallbackFriendsIsFollowing.Register(this, &USSK_FriendsSubsystem::OnFriendsIsFollowingCallback);
		m_CallbackGameConnectedChatJoin.Register(this, &USSK_FriendsSubsystem::OnGameConnectedChatJoinCallback);
		m_CallbackGameConnectedChatLeave.Register(this, &USSK_FriendsSubsystem::OnGameConnectedChatLeaveCallback);
		m_CallbackGameConnectedClanChatMsg.Register(this, &USSK_FriendsSubsystem::OnGameConnectedClanChatMsgCallback);
		m_CallbackGameConnectedFriendChatMsg.Register(this, &USSK_FriendsSubsystem::OnGameConnectedFriendChatMsgCallback);
		m_CallbackGameLobbyJoinRequested.Register(this, &USSK_FriendsSubsystem::OnGameLobbyJoinRequestedCallback);
		m_CallbackGameOverlayActivated.Register(this, &USSK_FriendsSubsystem::OnGameOverlayActivatedCallback);
		m_CallbackGameRichPresenceJoinRequested.Register(this, &USSK_FriendsSubsystem::OnGameRichPresenceJoinRequestedCallback);
		m_CallbackGameServerChangeRequested.Register(this, &USSK_FriendsSubsystem::OnGameServerChangeRequestedCallback);
		m_CallbackJoinClanChatRoomCompletionResult.Register(this, &USSK_FriendsSubsystem::OnJoinClanChatRoomCompletionResultCallback);
		m_CallbackPersonaStateChange.Register(this, &USSK_FriendsSubsystem::OnPersonaStateChangeCallback);
#if WITH_STEAM_LEGACY_FRIENDS
		m_CallbackSetPersonaNameResponse.Register(this, &USSK_FriendsSubsystem::OnSetPersonaNameResponseCallback);
#endif
		m_CallbackClanOfficerList.Register(this, &USSK_FriendsSubsystem::OnClanOfficerListCallback);

		if(IsRunningDedicatedServer())
		{
			m_CallbackAvatarImageLoaded.SetGameserverFlag();
			m_CallbackFriendRichPresenceUpdate.SetGameserverFlag();
			m_CallbackDownloadClanActivityCountsResult.SetGameserverFlag();
			m_CallbackFriendEnumerateFollowingList.SetGameserverFlag();
			m_CallbackFriendsGetFollowerCount.SetGameserverFlag();
			m_CallbackFriendsIsFollowing.SetGameserverFlag();
			m_CallbackGameConnectedChatJoin.SetGameserverFlag();
			m_CallbackGameConnectedChatLeave.SetGameserverFlag();
			m_CallbackGameConnectedClanChatMsg.SetGameserverFlag();
			m_CallbackGameConnectedFriendChatMsg.SetGameserverFlag();
			m_CallbackGameLobbyJoinRequested.SetGameserverFlag();
			m_CallbackGameOverlayActivated.SetGameserverFlag();
			m_CallbackGameRichPresenceJoinRequested.SetGameserverFlag();
			m_CallbackGameServerChangeRequested.SetGameserverFlag();
			m_CallbackJoinClanChatRoomCompletionResult.SetGameserverFlag();
			m_CallbackPersonaStateChange.SetGameserverFlag();
#if WITH_STEAM_LEGACY_FRIENDS
			m_CallbackSetPersonaNameResponse.SetGameserverFlag();
#endif
			m_CallbackClanOfficerList.SetGameserverFlag();
		}
	}
#endif
}

USSK_FriendsSubsystem::~USSK_FriendsSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackAvatarImageLoaded.Unregister();
	m_CallbackFriendRichPresenceUpdate.Unregister();
	m_CallbackDownloadClanActivityCountsResult.Unregister();
	m_CallbackFriendEnumerateFollowingList.Unregister();
	m_CallbackFriendsGetFollowerCount.Unregister();
	m_CallbackFriendsIsFollowing.Unregister();
	m_CallbackGameConnectedChatJoin.Unregister();
	m_CallbackGameConnectedChatLeave.Unregister();
	m_CallbackGameConnectedClanChatMsg.Unregister();
	m_CallbackGameConnectedFriendChatMsg.Unregister();
	m_CallbackGameLobbyJoinRequested.Unregister();
	m_CallbackGameOverlayActivated.Unregister();
	m_CallbackGameRichPresenceJoinRequested.Unregister();
	m_CallbackGameServerChangeRequested.Unregister();
	m_CallbackJoinClanChatRoomCompletionResult.Unregister();
	m_CallbackPersonaStateChange.Unregister();
#if WITH_STEAM_LEGACY_FRIENDS
	m_CallbackSetPersonaNameResponse.Unregister();
#endif
	m_CallbackClanOfficerList.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)

void USSK_FriendsSubsystem::OnAvatarImageLoadedCallback(AvatarImageLoaded_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnAvatarImageLoaded.Broadcast(Param.m_steamID, Param.m_iImage, Param.m_iWide, Param.m_iTall);
	});
}

void USSK_FriendsSubsystem::OnFriendRichPresenceUpdateCallback(FriendRichPresenceUpdate_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnFriendRichPresenceUpdate.Broadcast(Param.m_steamIDFriend, Param.m_nAppID);
	});
}

void USSK_FriendsSubsystem::OnDownloadClanActivityCountsResultCallback(DownloadClanActivityCountsResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnDownloadClanActivityCountsResult.Broadcast(Param.m_bSuccess);
	});
}

void USSK_FriendsSubsystem::OnFriendEnumerateFollowingListCallback(FriendsEnumerateFollowingList_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		TArray<FSSK_SteamId> SteamIDList;
		for (int32 i = 0; i < Param.m_nResultsReturned; i++)
		{
			SteamIDList.Add(Param.m_rgSteamID[i]);
		}
		OnFriendEnumerateFollowingList.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), SteamIDList, Param.m_nResultsReturned, Param.m_nTotalResultCount);
	});
}

void USSK_FriendsSubsystem::OnFriendsGetFollowerCountCallback(FriendsGetFollowerCount_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnFriendsGetFollowerCount.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_steamID, Param.m_nCount);
	});
}

void USSK_FriendsSubsystem::OnFriendsIsFollowingCallback(FriendsIsFollowing_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnFriendsIsFollowing.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_steamID, Param.m_bIsFollowing);
	});
}

void USSK_FriendsSubsystem::OnGameConnectedChatJoinCallback(GameConnectedChatJoin_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameConnectedChatJoin.Broadcast(Param.m_steamIDClanChat, Param.m_steamIDUser);
	});
}

void USSK_FriendsSubsystem::OnGameConnectedChatLeaveCallback(GameConnectedChatLeave_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameConnectedChatLeave.Broadcast(Param.m_steamIDClanChat, Param.m_steamIDUser, Param.m_bKicked, Param.m_bDropped);
	});
}

void USSK_FriendsSubsystem::OnGameConnectedClanChatMsgCallback(GameConnectedClanChatMsg_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameConnectedClanChatMsg.Broadcast(Param.m_steamIDClanChat, Param.m_steamIDUser, Param.m_iMessageID);
	});
}

void USSK_FriendsSubsystem::OnGameConnectedFriendChatMsgCallback(GameConnectedFriendChatMsg_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameConnectedFriendChatMsg.Broadcast(Param.m_steamIDUser, Param.m_iMessageID);
	});
}

void USSK_FriendsSubsystem::OnGameLobbyJoinRequestedCallback(GameLobbyJoinRequested_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameLobbyJoinRequested.Broadcast(Param.m_steamIDFriend, Param.m_steamIDLobby);
	});
}
void USSK_FriendsSubsystem::OnGameOverlayActivatedCallback(GameOverlayActivated_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameOverlayActivated.Broadcast(Param.m_bActive != 0);
	});
}

void USSK_FriendsSubsystem::OnGameRichPresenceJoinRequestedCallback(GameRichPresenceJoinRequested_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameRichPresenceJoinRequested.Broadcast(Param.m_steamIDFriend, Param.m_rgchConnect);
	});
}

void USSK_FriendsSubsystem::OnGameServerChangeRequestedCallback(GameServerChangeRequested_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGameServerChangeRequested.Broadcast(Param.m_rgchServer, Param.m_rgchPassword);
	});
}

void USSK_FriendsSubsystem::OnJoinClanChatRoomCompletionResultCallback(JoinClanChatRoomCompletionResult_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnJoinClanChatRoomCompletionResult.Broadcast(Param.m_steamIDClanChat, static_cast<ESSK_ChatRoomEnterResponse>(Param.m_eChatRoomEnterResponse));
	});
}

void USSK_FriendsSubsystem::OnPersonaStateChangeCallback(PersonaStateChange_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnPersonaStateChange.Broadcast(Param.m_ulSteamID, Param.m_nChangeFlags);
	});
}

#if WITH_STEAM_LEGACY_FRIENDS
void USSK_FriendsSubsystem::OnSetPersonaNameResponseCallback(SetPersonaNameResponse_t* pParam)
{
	auto Param = *pParam;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnSetPersonaNameResponse.Broadcast(static_cast<ESSK_Result>(Param.m_result), Param.m_bLocalSuccess, Param.m_bSuccess);
	});
}
#endif

void USSK_FriendsSubsystem::OnClanOfficerListCallback(ClanOfficerListResponse_t* ClanOfficerListResponse)
{
	auto Param = *ClanOfficerListResponse;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnClanOfficerList.Broadcast(Param.m_steamIDClan, Param.m_cOfficers, Param.m_bSuccess != 0);
	});
}
#endif
