// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "EML_LobbyGameState.h"
#include "ExtremeMultiplayerLobby.h"

// Log category is declared in ExtremeMultiplayerLobby.h and defined in ExtremeMultiplayerLobby.cpp

void AEML_LobbyGameState::DistributeNewChatMessage_Implementation(FEML_ChatMessage ChatMessage)
{
	// Validate message before distributing
	if (ChatMessage.Message.IsEmpty() || ChatMessage.Sender.IsEmpty())
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Invalid chat message received, skipping distribution"));
		return;
	}

	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Server distributing chat message from '%s': '%s'"), *ChatMessage.Sender, *ChatMessage.Message);
	
	// Call multicast to distribute to all clients (multicast RPCs execute on server too when called from server)
	Mlt_DistributeNewChatMessage(ChatMessage);
}

void AEML_LobbyGameState::Mlt_DistributeNewChatMessage_Implementation(FEML_ChatMessage ChatMessage)
{
	// This is called on all clients AND the server (when multicast is invoked from server)
	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Multicast received chat message from '%s': '%s' (IsServer: %d, IsClient: %d)"), 
		*ChatMessage.Sender, *ChatMessage.Message, HasAuthority() ? 1 : 0, GetNetMode() == NM_Client ? 1 : 0);
	
	// Broadcast to all bound delegates
	const int32 BoundCount = OnChatMessageReceived.GetAllObjects().Num();
	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Broadcasting chat message to %d bound delegates"), BoundCount);
	
	if (BoundCount == 0)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: No delegates bound to OnChatMessageReceived! Make sure you bind the event in your Blueprint widget."));
	}
	
	OnChatMessageReceived.Broadcast(ChatMessage);
}

