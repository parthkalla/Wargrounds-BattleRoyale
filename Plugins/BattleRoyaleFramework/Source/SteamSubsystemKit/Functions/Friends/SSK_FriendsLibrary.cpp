// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_FriendsLibrary.h"

void USSK_FriendsLibrary::ActivateGameOverlay(const FString& DialogToOpen)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->ActivateGameOverlay(TCHAR_TO_ANSI(*DialogToOpen));
	}
#endif
}

void USSK_FriendsLibrary::ActivateGameOverlayInviteDialog(const int64& SteamIdLobby)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId;
		SteamId.SetFromUint64(SteamIdLobby);
		SteamFriends()->ActivateGameOverlayInviteDialog(SteamId);
	}
#endif
}

void USSK_FriendsLibrary::ActivateGameOverlayToStore(const FSSK_AppId& AppID, bool bAddToCartAndShow)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->ActivateGameOverlayToStore(AppID.GetAppID(), bAddToCartAndShow ? k_EOverlayToStoreFlag_AddToCartAndShow : k_EOverlayToStoreFlag_None);
	}
#endif
}

void USSK_FriendsLibrary::ActivateGameOverlayToUser(const FString& Dialog, int64 SteamIdUser)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId;
		SteamId.SetFromUint64(SteamIdUser);
		SteamFriends()->ActivateGameOverlayToUser(TCHAR_TO_ANSI(*Dialog), SteamId);
	}
#endif
}

void USSK_FriendsLibrary::ActivateGameOverlayToWebPage(const FString& URL, bool bUseModal)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->ActivateGameOverlayToWebPage(TCHAR_TO_ANSI(*URL), bUseModal ? k_EActivateGameOverlayToWebPageMode_Modal : k_EActivateGameOverlayToWebPageMode_Default);
	}
#endif
}

void USSK_FriendsLibrary::ClearRichPresence()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->ClearRichPresence();
	}
#endif
}

bool USSK_FriendsLibrary::CloseClanChatWindowInSteam(int64 SteamIdClanChat)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId;
		SteamId.SetFromUint64(SteamIdClanChat);
		return SteamFriends()->CloseClanChatWindowInSteam(SteamId);
	}
	return false;
#else
	return false;
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetChatMemberByIndex(FSSK_SteamId SteamIdClan, int32 MemberIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return  SteamFriends()->GetChatMemberByIndex(SteamId, MemberIndex);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

bool USSK_FriendsLibrary::GetClanActivityCounts(FSSK_SteamId SteamIdClan, int32& Online, int32& InGame, int32& Chatting)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->GetClanActivityCounts(SteamId, &Online, &InGame, &Chatting);
	}
	return false;
#else
	return false;
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetClanByIndex(int32 ClanIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetClanByIndex(ClanIndex);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

int32 USSK_FriendsLibrary::GetClanChatMemberCount(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->GetClanChatMemberCount(SteamId);
	}
	return 0;
#else
	return 0;
#endif
}

int32 USSK_FriendsLibrary::GetClanChatMessage(FSSK_SteamId SteamIdClan, int32 MessageIndex, const TArray<uint8>& Text,
	FSSK_SteamId& SteamIdUser, FString& ChatEntryType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		CSteamID SteamIdUserOut;
		EChatEntryType EChatEntryType2;
		int32 Result = SteamFriends()->GetClanChatMessage(SteamId, MessageIndex, (char*)Text.GetData(), Text.Num(),&EChatEntryType2, &SteamIdUserOut);
		SteamIdUser = SteamIdUserOut;
		ChatEntryType = FString::Printf(TEXT("%d"), EChatEntryType2);
		return Result;
	}
	return 0;
#else
	return 0;
#endif
}

int32 USSK_FriendsLibrary::GetClanCount()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetClanCount();
	}
	return -1;
#else
	return 0;
#endif
}

FString USSK_FriendsLibrary::GetClanName(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return UTF8_TO_TCHAR(SteamFriends()->GetClanName(SteamId));
	}
	return FString();
#else
	return FString();
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetClanOfficerByIndex(FSSK_SteamId SteamIdClan, int32 OfficerIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->GetClanOfficerByIndex(SteamId, OfficerIndex);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

int32 USSK_FriendsLibrary::GetClanOfficerCount(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->GetClanOfficerCount(SteamId);
	}
	return -1;
#else
	return 0;
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetClanOwner(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->GetClanOwner(SteamId);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

FString USSK_FriendsLibrary::GetClanTag(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->GetClanTag(SteamId);
	}
	return FString();
#else
    	return FString();
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetCoplayFriend(int32 CoplayFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetCoplayFriend(CoplayFriend);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

int32 USSK_FriendsLibrary::GetCoplayFriendCount()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetCoplayFriendCount();
	}
	return -1;
#else
	return 0;
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetFriendByIndex(int32 FriendIndex, TArray<TEnumAsByte<ESSK_FriendFlags>> FriendFlags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		int iFriendFlags = 0;
		for (int i = 0; i < FriendFlags.Num(); i++)
		{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 2
			iFriendFlags |= FriendFlags[i].GetIntValue();
#else
			iFriendFlags |= FriendFlags[i].GetValue();
#endif
		}
		return SteamFriends()->GetFriendByIndex(FriendIndex, iFriendFlags);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

FSSK_AppId USSK_FriendsLibrary::GetFriendCoplayGame(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdFriend.GetSteamID();
		return SteamFriends()->GetFriendCoplayGame(SteamId);
	}
	return FSSK_AppId();
#else
	return FSSK_AppId();
#endif
}

FDateTime USSK_FriendsLibrary::GetFriendCoplayTime(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdFriend.GetSteamID();
		return FDateTime::FromUnixTimestamp(SteamFriends()->GetFriendCoplayTime(SteamId));
	}
	return FDateTime();
#else
	return FDateTime();
#endif
}

int32 USSK_FriendsLibrary::GetFriendCount(TArray<TEnumAsByte<ESSK_FriendFlags>> FriendFlags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		int iFriendFlags = 0;
		for (int i = 0; i < FriendFlags.Num(); i++)
		{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 2
			iFriendFlags |= FriendFlags[i].GetIntValue();
#else
			iFriendFlags |= FriendFlags[i].GetValue();
#endif
		}
		return SteamFriends()->GetFriendCount(iFriendFlags);
	}
	return -1;
#else
	return 0;
#endif
}

int32 USSK_FriendsLibrary::GetFriendCountFromSource(FSSK_SteamId SteamIdSource)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdSource.GetSteamID();
		return SteamFriends()->GetFriendCountFromSource(SteamId);
	}
	return -1;
#else
	return 0;
#endif
}

FSSK_SteamId USSK_FriendsLibrary::GetFriendFromSourceByIndex(FSSK_SteamId SteamIdSource, int32 FriendIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdSource.GetSteamID();
		return SteamFriends()->GetFriendFromSourceByIndex(SteamId, FriendIndex);
	}
	return FSSK_SteamId();
#else
	return FSSK_SteamId();
#endif
}

bool USSK_FriendsLibrary::GetFriendGamePlayed(FSSK_SteamId SteamIdFriend, FSSK_FriendGameInfo& GameInfo)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdFriend.GetSteamID();
		FriendGameInfo_t FriendGameInfo;
		bool bResult = SteamFriends()->GetFriendGamePlayed(SteamId, &FriendGameInfo);
		GameInfo = FriendGameInfo;
		return bResult;
	}
	return false;
#else
	return false;
#endif
}

int32 USSK_FriendsLibrary::GetFriendMessage(FSSK_SteamId SteamIdFriend, int32 MessageIndex, TArray<uint8>& Text, FString& ChatEntryType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		void *pText;
		int32 nSize = 0;
		EChatEntryType ChatEntryTypeV;
		int32 Val = SteamFriends()->GetFriendMessage(SteamIdFriend.GetSteamID(), MessageIndex, &pText, nSize, &ChatEntryTypeV);
		Text.SetNum(nSize);
		FMemory::Memcpy(Text.GetData(), pText, nSize);
		ChatEntryType = FString::Printf(TEXT("%d"), ChatEntryTypeV);
		return Val;
	}
	return 0;
#else
	return 0;
#endif
}

FString USSK_FriendsLibrary::GetFriendPersonaName(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return UTF8_TO_TCHAR(SteamFriends()->GetFriendPersonaName(SteamIdFriend.GetSteamID()));
	}
	return FString();
#else
	return FString();
#endif
}

FString USSK_FriendsLibrary::GetFriendPersonaNameHistory(FSSK_SteamId SteamIdFriend, int32 PersonaNameIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return UTF8_TO_TCHAR(SteamFriends()->GetFriendPersonaNameHistory(SteamIdFriend.GetSteamID(), PersonaNameIndex));
	}
	return FString();
#else
	return FString();
#endif
}

TEnumAsByte<ESSK_PersonaState> USSK_FriendsLibrary::GetFriendPersonaState(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return static_cast<ESSK_PersonaState>(SteamFriends()->GetFriendPersonaState(SteamIdFriend.GetSteamID()));
	}
	return ESSK_PersonaState::PersonaStateOffline;
#else
	return ESSK_PersonaState::PersonaStateOffline;
#endif
}

TEnumAsByte<ESSK_FriendRelationship> USSK_FriendsLibrary::GetFriendRelationship(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return static_cast<ESSK_FriendRelationship>(SteamFriends()->GetFriendRelationship(SteamIdFriend.GetSteamID()));
	}
	return ESSK_FriendRelationship::FriendRelationshipNone;
#else
	return ESSK_FriendRelationship::FriendRelationshipNone;
#endif
}

FString USSK_FriendsLibrary::GetFriendRichPresence(FSSK_SteamId SteamIdFriend, const FString& Key)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return UTF8_TO_TCHAR(SteamFriends()->GetFriendRichPresence(SteamIdFriend.GetSteamID(), TCHAR_TO_ANSI(*Key)));
	}
	return FString();
#else
	return FString();
#endif
}

FString USSK_FriendsLibrary::GetFriendRichPresenceKeyByIndex(FSSK_SteamId SteamIdFriend, int32 KeyIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return UTF8_TO_TCHAR(SteamFriends()->GetFriendRichPresenceKeyByIndex(SteamIdFriend.GetSteamID(), KeyIndex));
	}
	return FString();
#else
	return FString();
#endif
}

int32 USSK_FriendsLibrary::GetFriendRichPresenceKeyCount(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetFriendRichPresenceKeyCount(SteamIdFriend.GetSteamID());
	}
	return -1;
#else
	return 0;
#endif
}

int32 USSK_FriendsLibrary::GetFriendGroupCount()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetFriendsGroupCount();
	}
	return -1;
#else
	return -1;
#endif
}

FSSK_FriendsGroupID USSK_FriendsLibrary::GetFriendGroupIDByIndex(int32 GroupIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetFriendsGroupIDByIndex(GroupIndex);
	}
	return FSSK_FriendsGroupID();
#else
	return FSSK_FriendsGroupID();
#endif
}

int32 USSK_FriendsLibrary::GetFriendGroupMembersCount(FSSK_FriendsGroupID FriendsGroupID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetFriendsGroupMembersCount(FriendsGroupID.GetFriendsGroupID());
	}
	return -1;
#else
	return -1;
#endif
}

