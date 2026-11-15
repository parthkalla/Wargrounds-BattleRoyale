// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_MatchmakingLibrary.h"
#include "Serialization/MemoryReader.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Containers/StringConv.h"
#include "SSK_SharedFile.h"
#include "GameFramework/PlayerState.h"

int32 USSK_MatchmakingLibrary::AddFavoriteGame(FSSK_AppId AppID, FString IP, int32 ConnPort, int32 QueryPort,
                                               TArray<int32> Flags, int32 Time32LastPlayedOnServer)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return -1;
	}
	int Data = 0;
	for (int i = 0; i < Flags.Num(); i++)
	{
		Data |= Flags[i];
	}
	FIPv4Address Var_Address;
	FIPv4Address::Parse(IP, Var_Address);
	return SteamMatchmaking()->AddFavoriteGame(AppID.GetAppID(), Var_Address.Value, ConnPort, QueryPort, Data, Time32LastPlayedOnServer);
#else
	return -1;
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListCompatibleMembersFilter(FSSK_SteamId SteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListCompatibleMembersFilter(SteamID.GetSteamID());
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListDistanceFilter(
	TEnumAsByte<ESSK_LobbyDistanceFilter> LobbyDistanceFilter)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListDistanceFilter(static_cast<ELobbyDistanceFilter>(LobbyDistanceFilter.GetValue()));
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListFilterSlotsAvailable(int32 SlotsAvailable)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListFilterSlotsAvailable(SlotsAvailable);
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListNearValueFilter(FString KeyToMatch, int32 ValueToBeCloseTo)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListNearValueFilter(TCHAR_TO_ANSI(*KeyToMatch), ValueToBeCloseTo);
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListNumericalFilter(FString KeyToMatch, int32 ValueToMatch,
	TEnumAsByte<ESSK_LobbyComparisonType> ComparisonType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListNumericalFilter(TCHAR_TO_ANSI(*KeyToMatch), ValueToMatch, static_cast<ELobbyComparison>(ComparisonType.GetValue()));
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListResultCountFilter(int32 MaxResults)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListResultCountFilter(MaxResults);
#endif
}

void USSK_MatchmakingLibrary::AddRequestLobbyListStringFilter(FString KeyToMatch, FString ValueToMatch,
	TEnumAsByte<ESSK_LobbyComparisonType> ComparisonType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->AddRequestLobbyListStringFilter(TCHAR_TO_ANSI(*KeyToMatch), TCHAR_TO_ANSI(*ValueToMatch), static_cast<ELobbyComparison>(ComparisonType.GetValue()));
#endif
}

bool USSK_MatchmakingLibrary::DeleteLobbyData(FSSK_SteamId SteamID, FString Key)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	return SteamMatchmaking()->DeleteLobbyData(SteamID.GetSteamID(), TCHAR_TO_ANSI(*Key));
#else
	return false;
#endif
}

bool USSK_MatchmakingLibrary::GetFavoriteGame(int32 GameIndex, FSSK_AppId& AppID, FString& IP, int32& ConnPort,
	int32& QueryPort, TArray<int32>& Flags, int32& Time32LastPlayedOnServer)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	uint32 Var_IP;
	int Data = 0;
	AppId_t AppID_t;
	uint16 Var_ConnPort;
	uint16 Var_QueryPort;
	uint32 Var_Time32LastPlayedOnServer;
	uint32 Var_Data;
	bool Result = SteamMatchmaking()->GetFavoriteGame(GameIndex, &AppID_t, &Var_IP, &Var_ConnPort, &Var_QueryPort, &Var_Data, &Var_Time32LastPlayedOnServer);
	AppID = AppID_t;
	IP = FIPv4Address(Var_IP).ToString();
	for (int i = 0; i < 32; i++)
	{
		if(Data & (1 << i))
		{
			Flags.Add(1 << i);
		}
	}
	Time32LastPlayedOnServer = Var_Time32LastPlayedOnServer;
	ConnPort = Var_ConnPort;
	QueryPort = Var_QueryPort;
	return Result;
#else
	return false;
#endif
}

int32 USSK_MatchmakingLibrary::GetFavoriteGameCount()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return -1;
	}
	return SteamMatchmaking()->GetFavoriteGameCount();
#else
	return -1;
#endif
}

FSSK_SteamId USSK_MatchmakingLibrary::GetLobbyByIndex(int32 LobbyIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return FSSK_SteamId(0);
	}
	return SteamMatchmaking()->GetLobbyByIndex(LobbyIndex);
