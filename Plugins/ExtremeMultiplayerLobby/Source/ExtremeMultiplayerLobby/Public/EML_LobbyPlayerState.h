// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "EML_LobbyPlayerState.generated.h"

/**
 * 
 */
UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API AEML_LobbyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Player State")
	void SetReady(bool bReady);

	UFUNCTION(Server, Reliable)
	void ServerSetReady(bool bReady);
	
	UPROPERTY(BlueprintReadWrite, ReplicatedUsing=OnRep_bIsReady, Category = "Extreme Multiplayer Lobby|Player State")
	bool bIsReady = false;

	UFUNCTION()
	void OnRep_bIsReady();

	// This is a Native event which can be overridden in blueprints, this will be called when the player wants to use an emote
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Player State")
	void UseEmote(UAnimMontage* EmoteToPlay);

	UFUNCTION(Server, Reliable)
	void ServerUseEmote(UAnimMontage* EmoteToPlay);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastUseEmote(UAnimMontage* EmoteToPlay);
	
private:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