TArray<FSSK_SteamId> USSK_FriendsLibrary::GetFriendsGroupMembersList(FSSK_FriendsGroupID FriendsGroupID, int32 MembersCount)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		int32 nCount = SteamFriends()->GetFriendsGroupMembersCount(FriendsGroupID.GetFriendsGroupID());
		TArray<FSSK_SteamId> FriendsList;
		CSteamID SteamId1[50];
		SteamFriends()->GetFriendsGroupMembersList(FriendsGroupID.GetFriendsGroupID(), SteamId1, MembersCount);
		for (int32 i = 0; i < nCount; i++)
		{
			FriendsList.Add(FSSK_SteamId(SteamId1[i].ConvertToUint64()));
		}
		return FriendsList;
	}
	return TArray<FSSK_SteamId>();
#else
	return TArray<FSSK_SteamId>();
#endif
}

FString USSK_FriendsLibrary::GetFriendsGroupName(FSSK_FriendsGroupID FriendsGroupID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetFriendsGroupName(FriendsGroupID.GetFriendsGroupID());
	}
	return FString();
#else
	return FString();
#endif
}

int32 USSK_FriendsLibrary::GetFriendSteamLevel(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetFriendSteamLevel(SteamIdFriend.GetSteamID());
	}
	return -1;
#else
	return -1;
#endif
}

UTexture2D* USSK_FriendsLibrary::GetLargeFriendAvatar(FSSK_SteamId SteamIdFriend, int32& Avatar)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamFriends())
	{
		return nullptr;
	}
	Avatar = SteamFriends()->GetLargeFriendAvatar(SteamIdFriend.GetSteamID());
	if(Avatar == -1)
	{
		return nullptr;
	}
	uint8* AvatarData = new uint8[4 * 184 * 184];
	bool bSuccess = SteamUtils()->GetImageRGBA(Avatar, AvatarData, 4 * 184 * 184);
	if(!bSuccess)
	{
		delete[] AvatarData;
		return nullptr;
	}
	UTexture2D* Texture = UTexture2D::CreateTransient(184, 184,PF_R8G8B8A8);
	if(Texture)
	{
		uint8* MipData = static_cast<uint8*>(Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
		FMemory::Memcpy(MipData, AvatarData, 4 * 184 * 184);
		Texture->GetPlatformData()->Mips[0].BulkData.Unlock();
		Texture->UpdateResource();
	}
	delete[] AvatarData;
	return Texture;
#else
	return nullptr;
#endif
}

UTexture2D* USSK_FriendsLibrary::GetMediumFriendAvatar(FSSK_SteamId SteamIdFriend, int32& Avatar)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamFriends())
	{
		return nullptr;
	}
	Avatar = SteamFriends()->GetMediumFriendAvatar(SteamIdFriend.GetSteamID());
	if(Avatar == -1)
	{
		return nullptr;
	}
	uint8* AvatarData = new uint8[4 * 64 * 64];
	bool bSuccess = SteamUtils()->GetImageRGBA(Avatar, AvatarData, 4 * 64 * 64);
	if(!bSuccess)
	{
		delete[] AvatarData;
		return nullptr;
	}
	UTexture2D* Texture = UTexture2D::CreateTransient(64, 64,PF_R8G8B8A8);
	if(Texture)
	{
		uint8* MipData = static_cast<uint8*>(Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
		FMemory::Memcpy(MipData, AvatarData, 4 * 64 * 64);
		Texture->GetPlatformData()->Mips[0].BulkData.Unlock();
		Texture->UpdateResource();
	}
	delete[] AvatarData;
	return Texture;
#else
	return nullptr;
#endif
}

FString USSK_FriendsLibrary::GetPersonaName()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return UTF8_TO_TCHAR(SteamFriends()->GetPersonaName());
	}
	return FString();
#else
	return FString();
#endif
}

TEnumAsByte<ESSK_PersonaState> USSK_FriendsLibrary::GetPersonaState()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return static_cast<ESSK_PersonaState>(SteamFriends()->GetPersonaState());
	}
	return ESSK_PersonaState::PersonaStateOffline;