#else
	return FSSK_SteamId(0);
#endif
}

void USSK_MatchmakingLibrary::GetLobbyChatEntry(FSSK_SteamId LobbyID, int32 ChatID, FSSK_SteamId& OutSteamIDUser,
	FString& OutChatEntry, TEnumAsByte<ESSK_LobbyChatEntryType>& OutEntryType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	// 1) Sanity-check the Steam interface
	if (!SteamMatchmaking())
	{
		OutSteamIDUser = FSSK_SteamId();
		OutChatEntry   = TEXT("");
		OutEntryType   = static_cast<ESSK_LobbyChatEntryType>(k_EChatEntryTypeInvalid);
		return;
	}

	// 2)  Reject negative indices
	if (ChatID < 0)
	{
		OutSteamIDUser = FSSK_SteamId();
		OutChatEntry   = TEXT("");
		OutEntryType   = static_cast<ESSK_LobbyChatEntryType>(k_EChatEntryTypeInvalid);
		return;
	}

	CSteamID LobbySteamID = LobbyID.GetSteamID();

	// 3) Allocate a fixed 4 KB buffer (Based on steam docs)
	constexpr int32 MaxBuf = 4096;
	TArray<uint8> Buffer;
	Buffer.AddUninitialized(MaxBuf);

	CSteamID        SenderSteamID;
	EChatEntryType  SteamType;

	// 4) Pull the entry
	int32 BytesRead = SteamMatchmaking()->GetLobbyChatEntry(
		LobbySteamID,
		ChatID,
		&SenderSteamID,
		Buffer.GetData(),
		Buffer.Num(),
		&SteamType);

	// 5) Fill required out-params
	OutSteamIDUser = FSSK_SteamId(SenderSteamID.ConvertToUint64());
	OutEntryType   = static_cast<ESSK_LobbyChatEntryType>(SteamType);

	// 6) Decode UTF-8 safely
	if (BytesRead > 0)
	{
		const ANSICHAR* Raw = reinterpret_cast<const ANSICHAR*>(Buffer.GetData());
		FUTF8ToTCHAR    Converter(Raw, BytesRead);      // size-aware conversion
		OutChatEntry = FString(Converter.Length(), Converter.Get());
	}
	else
	{
		OutChatEntry = TEXT("");
	}
#endif
}

FString USSK_MatchmakingLibrary::GetLobbyData(FSSK_SteamId LobbyID, FString Key)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return "";
	}
	return UTF8_TO_TCHAR(SteamMatchmaking()->GetLobbyData(LobbyID.GetSteamID(), TCHAR_TO_ANSI(*Key)));
#else
	return "";
#endif
}

bool USSK_MatchmakingLibrary::GetLobbyDataByIndex(FSSK_SteamId LobbyID, int32 DataIndex, FString& Key, FString& Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	char Var_Key[4096];
	char Var_Value[4096];
	bool Result = SteamMatchmaking()->GetLobbyDataByIndex(LobbyID.GetSteamID(), DataIndex, Var_Key, 4096, Var_Value, 4096);
	Key = FString(Var_Key);
	Value = FString(Var_Value);
	return Result;
#else
	return false;
#endif
}

int32 USSK_MatchmakingLibrary::GetLobbyDataCount(FSSK_SteamId LobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return -1;
	}
	return SteamMatchmaking()->GetLobbyDataCount(LobbyID.GetSteamID());
#else
	return -1;
#endif
}

bool USSK_MatchmakingLibrary::GetLobbyGameServer(FSSK_SteamId LobbyID, FString& ServerIP, int32& ServerPort,
	FSSK_SteamId& SteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	uint32 Var_ServerIP;
	uint16 Var_ServerPort;
	CSteamID Var_SteamID;
	bool Result = SteamMatchmaking()->GetLobbyGameServer(LobbyID.GetSteamID(), &Var_ServerIP, &Var_ServerPort, &Var_SteamID);
	ServerIP = FIPv4Address(Var_ServerIP).ToString();
	ServerPort = Var_ServerPort;
	SteamID = Var_SteamID;
	return Result;
#else
	return false;
#endif
}

FSSK_SteamId USSK_MatchmakingLibrary::GetLobbyMemberByIndex(FSSK_SteamId LobbyID, int32 MemberIndex)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return FSSK_SteamId(0);
	}
	return SteamMatchmaking()->GetLobbyMemberByIndex(LobbyID.GetSteamID(), MemberIndex);
#else
	return FSSK_SteamId(0);
#endif
}

