// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EML_LobbyController.h"
#include "GameFramework/GameStateBase.h"
#include "EML_LobbyGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEML_OnChatMessageReceived, FEML_ChatMessage, ChatMessage);
UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API AEML_LobbyGameState : public AGameStateBase
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	FEML_OnChatMessageReceived OnChatMessageReceived;
	
	UFUNCTION(Server, Reliable)
	void DistributeNewChatMessage(FEML_ChatMessage ChatMessage);

	UFUNCTION(NetMulticast, Reliable)
	void Mlt_DistributeNewChatMessage(FEML_ChatMessage ChatMessage);
};

