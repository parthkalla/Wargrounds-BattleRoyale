// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "EML_LobbyPlayerState.h"
#include "ExtremeMultiplayerLobby.h"

// Log category is declared in ExtremeMultiplayerLobby.h and defined in ExtremeMultiplayerLobby.cpp

#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

void AEML_LobbyPlayerState::SetReady(bool bReady)
{
	if(HasAuthority())
	{
		bIsReady = bReady;
	}
	else
	{
		ServerSetReady(bReady);
	}
}

void AEML_LobbyPlayerState::ServerSetReady_Implementation(bool bReady)
{
	bIsReady = bReady;
}

void AEML_LobbyPlayerState::OnRep_bIsReady()
{
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Player %s is ready: %s"), *GetPlayerName(), bIsReady ? TEXT("true") : TEXT("false"));
}

void AEML_LobbyPlayerState::UseEmote(UAnimMontage* EmoteToPlay)
{
	if(!EmoteToPlay)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("No Emote To Play Set"));
		return;
	}
	
	if(HasAuthority())
	{
		MulticastUseEmote(EmoteToPlay);
	}
	else
	{
		ServerUseEmote(EmoteToPlay);
	}
}

void AEML_LobbyPlayerState::ServerUseEmote_Implementation(UAnimMontage* EmoteToPlay)
{
	MulticastUseEmote(EmoteToPlay);
}

void AEML_LobbyPlayerState::MulticastUseEmote_Implementation(UAnimMontage* EmoteToPlay)
{
	if(GetPawn())
	{
		if(ACharacter* Character = Cast<ACharacter>(GetPawn()))
		{
			Character->PlayAnimMontage(EmoteToPlay);
		}
	}
}

void AEML_LobbyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEML_LobbyPlayerState, bIsReady);
}