#else
	return ESSK_PersonaState::PersonaStateOffline;
#endif
}

FString USSK_FriendsLibrary::GetPlayerNickname(FSSK_SteamId SteamIdPlayer)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return UTF8_TO_TCHAR(SteamFriends()->GetPlayerNickname(SteamIdPlayer.GetSteamID()));
	}
	return FString();
#else
	return FString();
#endif
}

UTexture2D* USSK_FriendsLibrary::GetSmallFriendAvatar(FSSK_SteamId SteamIdFriend, int32& Avatar)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamFriends())
	{
		return nullptr;
	}
	Avatar = SteamFriends()->GetSmallFriendAvatar(SteamIdFriend.GetSteamID());
	if(Avatar == -1)
	{
		return nullptr;
	}
	uint8* AvatarData = new uint8[4 * 32 * 32];
	bool bSuccess = SteamUtils()->GetImageRGBA(Avatar, AvatarData, 4 * 32 * 32);
	if(!bSuccess)
	{
		delete[] AvatarData;
		return nullptr;
	}
	UTexture2D* Texture = UTexture2D::CreateTransient(32, 32,PF_R8G8B8A8);
	if(Texture)
	{
		uint8* MipData = static_cast<uint8*>(Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
		FMemory::Memcpy(MipData, AvatarData, 4 * 32 * 32);
		Texture->GetPlatformData()->Mips[0].BulkData.Unlock();
		Texture->UpdateResource();
	}
	delete[] AvatarData;
	return Texture;
#else
	return nullptr;
#endif
}

int32 USSK_FriendsLibrary::GetUserRestrictions()
{
#if WITH_STEAM_LEGACY_FRIENDS
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetUserRestrictions();
	}
	return -1;
#else
	return -1;
#endif
}

bool USSK_FriendsLibrary::HasFriend(FSSK_SteamId SteamIdFriend, TArray<TEnumAsByte<ESSK_FriendFlags>> FriendFlags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		int iFriendFlags = 0;
		for (int i = 0; i < FriendFlags.Num(); i++)
		{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 2
			iFriendFlags |= FriendFlags[i].GetIntValue();
#else
			iFriendFlags |= FriendFlags[i].GetValue();
#endif
		}
		return SteamFriends()->HasFriend(SteamIdFriend.GetSteamID(), iFriendFlags);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::InviteUserToGame(FSSK_SteamId SteamIdFriend, const FString& ConnectString)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->InviteUserToGame(SteamIdFriend.GetSteamID(), TCHAR_TO_ANSI(*ConnectString));
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::IsClanChatAdmin(FSSK_SteamId SteamIdClanChat, FSSK_SteamId SteamIdUser)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId1 = SteamIdClanChat.GetSteamID();
		CSteamID SteamId2 = SteamIdUser.GetSteamID();
		return SteamFriends()->IsClanChatAdmin(SteamId1, SteamId2);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::IsClanPublic(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->IsClanPublic(SteamId);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::IsClanOfficialGameGroup(FSSK_SteamId SteamIdClan)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClan.GetSteamID();
		return SteamFriends()->IsClanOfficialGameGroup(SteamId);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::IsClanChatWindowOpenInSteam(FSSK_SteamId SteamIdClanChat)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClanChat.GetSteamID();
		return SteamFriends()->IsClanChatWindowOpenInSteam(SteamId);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::IsFollowing(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->IsFollowing(SteamIdFriend.GetSteamID());
		return true;
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::IsUserInSource(FSSK_SteamId SteamIdFriend, FSSK_SteamId SteamIdSource)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->IsUserInSource(SteamIdFriend.GetSteamID(), SteamIdSource.GetSteamID());
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::LeaveClanChatRoom(FSSK_SteamId SteamIdClanChat)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClanChat.GetSteamID();
		return SteamFriends()->LeaveClanChatRoom(SteamId);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::ReplyToFriendMessage(FSSK_SteamId SteamIdFriend, const FString& Text)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->ReplyToFriendMessage(SteamIdFriend.GetSteamID(), TCHAR_TO_ANSI(*Text));
	}
	return false;
#else
	return false;
#endif
}

void USSK_FriendsLibrary::RequestFriendRichPresence(FSSK_SteamId SteamIdFriend)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->RequestFriendRichPresence(SteamIdFriend.GetSteamID());
	}
#endif
}

bool USSK_FriendsLibrary::RequestUserInfo(FSSK_SteamId SteamIdUser, bool bRequireNameOnly)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdUser.GetSteamID();
		return SteamFriends()->RequestUserInformation(SteamId, bRequireNameOnly);
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::SendClanChatMessage(FSSK_SteamId SteamIdClanChat, const FString& Text)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdClanChat.GetSteamID();
		return SteamFriends()->SendClanChatMessage(SteamId, TCHAR_TO_ANSI(*Text));
	}
	return false;
#else
	return false;
#endif
}

void USSK_FriendsLibrary::SetInGameVoiceSpeaking(FSSK_SteamId SteamIdFriend, bool bSpeaking)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->SetInGameVoiceSpeaking(SteamIdFriend.GetSteamID(), bSpeaking);
	}
#endif
}

void USSK_FriendsLibrary::SetListenForFriendMessage(bool bInterceptEnabled)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		SteamFriends()->SetListenForFriendsMessages(bInterceptEnabled);
	}
#endif
}

void USSK_FriendsLibrary::SetPlayedWith(FSSK_SteamId SteamIdUser)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		CSteamID SteamId = SteamIdUser.GetSteamID();
		SteamFriends()->SetPlayedWith(SteamId);
	}
#endif
}

bool USSK_FriendsLibrary::SetRichPresence(const FString& Key, const FString& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->SetRichPresence(TCHAR_TO_ANSI(*Key), TCHAR_TO_ANSI(*Value));
	}
	return false;
#else
	return false;
#endif
}

bool USSK_FriendsLibrary::BHasEquippedProfileItem(FSSK_SteamId SteamIdUser,
	TEnumAsByte<ESSK_ECommunityProfileItemType> ItemType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	return false;
#else
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->BHasEquippedProfileItem(SteamIdUser.GetSteamID(), static_cast<ECommunityProfileItemType>(ItemType.GetValue()));
	}
	return false;
#endif
#else
	return false;
#endif
}

FString USSK_FriendsLibrary::GetProfileItemPropertyString(FSSK_SteamId SteamIdUser,
	TEnumAsByte<ESSK_ECommunityProfileItemType> ItemType, TEnumAsByte<ESSK_ECommunityProfileItemProperty> Property)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	return FString();
#else
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetProfileItemPropertyString(SteamIdUser.GetSteamID(), static_cast<ECommunityProfileItemType>(ItemType.GetValue()), static_cast<ECommunityProfileItemProperty>(Property.GetValue()));
	}
	return FString();
#endif
#else
	return FString();
#endif
}

int32 USSK_FriendsLibrary::GetProfileItemPropertyUint(FSSK_SteamId SteamIdUser,
	TEnumAsByte<ESSK_ECommunityProfileItemType> ItemType, TEnumAsByte<ESSK_ECommunityProfileItemProperty> Property)
{
	
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
#if WITH_ENGINE_STEAM
	return -1;
#else
	if(SteamFriends() != nullptr)
	{
		return SteamFriends()->GetProfileItemPropertyUint(SteamIdUser.GetSteamID(), static_cast<ECommunityProfileItemType>(ItemType.GetValue()), static_cast<ECommunityProfileItemProperty>(Property.GetValue()));
	}
	return -1;
#endif
#else
	return -1;
#endif
}