FString USSK_MatchmakingLibrary::GetLobbyMemberData(FSSK_SteamId LobbyID, FSSK_SteamId UserID, FString Key)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return "";
	}
	return UTF8_TO_TCHAR(SteamMatchmaking()->GetLobbyMemberData(LobbyID.GetSteamID(), UserID.GetSteamID(), TCHAR_TO_ANSI(*Key)));
#else
	return "";
#endif
}

int32 USSK_MatchmakingLibrary::GetLobbyMemberLimit(FSSK_SteamId LobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return -1;
	}
	return SteamMatchmaking()->GetLobbyMemberLimit(LobbyID.GetSteamID());
#else
	return -1;
#endif
}

FSSK_SteamId USSK_MatchmakingLibrary::GetLobbyOwner(FSSK_SteamId LobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return FSSK_SteamId(0);
	}
	return SteamMatchmaking()->GetLobbyOwner(LobbyID.GetSteamID());
#else
	return FSSK_SteamId(0);
#endif
}

int32 USSK_MatchmakingLibrary::GetNumLobbyMembers(FSSK_SteamId LobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return -1;
	}
	return SteamMatchmaking()->GetNumLobbyMembers(LobbyID.GetSteamID());
#else
	return -1;
#endif
}

bool USSK_MatchmakingLibrary::InviteUserToLobby(FSSK_SteamId LobbyID, FSSK_SteamId SteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	return SteamMatchmaking()->InviteUserToLobby(LobbyID.GetSteamID(), SteamID.GetSteamID());
#else
	return false;
#endif
}

void USSK_MatchmakingLibrary::LeaveLobby(FSSK_SteamId LobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->LeaveLobby(LobbyID.GetSteamID());
#endif
}

bool USSK_MatchmakingLibrary::RemoveFavoriteGame(FSSK_AppId AppID, FString IP, int32 ConnPort, int32 QueryPort,
	TArray<int32> Flags)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	int Data = 0;
	for (int i = 0; i < Flags.Num(); i++)
	{
		Data |= Flags[i];
	}
	FIPv4Address Var_Address;
	FIPv4Address::Parse(IP, Var_Address);
	return SteamMatchmaking()->RemoveFavoriteGame(AppID.GetAppID(), Var_Address.Value, ConnPort, QueryPort, Data);
#else
	return false;
#endif
}

bool USSK_MatchmakingLibrary::RequestLobbyData(FSSK_SteamId LobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	return SteamMatchmaking()->RequestLobbyData(LobbyID.GetSteamID());
#else
	return false;
#endif
}

bool USSK_MatchmakingLibrary::SendLobbyChatMessage(FSSK_SteamId LobbyID, FString Message)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	// Convert FString ? UTF-8 (null-terminated)
	const FTCHARToUTF8 UTF8(*Message);
	const int32 ByteLen = UTF8.Length();
	
	// Steam: include the terminating NUL in cbMsg
	return SteamMatchmaking()->SendLobbyChatMsg(
		LobbyID.GetSteamID(),
		UTF8.Get(),
		ByteLen + 1
	);
#else
	return false;
#endif
}

void USSK_MatchmakingLibrary::SetLinkedLobby(FSSK_SteamId LobbyID, FSSK_SteamId DependentLobbyID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->SetLinkedLobby(LobbyID.GetSteamID(), DependentLobbyID.GetSteamID());
#endif
}

bool USSK_MatchmakingLibrary::SetLobbyData(FSSK_SteamId LobbyID, FString Key, FString Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	return SteamMatchmaking()->SetLobbyData(LobbyID.GetSteamID(), TCHAR_TO_ANSI(*Key), TCHAR_TO_ANSI(*Value));
#else
	return false;
#endif
}

void USSK_MatchmakingLibrary::SetLobbyGameServer(FSSK_SteamId LobbyID, FString ServerIP, int32 ServerPort, FSSK_SteamId SteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	FIPv4Address Var_ServerIP;
	FIPv4Address::Parse(ServerIP, Var_ServerIP);
	SteamMatchmaking()->SetLobbyGameServer(LobbyID.GetSteamID(), Var_ServerIP.Value, ServerPort, SteamID.GetSteamID());
#endif
}

bool USSK_MatchmakingLibrary::SetLobbyJoinable(FSSK_SteamId LobbyID, bool bJoinable)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	return SteamMatchmaking()->SetLobbyJoinable(LobbyID.GetSteamID(), bJoinable);
#else
	return false;
#endif
}

