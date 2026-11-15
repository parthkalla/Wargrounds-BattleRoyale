// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_PlayerDetails_AsyncFunction.h"

#include "Async/Async.h"
#include "Interfaces/IPv4/IPv4Address.h"

USSK_PlayerDetails_AsyncFunction* USSK_PlayerDetails_AsyncFunction::RequestPlayerDetails(const FString& ServerIP,
	int32 ServerPort)
{
	USSK_PlayerDetails_AsyncFunction* BlueprintNode = NewObject<USSK_PlayerDetails_AsyncFunction>();
	BlueprintNode->Var_ServerIP = ServerIP;
	BlueprintNode->Var_ServerPort = ServerPort;
	return BlueprintNode;
}

void USSK_PlayerDetails_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	if (!SteamMatchmakingServers())
	{
		return;
	}
	FIPv4Address Var_Address;
	FIPv4Address::Parse(Var_ServerIP, Var_Address);
	ServerQueryHandle = SteamMatchmakingServers()->PlayerDetails(Var_Address.Value, Var_ServerPort, this);
#else
	OnPlayersFailedToRespond.Broadcast();
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_PlayerDetails_AsyncFunction::AddPlayerToList(const char* pchName, int nScore, float flTimePlayed)
{
	FString PlayerName = UTF8_TO_TCHAR(pchName);
	OnAddPlayerToList.Broadcast(PlayerName, nScore, flTimePlayed);
}

void USSK_PlayerDetails_AsyncFunction::PlayersFailedToRespond()
{
	OnPlayersFailedToRespond.Broadcast();
	SteamMatchmakingServers()->CancelServerQuery(ServerQueryHandle);
	SetReadyToDestroy();
	MarkAsGarbage();
}

void USSK_PlayerDetails_AsyncFunction::PlayersRefreshComplete()
{
	AsyncTask(ENamedThreads::GameThread, [this]()
	{
		OnPlayersRefreshComplete.Broadcast();
	});
	SteamMatchmakingServers()->CancelServerQuery(ServerQueryHandle);
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif