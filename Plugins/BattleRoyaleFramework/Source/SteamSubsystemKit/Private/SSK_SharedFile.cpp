// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_SharedFile.h"
#include "Online/CoreOnline.h"
#include "Interfaces/IPluginManager.h"
#if ENGINE_MAJOR_VERSION >= 5
#include "GameFramework/OnlineReplStructs.h"
#endif
#include "Misc/FileHelper.h"


TArray<uint8> USSK_SharedFile::ConvertStringToUint8Array(FString String)
{
	TArray<uint8> Array;
	Array.AddUninitialized(String.Len());
	for (int32 i = 0; i < String.Len(); i++) {
		Array[i] = String[i];
	}
	return Array;
}

FString USSK_SharedFile::ConvertUint8ArrayToString(TArray<uint8> Array)
{
	return FString(Array.Num(), UTF8_TO_TCHAR(Array.GetData()));
}

FString USSK_SharedFile::ConvertHexUint8ArrayToString(TArray<uint8> Array)
{
	return BytesToHex(Array.GetData(), Array.Num());
}	

TArray<uint8> USSK_SharedFile::ConvertFileToUint8Array(FString FilePath, bool& bSuccess)
{
	TArray<uint8> Array;
	bSuccess = FFileHelper::LoadFileToArray(Array, *FilePath);
	return Array;
}

int64 USSK_SharedFile::ConvertSteamIdToInt64(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return SteamId.GetSteamID().ConvertToUint64();
#else
	return -11;
#endif
}

FSSK_SteamId USSK_SharedFile::ConvertInt64ToSteamId(int64 Int64)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	CSteamID SteamId;
	SteamId.SetFromUint64(Int64);
	return SteamId;
#else
	return FSSK_SteamId();
#endif
}

FSSK_AccountID USSK_SharedFile::GetAccountID(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return SteamId.GetSteamID().GetAccountID();
#else
	return FSSK_AccountID();
#endif
}

TEnumAsByte<ESSK_Universe> USSK_SharedFile::GetUniverse(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return static_cast<TEnumAsByte<ESSK_Universe>>(SteamId.GetSteamID().GetEUniverse());
#else
	return UniverseInvalid;
#endif
}

bool USSK_SharedFile::IsValidSteamId(FSSK_SteamId SteamId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return SteamId.GetSteamID().IsValid();
#else
	return false;
#endif
}

bool USSK_SharedFile::IsValidGameId(FSSK_GameID GameId)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return GameId.GetGameID().IsValid();
#else
	return false;
#endif
}

bool USSK_SharedFile::IsEqualSteamId(FSSK_SteamId SteamId1, FSSK_SteamId SteamId2)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return SteamId1.GetSteamID() == SteamId2.GetSteamID();
#else
	return false;
#endif
}

bool USSK_SharedFile::IsEqualGameId(FSSK_GameID GameId1, FSSK_GameID GameId2)
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	return GameId1.GetGameID() == GameId2.GetGameID();
#else
	return false;
#endif
}

#if ENGINE_MAJOR_VERSION >= 5
FSSK_SteamId USSK_SharedFile::GetSteamIdFromUniqueNetId(const FUniqueNetIdRepl& UniqueNetId)
{
	if(!UniqueNetId.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("UniqueNetId is not valid"));
		return FSSK_SteamId();
	}
	if(!UniqueNetId.GetUniqueNetId().IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("UniqueNetId is not valid"));
		return FSSK_SteamId();
	}
	return FSSK_SteamId(UniqueNetId.GetUniqueNetId().ToSharedRef()->ToString());
}
#endif