void USSK_MatchmakingLibrary::SetLobbyMemberData(FSSK_SteamId LobbyID, FString Key, FString Value)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->SetLobbyMemberData(LobbyID.GetSteamID(), TCHAR_TO_ANSI(*Key), TCHAR_TO_ANSI(*Value));
#endif
}

void USSK_MatchmakingLibrary::SetLobbyMemberLimit(FSSK_SteamId LobbyID, int32 MemberLimit)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->SetLobbyMemberLimit(LobbyID.GetSteamID(), MemberLimit);
#endif
}

void USSK_MatchmakingLibrary::SetLobbyOwner(FSSK_SteamId LobbyID, FSSK_SteamId SteamID)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return;
	}
	SteamMatchmaking()->SetLobbyOwner(LobbyID.GetSteamID(), SteamID.GetSteamID());
#endif
}

bool USSK_MatchmakingLibrary::SetLobbyType(FSSK_SteamId LobbyID, TEnumAsByte<ESSK_LobbyType> LobbyType)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking())
	{
		return false;
	}
	return SteamMatchmaking()->SetLobbyType(LobbyID.GetSteamID(), static_cast<ELobbyType>(LobbyType.GetValue()));
#else
	return false;
#endif
}

bool USSK_MatchmakingLibrary::KickPlayerFromLobby(FSSK_SteamId LobbyID, APlayerState* TargetPlayerState)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if(!SteamMatchmaking() || !SteamUser())
	{
		return false;
	}

	// Validate PlayerState
	if (!TargetPlayerState)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] TargetPlayerState is null."));
		return false;
	}

	// Get Steam ID from PlayerState
	FUniqueNetIdRepl UniqueNetId = TargetPlayerState->GetUniqueId();
	if (!UniqueNetId.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] TargetPlayerState has invalid UniqueNetId."));
		return false;
	}

	// Convert UniqueNetId to Steam ID
	FSSK_SteamId TargetPlayerID = USSK_SharedFile::GetSteamIdFromUniqueNetId(UniqueNetId);
	if (!TargetPlayerID.GetSteamID().IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] Failed to convert UniqueNetId to Steam ID. PlayerState: %s"), 
			*GetNameSafe(TargetPlayerState));
		return false;
	}

	// Get the local player's Steam ID
	FSSK_SteamId LocalPlayerID = SteamUser()->GetSteamID();
	
	// Get the lobby owner
	FSSK_SteamId LobbyOwnerID = GetLobbyOwner(LobbyID);
	
	// Only the lobby owner can kick players
	if (LocalPlayerID.GetSteamID() != LobbyOwnerID.GetSteamID())
	{
		UE_LOG(LogTemp, Warning, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] Only the lobby owner can kick players. LocalPlayerID: %llu, LobbyOwnerID: %llu"), 
			LocalPlayerID.GetSteamID().ConvertToUint64(), LobbyOwnerID.GetSteamID().ConvertToUint64());
		return false;
	}

	// Check if target player is in the lobby
	int32 NumMembers = GetNumLobbyMembers(LobbyID);
	bool bTargetPlayerInLobby = false;
	for (int32 i = 0; i < NumMembers; i++)
	{
		FSSK_SteamId MemberID = GetLobbyMemberByIndex(LobbyID, i);
		if (MemberID.GetSteamID() == TargetPlayerID.GetSteamID())
		{
			bTargetPlayerInLobby = true;
			break;
		}
	}

	if (!bTargetPlayerInLobby)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] Target player is not in the lobby. TargetPlayerID: %llu, PlayerState: %s"), 
			TargetPlayerID.GetSteamID().ConvertToUint64(), *GetNameSafe(TargetPlayerState));
		return false;
	}

	// Send a special kick message via SendLobbyChatMsg
	// Format: "SSK_KICK:<TargetPlayerSteamID>"
	FString KickMessage = FString::Printf(TEXT("SSK_KICK:%llu"), TargetPlayerID.GetSteamID().ConvertToUint64());
	
	bool bSuccess = SendLobbyChatMessage(LobbyID, KickMessage);
	if (bSuccess)
	{
		UE_LOG(LogTemp, Log, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] Kick message sent successfully. TargetPlayerID: %llu, PlayerState: %s"), 
			TargetPlayerID.GetSteamID().ConvertToUint64(), *GetNameSafe(TargetPlayerState));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[SSK_MatchmakingLibrary::KickPlayerFromLobby] Failed to send kick message. TargetPlayerID: %llu, PlayerState: %s"), 
			TargetPlayerID.GetSteamID().ConvertToUint64(), *GetNameSafe(TargetPlayerState));
	}

	return bSuccess;
#else
	return false;
#endif
}
