// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FindSessionsCallbackProxy.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EML_Subsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEML_OnFindSessionsComplete, bool, bWasSuccess, const TArray<FBlueprintSessionResult>&, Sessions);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEML_OnCreateSessionComplete, bool, bWasSuccess, const FString&, SessionName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEML_OnJoinSessionComplete, bool, bWasSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEML_OnDestroySessionComplete, bool, bWasSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FEML_OnStartMatchmakingComplete, bool, bSessionCreated, bool, bSessionFound, FBlueprintSessionResult, SessionRef, FString, SessionName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEML_OnMatchmakingCanceled, bool, bWasCanceled);
UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API UEML_Subsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Online Functions")
	FEML_OnFindSessionsComplete OnFindSessionsComplete;

	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Online Functions")
	FEML_OnCreateSessionComplete OnCreateSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Online Functions")
	FEML_OnJoinSessionComplete OnJoinSessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Online Functions")
	FEML_OnDestroySessionComplete OnDestroySessionComplete;

	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Online Functions")
	FEML_OnStartMatchmakingComplete OnStartMatchmakingComplete;
	
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers")
	bool FindMultiplayerSessions(bool bUseLobbies, bool bUsePresence);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers")
	bool CreateSession(bool bUseLobbies, int32 NumberOfPrivateConnections, int32 NumberOfPublicConnections, bool bUsePresence, bool bAllowInvites, bool bUseVoiceChat);

	/**
	 * Join a session found via FindMultiplayerSessions.
	 * @param SessionResult The session result from OnFindSessionsComplete delegate
	 * @return true if join was initiated, false if failed
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers")
	bool JoinSession(const FBlueprintSessionResult& SessionResult);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers")
	bool DestroyMultiplayerSession(FString SessionName = "GameSession");

	/**
	 * Safe session destruction that prevents destroying sessions during active lobby or match.
	 * Only allows destruction when match has fully ended or returning to main menu.
	 * @param SessionName The session to destroy
	 * @param bForceDestroy If true, bypasses safety checks (use only when match has ended)
	 * @return true if destruction was allowed and started, false if blocked by safety checks
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers")
	static bool SafeDestroySession(UObject* WorldContextObject, FName SessionName, bool bForceDestroy = false);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (AutoCreateRefTerm = "Settings"))
	bool StartBasicGameMatchmaking(TMap<FString, FString> ExtraSettings, bool bUseLobbies, bool bUsePresence, int32 NumberOfPublicConnections = 4, int32 NumberOfPrivateConnections = 0, bool bUseVoiceChat = false, bool bAllowInvites = true, bool bShouldAdvertise = true);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (AutoCreateRefTerm = "Settings"))
	void CancelMatchmaking();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Helpers")
	int32 MaxRetries = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Helpers")
	int32 CurrentRetry = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Helpers")
	bool bIsMatchmakingCanceled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Helpers")
	bool bIsMatchmakingInProgress = false;

	/**
	 * Get the selected online subsystem name, or default if none selected.
	 * @return Subsystem name ("Steam", "EOS", or empty string for default)
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Subsystem Selection")
	FString GetSelectedSubsystemName() const;

	/**
	 * Get the selected online subsystem instance, or default if none selected.
	 * @return Online subsystem pointer, or null if not available
	 */
	const IOnlineSubsystem* GetSelectedOnlineSubsystem() const;

	/**
	 * Check if matchmaking is currently in progress (static helper for external systems)
	 * @param WorldContextObject World context to get the subsystem instance
	 * @return true if matchmaking is in progress, false otherwise
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static bool IsMatchmakingInProgress(UObject* WorldContextObject);

	/**
	 * CRITICAL: Central guard flag to prevent lobby session destruction.
	 * Default: false (lobby session destruction is BLOCKED)
	 * Set to true ONLY when:
	 *   - Match has fully ended
	 *   - Host explicitly returns to Main Menu
	 * This flag is checked by SafeDestroyLobbySession() to hard-block all destruction attempts.
	 */
	static bool bAllowLobbySessionDestroy;

	/**
	 * Safe wrapper for destroying lobby session (NAME_PartySession).
	 * HARD-BLOCKS all destruction attempts unless bAllowLobbySessionDestroy == true.
	 * Includes forensic logging of all destruction attempts.
	 * @return true if destruction was allowed and started, false if blocked
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Session Lifecycle")
	static bool SafeDestroyLobbySession(UObject* WorldContextObject);

	/**
	 * Enable lobby session destruction (call ONLY when match has ended or returning to main menu).
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Session Lifecycle")
	static void AllowLobbySessionDestroy(bool bAllow = true);

	/**
	 * Check if lobby session destruction is currently allowed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Session Lifecycle")
	static bool IsLobbySessionDestroyAllowed();

	/**
	 * Called when the subsystem is being destroyed.
	 * Cleans up all delegate handles to prevent callstack errors.
	 */
	virtual void Deinitialize() override;

private:
	FDelegateHandle DelegateHandleForFindSession;
	FDelegateHandle DelegateHandleForCreateSession;
	FDelegateHandle DelegateHandleForJoinSession;
	FDelegateHandle DelegateHandleForDestroySession;
	TMap<FString, FString> CopiedExtraSettings;
	TSharedPtr<FOnlineSessionSearch> SearchSettings;

	// Safe retry state for Steam session creation
	bool bPendingSessionCreate = false;
	FOnlineSessionSettings PendingSessionSettings;
	FName PendingSessionName = NAME_None;

	// Handlers for session operations
	void HandleFindSessionsComplete(bool bWasSuccessful);
	void HandleMatchmakingRetry(const IOnlineSessionPtr& SessionPtr);
	void CreateNewSession(const IOnlineSessionPtr& SessionPtr);
	void HandleCreateSessionComplete(FName CreatedSessionName, bool bWasSuccessful);
	void HandleDestroyBeforeCreateComplete(FName DestroyedSessionName, bool bWasSuccessful);
	void PerformCreateSessionAfterDestroy(const IOnlineSessionPtr& SessionPtr);

	// Session configuration settings
	bool bLobbiesEnabled;
	bool bPresenceEnabled;
	bool bShouldAdvertiseSession;
	int32 MaxPublicConnections;
	int32 MaxPrivateConnections;
	bool bVoiceChatEnabled;
	bool bAllowInvitesEnabled;

	void Func_OnSessionUserInviteAccepted(bool bArg, int I, TSharedPtr<const FUniqueNetId> UniqueNetId, const FOnlineSessionSearchResult& OnlineSessionSearchResult);

	/** Helper function to get join result enum as string for logging */
	static FString GetJoinResultString(EOnJoinSessionCompleteResult::Type Result);
	
	/** Internal helper function for Steam join (after session destruction) */
	void PerformSteamJoinSession(IOnlineSessionPtr SessionPtr, const FBlueprintSessionResult& SessionResult, FName SessionNameToJoin, const FString& SubsystemName);

};

