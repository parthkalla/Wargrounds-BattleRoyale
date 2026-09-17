// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "OnlineSessionSettings.h"
#include "GameFramework/PlayerStart.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "EML_LobbyController.generated.h"

USTRUCT(BlueprintType)
struct FEML_ChatMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Lobby Controller")
	FString Sender;

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Lobby Controller")
	FString Message;
};

UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API AEML_LobbyController : public APlayerController
{
	GENERATED_BODY()

public:


	/********************* Session System *****************************/

	/**
	 * Select which online subsystem to use for multiplayer sessions.
	 * Only one can be active at a time - selecting one will automatically disable the other.
	 * If neither is selected, will use the default subsystem from DefaultEngine.ini
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Lobby Controller|Online Subsystem Selection", meta = (EditCondition = "!bUseEOS", DisplayName = "Use Steam"))
	bool bUseSteam = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Lobby Controller|Online Subsystem Selection", meta = (EditCondition = "!bUseSteam", DisplayName = "Use EOS"))
	bool bUseEOS = false;

	//Should the Session be advertised
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	bool bShouldAdvertise = true;

	//Should the Session use presence
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	bool bUsesPresence = true;

	//Number of public connections
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	int32 NumPublicConnections = 4;

	//Should invites be allowed
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	bool bAllowInvites = true;

	//Should the session be using voice
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	bool bUseLobbiesVoiceChatIfAvailable = false;

	//Allow join via presence
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	bool bAllowJoinViaPresence = true;

	//Should the session use lobbies if available (set to false for Steam, true for EOS)
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby Controller|Session")
	bool bUseLobbiesIfAvailable = true;

	// Send a text message to the lobby, this will handle the replication of the message to all clients, so which means you can call it on both the client and server
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void SendTextMessage(const FString& Message);

	// Server function to send a text message to the lobby
	UFUNCTION(Server, Reliable)
	void ServerSendTextMessage(const FString& Message);

	/********************* Ready System *****************************/

	// Check if everyone in the lobby is ready, this will return true if everyone is ready, false if not
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	bool IsEveryoneReadyInLobby();

	// Server function to set the ready state of the player
	UFUNCTION(Server, Reliable)
	void ServerSetReady(bool bReady);

	// Set the ready state of the player, this will handle the replication of the ready state to all clients, so which means you can call it on both the client and server
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void SetReady(bool bReady);

	// Check if the player is ready, this will be the local ready state of the player
	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	bool IsReady() const;

	/** Applies the provided display name to this controller's PlayerState. */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void ApplyPlayerDisplayName(const FString& InDisplayName);

	// Server RPC for pushing the platform display name to the authoritative player state
	UFUNCTION(Server, Reliable)
	void ServerSetPlayerDisplayName(const FString& InDisplayName);

	/********************* Host System *****************************/

	// This is a Native event which can be overridden in blueprints, this will be called when the player wants to host a lobby
	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void HostLobby();

	// This is a Native event which can be overridden in blueprints, this will be called when the host lobby failed to host
	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void OnHostLobbyFailed();

	// This is a Native event which can be overridden in blueprints, this will be called when the host lobby successfully hosted
	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void OnHostLobbySuccess();

	// This function will be called when the player is ready to host the lobby
	void ReadyToHostLobby();

	/********************* Variables *****************************/

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby Controller")
	void KickPlayerFromLobby(AEML_LobbyController* ControllerRef);

	UFUNCTION(Client, Reliable)
	void ClientKickPlayer();

	/********************* Matchmaking Travel System *****************************/
	
	/**
	 * Travel all players to the match when matchmaking completes.
	 * This should be called by the host when matchmaking finds/creates a GameSession.
	 * 
	 * @param SessionResult - The session result from matchmaking (can be empty if session was created)
	 * @param GameMapPath - The path to the game map to travel to (e.g., "/Game/Maps/BattleRoyaleMap")
	 * 
	 * Flow:
	 * 1. Host joins the GameSession (if found) or uses the created GameSession
	 * 2. Host gets the connect string from the GameSession
	 * 3. Host uses ServerTravel to move all players together to the game map
	 * 4. Lobby session (PartySession) remains active until travel completes
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby Controller|Matchmaking")
	void TravelToMatch(const FBlueprintSessionResult& SessionResult, const FString& GameMapPath);
	
	/**
	 * Server RPC to handle match travel for clients.
	 * Clients call this to join the GameSession and travel to the match.
	 */
	UFUNCTION(Server, Reliable)
	void ServerTravelToMatch(const FBlueprintSessionResult& SessionResult, const FString& GameMapPath);

	/** Get the selected online subsystem based on checkbox settings */
	const IOnlineSubsystem* GetSelectedOnlineSubsystem() const;
	
	/** Get the selected subsystem name (Steam, EOS, or empty for default) */
	FString GetSelectedSubsystemName() const;
 
 private:
	
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	void OnSessionUserInviteAccepted(bool bWasSuccesful, int32 ControllerId, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& InviteResult);
	
	// Helper function to execute join session logic from invite
	// SessionNameToUse should match what the host used (NAME_PartySession for lobbies, NAME_GameSession for game sessions)
	void ExecuteJoinSessionFromInvite(IOnlineSessionPtr SessionPtr, const FOnlineSessionSearchResult& InviteResult, FName SessionNameToUse);

	// Removed unused functions - now using simpler Ultimate Multiplayer Lobby pattern

	FDelegateHandle OnKickedSessionDestroyHandle;
	FDelegateHandle OnInviteAcceptedDestroyHandle; // Used in OnSessionUserInviteAccepted
	FDelegateHandle OnInviteAcceptedJoinHandle; // Used in OnSessionUserInviteAccepted for join callback
	FDelegateHandle OnMatchmakingJoinHandle; // Used in TravelToMatch for joining GameSession
	FDelegateHandle OnHostLobbyCreateHandle;
	FDelegateHandle OnSessionUserInviteAcceptedHandle;
	
	// Guard to prevent double processing of invites
	bool bProcessingInvite;
	
	// Helper function to perform the actual travel to match
	void TravelToMatchInternal(const FBlueprintSessionResult& SessionResult, const FString& GameMapPath);
	void PerformMatchTravel(IOnlineSessionPtr SessionPtr, const FString& GameMapPath);
	UPROPERTY()
	APlayerStart* PlayerStartToBeUsed;
	void ApplyPlayerDisplayNameInternal(const FString& InDisplayName);
	void ApplyPendingDisplayNameIfNeeded();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	FString PendingPlayerDisplayName;
	
	// Safe retry state for Steam session creation
	bool bPendingHostLobbyCreate = false;
	FOnlineSessionSettings PendingHostLobbySettings;
	FName PendingHostLobbySessionName = NAME_None; // Session name to use when creating/recreating lobby
	FDelegateHandle PendingHostLobbyDestroyHandle;
	
	void PerformHostLobbyCreateAfterDestroy(IOnlineSessionPtr SessionPtr);
	void HandleHostLobbyDestroyBeforeCreate(FName DestroyedSessionName, bool bWasSuccessful, IOnlineSessionPtr SessionPtr);
};

