// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "EML_Subsystem.h"
#include "ExtremeMultiplayerLobby.h"

// Log category is declared in ExtremeMultiplayerLobby.h and defined in ExtremeMultiplayerLobby.cpp

#include "FindSessionsCallbackProxy.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineSessionDelegates.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Online/OnlineSessionNames.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "EML_OnlineFunctions.h"
#include "EML_LobbyController.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

// CRITICAL: Central guard flag - defaults to false (BLOCKED)
// Set to true ONLY when match has ended or host returns to main menu
bool UEML_Subsystem::bAllowLobbySessionDestroy = false;

FString UEML_Subsystem::GetSelectedSubsystemName() const
{
	// Get the subsystem selection from the first LobbyController found
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (AEML_LobbyController* LobbyController = Cast<AEML_LobbyController>(PC))
			{
				if (LobbyController->bUseSteam)
				{
					return TEXT("Steam");
				}
				else if (LobbyController->bUseEOS)
				{
					return TEXT("EOS");
				}
			}
		}
	}
	// Return empty string to use default subsystem
	return TEXT("");
}

const IOnlineSubsystem* UEML_Subsystem::GetSelectedOnlineSubsystem() const
{
	// Get the subsystem selection from the first LobbyController found
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (AEML_LobbyController* LobbyController = Cast<AEML_LobbyController>(PC))
			{
				// Use the controller's method which handles Steam/EOS properly
				return LobbyController->GetSelectedOnlineSubsystem();
			}
		}
	}
	// Fallback to default subsystem if no controller found
	return Online::GetSubsystem(GetWorld());
}

bool UEML_Subsystem::FindMultiplayerSessions(bool bUseLobbies, bool bUsePresence)
{
	if (const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
	{
		if (const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			TSharedRef<FOnlineSessionSearch> LocalSearchSettings = MakeShared<FOnlineSessionSearch, ESPMode::ThreadSafe>();
			// Use weak pointer for safety
			TWeakObjectPtr<UEML_Subsystem> WeakThis(this);
			DelegateHandleForFindSession = SessionPtr->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateLambda(
			   [WeakThis, LocalSearchSettings, SessionPtr, bUseLobbies, bUsePresence](bool bWasSuccessful)
			   {
			   		// Check if subsystem is still valid
					if (!WeakThis.IsValid())
					{
						UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("FindMultiplayerSessions callback fired after subsystem destruction - ignoring"));
						return;
					}
					
					if (UEML_Subsystem* EMLSubsystem = WeakThis.Get())
					{
						EMLSubsystem->DelegateHandleForFindSession.Reset();
					}
				   if (bWasSuccessful)
				   {
					   TArray<FBlueprintSessionResult> SessionResults;
					   int32 TotalFound = LocalSearchSettings->SearchResults.Num();
					   
					   UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("FindMultiplayerSessions - Search completed successfully"));
					   UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("FindMultiplayerSessions - Total sessions found: %d (before processing)"), TotalFound);
					   
					   // Log details about each found session
					   for(int32 i = 0; i < TotalFound; i++)
					   {
						   const FOnlineSessionSearchResult& Session = LocalSearchSettings->SearchResults[i];
						   if (Session.IsValid())
						   {
							   FBlueprintSessionResult NewSession;
							   NewSession.OnlineResult = Session;
							   SessionResults.Add(NewSession);
							   
							   // Get session ID for logging
							   FString SessionIdStr = TEXT("INVALID");
							   if (Session.Session.SessionInfo.IsValid())
							   {
								   SessionIdStr = Session.Session.SessionInfo->GetSessionId().ToString();
							   }
							   
							   // Log session details for debugging
							   UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("========== FOUND SESSION %d =========="), i + 1);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Session ID: %s"), *SessionIdStr);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Ping: %d ms"), Session.PingInMs);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Open Public Connections: %d"), Session.Session.NumOpenPublicConnections);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Open Private Connections: %d"), Session.Session.NumOpenPrivateConnections);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: bUsesPresence: %d"), Session.Session.SessionSettings.bUsesPresence ? 1 : 0);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: bUseLobbiesIfAvailable: %d"), Session.Session.SessionSettings.bUseLobbiesIfAvailable ? 1 : 0);
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: bShouldAdvertise: %d"), Session.Session.SessionSettings.bShouldAdvertise ? 1 : 0);
							   
							   // Check if this matches any local session
							   bool bMatchesLocalSession = false;
							   FNamedOnlineSession* LocalPartySession = SessionPtr->GetNamedSession(NAME_PartySession);
							   FNamedOnlineSession* LocalGameSession = SessionPtr->GetNamedSession(NAME_GameSession);
							   
							   if (LocalPartySession && LocalPartySession->SessionInfo.IsValid())
							   {
								   FString LocalPartyId = LocalPartySession->SessionInfo->GetSessionId().ToString();
								   if (LocalPartyId == SessionIdStr)
								   {
									   bMatchesLocalSession = true;
									   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: *** This session matches your local PartySession! ***"));
								   }
							   }
							   
							   if (LocalGameSession && LocalGameSession->SessionInfo.IsValid())
							   {
								   FString LocalGameId = LocalGameSession->SessionInfo->GetSessionId().ToString();
								   if (LocalGameId == SessionIdStr)
								   {
									   bMatchesLocalSession = true;
									   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: *** This session matches your local GameSession! ***"));
								   }
							   }
							   
							   if (!bMatchesLocalSession)
							   {
								   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: *** This is a REMOTE session - you can join it! ***"));
								   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: *** IMPORTANT: Call JoinSession() from Blueprint with this session result! ***"));
							   }
							   
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: =========================================="));
						   }
						   else
						   {
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Session %d is invalid, skipping"), i + 1);
						   }
					   }
					   
					   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: FindMultiplayerSessions - Processed %d valid sessions (after filtering)"), SessionResults.Num());
					   
					   if (SessionResults.Num() > 0)
					   {
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: =========================================="));
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: SESSIONS FOUND! OnFindSessionsComplete will broadcast with %d session(s)."), SessionResults.Num());
						   
						   // AUTOMATIC JOIN: Find the first remote session (not our own) and join it
						   bool bFoundRemoteSession = false;
						   for (int32 i = 0; i < SessionResults.Num(); i++)
						   {
							   const FBlueprintSessionResult& SessionResult = SessionResults[i];
							   if (!SessionResult.OnlineResult.IsValid())
							   {
								   continue;
							   }
							   
							   // Get session ID
							   FString SessionIdStr = TEXT("INVALID");
							   if (SessionResult.OnlineResult.Session.SessionInfo.IsValid())
							   {
								   SessionIdStr = SessionResult.OnlineResult.Session.SessionInfo->GetSessionId().ToString();
							   }
							   
							   // Check if this is our own session
							   bool bIsOurSession = false;
							   FNamedOnlineSession* LocalPartySession = SessionPtr->GetNamedSession(NAME_PartySession);
							   FNamedOnlineSession* LocalGameSession = SessionPtr->GetNamedSession(NAME_GameSession);
							   
							   if (LocalPartySession && LocalPartySession->SessionInfo.IsValid())
							   {
								   FString LocalPartyId = LocalPartySession->SessionInfo->GetSessionId().ToString();
								   if (LocalPartyId == SessionIdStr)
								   {
									   bIsOurSession = true;
								   }
							   }
							   
							   if (LocalGameSession && LocalGameSession->SessionInfo.IsValid())
							   {
								   FString LocalGameId = LocalGameSession->SessionInfo->GetSessionId().ToString();
								   if (LocalGameId == SessionIdStr)
								   {
									   bIsOurSession = true;
								   }
							   }
							   
							   // If this is a remote session (not ours), join it automatically
							   if (!bIsOurSession)
							   {
								   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: *** AUTOMATIC JOIN: Found remote session %d, joining automatically... ***"), i + 1);
								   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Session ID: %s"), *SessionIdStr);
								   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Open connections: Public=%d, Private=%d"), 
									   SessionResult.OnlineResult.Session.NumOpenPublicConnections,
									   SessionResult.OnlineResult.Session.NumOpenPrivateConnections);
								   
								   // Call JoinSession automatically
								   if (WeakThis.IsValid())
								   {
									   if (UEML_Subsystem* EMLSubsystem = WeakThis.Get())
									   {
										   bool bJoinStarted = EMLSubsystem->JoinSession(SessionResult);
										   if (bJoinStarted)
										   {
											   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: *** Automatic join initiated successfully! ***"));
											   }
										   else
										   {
											   UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: *** Automatic join FAILED to start! ***"));
										   }
									   }
								   }
								   
								   bFoundRemoteSession = true;
								   break; // Only join the first remote session
							   }
						   }
						   
						   if (!bFoundRemoteSession)
						   {
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: All found sessions are your own sessions. No remote sessions to join."));
						   }
						   
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: =========================================="));
					   }
					   
					   if (SessionResults.Num() == 0)
					   {
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: FindMultiplayerSessions - No valid sessions found. Possible reasons:"));
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("  1. No sessions have been created yet (create a session first)"));
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("  2. Sessions were filtered by build ID (normal - filters out other games using App ID 480)"));
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("  3. Search parameters don't match session type (Lobbies: %d, Presence: %d)"), bUseLobbies ? 1 : 0, bUsePresence ? 1 : 0);
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("  4. For Steam P2P, ensure bUseLobbies=true when creating and searching"));
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("  5. Ensure both players are logged into Steam and Steam client is running"));
						   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("  6. Verify your Steam App ID in DefaultEngine.ini and steam_appid.txt matches your game"));
						   
						   // Check if we have any local sessions
						   FNamedOnlineSession* LocalGameSession = SessionPtr->GetNamedSession(NAME_GameSession);
						   FNamedOnlineSession* LocalPartySession = SessionPtr->GetNamedSession(NAME_PartySession);
						   if (LocalGameSession || LocalPartySession)
						   {
							   UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Local sessions exist: GameSession=%d, PartySession=%d"), 
								   LocalGameSession ? 1 : 0, LocalPartySession ? 1 : 0);
							   if (LocalGameSession)
							   {
								   UE_LOG(LogExtremeMultiplayer, Log, TEXT("  - Local GameSession: bUsesPresence=%d, bUseLobbiesIfAvailable=%d, bShouldAdvertise=%d"),
									   LocalGameSession->SessionSettings.bUsesPresence ? 1 : 0,
									   LocalGameSession->SessionSettings.bUseLobbiesIfAvailable ? 1 : 0,
									   LocalGameSession->SessionSettings.bShouldAdvertise ? 1 : 0);
							   }
							   if (LocalPartySession)
							   {
								   UE_LOG(LogExtremeMultiplayer, Log, TEXT("  - Local PartySession: bUsesPresence=%d, bUseLobbiesIfAvailable=%d, bShouldAdvertise=%d"),
									   LocalPartySession->SessionSettings.bUsesPresence ? 1 : 0,
									   LocalPartySession->SessionSettings.bUseLobbiesIfAvailable ? 1 : 0,
									   LocalPartySession->SessionSettings.bShouldAdvertise ? 1 : 0);
							   }
						   }
						   else
						   {
							   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: No local sessions found - you may need to create a session first"));
						   }
					   }
					   
					   // Broadcast the results (Blueprint can still use this for UI updates)
					   if (WeakThis.IsValid())
					   {
						   if (UEML_Subsystem* EMLSubsystem = WeakThis.Get())
						   {
							   EMLSubsystem->OnFindSessionsComplete.Broadcast(true, SessionResults);
						   }
					   }
				   }
				   else
				   {
					   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: FindMultiplayerSessions - Search failed"));
					   UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Check that Steam is running and you're logged in"));
					   if (WeakThis.IsValid())
					   {
						   if (UEML_Subsystem* EMLSubsystem = WeakThis.Get())
						   {
							   EMLSubsystem->OnFindSessionsComplete.Broadcast(false, TArray<FBlueprintSessionResult>());
						   }
					   }
				   }
			   }));
			
			// Get subsystem name to check if we're using Steam
			FString SubsystemName = SubsystemRef->GetSubsystemName().ToString();
			bool bIsSteam = SubsystemName == TEXT("Steam");
			
			// Clear existing search params (important for Steam)
			LocalSearchSettings->QuerySettings.SearchParams.Empty();
			LocalSearchSettings->bIsLanQuery = false;
			LocalSearchSettings->MaxSearchResults = 100;
			LocalSearchSettings->TimeoutInSeconds = 20.0f; // Set timeout for Steam searches
			
			// CRITICAL FIX: Auto-detect Steam lobby requirements
			// If we have a local PartySession with lobby flags, use those for search
			// This ensures we find sessions even if Blueprint calls with wrong parameters
			bool bAutoDetectLobbies = false;
			
			if (bIsSteam)
			{
				FNamedOnlineSession* LocalPartySession = SessionPtr->GetNamedSession(NAME_PartySession);
				if (LocalPartySession)
				{
					// Auto-detect from existing PartySession
					bAutoDetectLobbies = LocalPartySession->SessionSettings.bUseLobbiesIfAvailable;
					UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Auto-detected from PartySession: bUseLobbiesIfAvailable=%d"), 
						bAutoDetectLobbies ? 1 : 0);
				}
				
				// Use auto-detected value OR provided value (whichever is true)
				bool bFinalUseLobbies = bUseLobbies || bAutoDetectLobbies;
				
				// CRITICAL: For Steam lobbies, ONLY set SEARCH_LOBBIES
				// Steam does NOT support SEARCH_PRESENCE as a search parameter
				// Lobby discovery relies on bUseLobbiesIfAvailable flag from session creation
				if (bFinalUseLobbies)
				{
					// Set only SEARCH_LOBBIES for Steam lobby discovery
					LocalSearchSettings->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
					UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Steam: Setting SEARCH_LOBBIES=true for lobby discovery (bUseLobbies=%d, AutoDetect=%d)"), 
						bUseLobbies ? 1 : 0, bAutoDetectLobbies ? 1 : 0);
				}
				else
				{
					// CRITICAL: Even if bUseLobbies is false, if we're on Steam and have a PartySession, we MUST search for lobbies
					// This fixes the case where Blueprint calls with wrong parameters
					if (LocalPartySession && LocalPartySession->SessionSettings.bUseLobbiesIfAvailable)
					{
						LocalSearchSettings->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: FindMultiplayerSessions - CRITICAL FIX: Blueprint called with bUseLobbies=false, but PartySession exists with lobbies enabled. Auto-correcting to SEARCH_LOBBIES=true."));
					}
				}
			}
			else
			{
				// Non-Steam subsystems (EOS, etc.)
				if(bUseLobbies)
				{
					LocalSearchSettings->QuerySettings.Set(SEARCH_LOBBIES, bUseLobbies, EOnlineComparisonOp::Equals);
				}
				if(bUsePresence)
				{
					// UE 5.5+: Use string literal for other subsystems (EOS, etc.)
					LocalSearchSettings->QuerySettings.Set(FName("PRESENCESEARCH"), bUsePresence, EOnlineComparisonOp::Equals);
					UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Using PRESENCESEARCH for %s"), *SubsystemName);
				}
			}
			
			// For Steam, ensure we're searching for advertised sessions
			if (bIsSteam)
			{
				// Steam requires sessions to be advertised to be found
				// This is handled by bShouldAdvertise in CreateSession, but we log it here for debugging
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Searching Steam sessions (Lobbies: %d, Presence: %d)"), bUseLobbies ? 1 : 0, bUsePresence ? 1 : 0);
				
				// Steam P2P games typically use presence-based sessions
				// If searching without presence, you may not find sessions created with presence enabled
				if (!bUsePresence && !bUseLobbies)
				{
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: FindMultiplayerSessions - Searching without Presence or Lobbies. For Steam P2P, consider enabling Presence (bUsePresence=true)"));
				}
				
				// Note: Steam will filter out sessions from other games based on build ID
				// This is normal behavior - you'll only find sessions from the same game build
				// The "incompatible build" warnings in logs are expected when searching (filters other games)
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Note: Steam filters sessions by build ID (only same-game sessions will appear)"));
				
				// Log search parameters for debugging
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Search parameters: bIsLanQuery=%d, MaxSearchResults=%d, TimeoutInSeconds=%.1f"), 
					LocalSearchSettings->bIsLanQuery ? 1 : 0, 
					LocalSearchSettings->MaxSearchResults, 
					LocalSearchSettings->TimeoutInSeconds);
				
				// Log all search query settings - CRITICAL for debugging
				FString QuerySettingsStr;
				int32 ParamCount = 0;
				for (const auto& Param : LocalSearchSettings->QuerySettings.SearchParams)
				{
					QuerySettingsStr += FString::Printf(TEXT("  [%d] %s: %s\n"), ParamCount++, *Param.Key.ToString(), *Param.Value.ToString());
				}
				if (QuerySettingsStr.IsEmpty())
				{
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: FindMultiplayerSessions - CRITICAL ERROR: No search parameters set! Steam will return 0 results."));
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: This means SEARCH_LOBBIES and/or SEARCH_PRESENCE were not set correctly."));
				}
				else
				{
					UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Search query settings (%d parameters):\n%s"), ParamCount, *QuerySettingsStr);
				}
			}
			
			// Actually perform the search
			bool bSearchStarted = SessionPtr->FindSessions(0, LocalSearchSettings);
			if (!bSearchStarted)
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: FindMultiplayerSessions - Failed to start search! Check that Steam is running and you're logged in."));
				OnFindSessionsComplete.Broadcast(false, TArray<FBlueprintSessionResult>());
				return false;
			}
			UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: FindMultiplayerSessions - Search started successfully"));
			return true;
		}
	}
	return false;
}

bool UEML_Subsystem::CreateSession(bool bUseLobbies, int32 NumberOfPrivateConnections, int32 NumberOfPublicConnections,
	bool bUsePresence, bool bAllowInvites, bool bUseVoiceChat)
{
	if(const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
	{
		if(const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			FOnlineSessionSettings SessionSettings;
			SessionSettings.bUsesPresence = bUsePresence;
			SessionSettings.bAllowInvites = bAllowInvites;
			SessionSettings.bAllowJoinInProgress = true;
			SessionSettings.bIsDedicated = false;
			SessionSettings.bIsLANMatch = false;
			SessionSettings.bShouldAdvertise = true;
			SessionSettings.NumPublicConnections = NumberOfPublicConnections;
			SessionSettings.NumPrivateConnections = NumberOfPrivateConnections;
			SessionSettings.bUseLobbiesVoiceChatIfAvailable = bUseVoiceChat;
			SessionSettings.bUseLobbiesIfAvailable = bUseLobbies;
			
			// Determine session name based on subsystem and lobby settings
			FString SubsystemName = SubsystemRef->GetSubsystemName().ToString();
			FName SessionNameToCreate = NAME_GameSession;
			
			// For Steam: use NAME_PartySession when bUseLobbiesIfAvailable = true, otherwise NAME_GameSession
			// For EOS and other subsystems: always use NAME_GameSession (untouched)
			if (SubsystemName == TEXT("Steam"))
			{
				if (bUseLobbies)
				{
					SessionNameToCreate = NAME_PartySession;
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateSession - Steam with lobbies, using NAME_PartySession"));
				}
				else
				{
					SessionNameToCreate = NAME_GameSession;
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateSession - Steam without lobbies, using NAME_GameSession"));
				}
			}
			else
			{
				// EOS and other subsystems: use NAME_GameSession (untouched)
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateSession - %s subsystem, using NAME_GameSession"), *SubsystemName);
			}
			
			DelegateHandleForCreateSession = SessionPtr->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateLambda(
				[this, SessionPtr](FName SessionName, bool bWasSuccessful)
				{
					DelegateHandleForCreateSession.Reset();
					if(bWasSuccessful)
					{
						OnCreateSessionComplete.Broadcast(true, SessionName.ToString());
					}
					else
					{
						OnCreateSessionComplete.Broadcast(false, "");
					}
				}));
			return SessionPtr->CreateSession(0, SessionNameToCreate, SessionSettings);
		}
	}
	return false;
}

bool UEML_Subsystem::JoinSession(const FBlueprintSessionResult& SessionResult)
{
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession called - Starting join process"));
	
	if (!SessionResult.OnlineResult.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: JoinSession - Invalid session result provided"));
		OnJoinSessionComplete.Broadcast(false);
		return false;
	}

	// CRITICAL: Validate session info before proceeding
	if (!SessionResult.OnlineResult.Session.SessionInfo.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: JoinSession - Session has invalid SessionInfo. Cannot join."));
		OnJoinSessionComplete.Broadcast(false);
		return false;
	}

	// Log session details for debugging
	FString SessionIdStr = TEXT("INVALID");
	if (SessionResult.OnlineResult.Session.SessionInfo.IsValid())
	{
		SessionIdStr = SessionResult.OnlineResult.Session.SessionInfo->GetSessionId().ToString();
	}
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - Session ID: %s"), *SessionIdStr);
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - bUseLobbiesIfAvailable: %d, bUsesPresence: %d"), 
		SessionResult.OnlineResult.Session.SessionSettings.bUseLobbiesIfAvailable ? 1 : 0,
		SessionResult.OnlineResult.Session.SessionSettings.bUsesPresence ? 1 : 0);
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - Open connections: Public=%d, Private=%d"), 
		SessionResult.OnlineResult.Session.NumOpenPublicConnections,
		SessionResult.OnlineResult.Session.NumOpenPrivateConnections);

	if (const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
	{
		if (const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			// Determine session name based on subsystem and session type
			FString SubsystemName = SubsystemRef->GetSubsystemName().ToString();
			FName SessionNameToJoin = NAME_GameSession;
			
			// For Steam, check if this is a lobby session
			if (SubsystemName == TEXT("Steam"))
			{
				// Steam P2P typically uses PartySession for lobbies
				// Check if the session has lobby flags set
				if (SessionResult.OnlineResult.Session.SessionSettings.bUseLobbiesIfAvailable)
				{
					SessionNameToJoin = NAME_PartySession;
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - Steam lobby session detected, using NAME_PartySession"));
				}
				else
				{
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - Steam non-lobby session, using NAME_GameSession"));
				}
			}
			else
			{
				// For other subsystems, use GameSession by default
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - Using NAME_GameSession for subsystem: %s"), *SubsystemName);
			}

			// CRITICAL: For Steam, check if we're already in a session/lobby and destroy it first
			// Steam does NOT allow being in multiple lobbies/sessions at once
			if (SubsystemName == TEXT("Steam"))
			{
				// Check for existing PartySession
				FNamedOnlineSession* ExistingPartySession = SessionPtr->GetNamedSession(NAME_PartySession);
				// Check for existing GameSession
				FNamedOnlineSession* ExistingGameSession = SessionPtr->GetNamedSession(NAME_GameSession);
				
				if (ExistingPartySession || ExistingGameSession)
				{
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Existing session/lobby found. Destroying before join..."));
					
					// Store the session result for after destroy completes
					FBlueprintSessionResult StoredSessionResult = SessionResult;
					FName StoredSessionNameToJoin = SessionNameToJoin;
					
					// Set up destroy completion delegate
					TWeakObjectPtr<UEML_Subsystem> WeakThis(this);
					FOnDestroySessionCompleteDelegate DestroyDelegate = FOnDestroySessionCompleteDelegate::CreateLambda(
						[WeakThis, SessionPtr, StoredSessionResult, StoredSessionNameToJoin, SubsystemName](FName DestroyedSessionName, bool bWasSuccessful)
						{
							if (!WeakThis.IsValid())
							{
								UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Destroy callback fired after subsystem destruction - ignoring"));
								return;
							}
							
							if (bWasSuccessful)
							{
								UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Session '%s' destroyed successfully. Proceeding with join..."), *DestroyedSessionName.ToString());
								
								// Now proceed with join - NO TRAVEL LOGIC FOR STEAM
								WeakThis->PerformSteamJoinSession(SessionPtr, StoredSessionResult, StoredSessionNameToJoin, SubsystemName);
							}
							else
							{
								UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - Failed to destroy session '%s'. Cannot join new session."), *DestroyedSessionName.ToString());
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(false);
								}
							}
						});
					
					FDelegateHandle DestroyHandle = SessionPtr->AddOnDestroySessionCompleteDelegate_Handle(DestroyDelegate);
					
					// Destroy PartySession first if it exists
					if (ExistingPartySession)
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Destroying existing PartySession..."));
						if (!SessionPtr->DestroySession(NAME_PartySession))
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - Failed to start destroying PartySession"));
							SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
							OnJoinSessionComplete.Broadcast(false);
							return false;
						}
						return true; // Wait for destroy callback
					}
					// Otherwise destroy GameSession
					else if (ExistingGameSession)
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Destroying existing GameSession..."));
						if (!SessionPtr->DestroySession(NAME_GameSession))
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - Failed to start destroying GameSession"));
							SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
							OnJoinSessionComplete.Broadcast(false);
							return false;
						}
						return true; // Wait for destroy callback
					}
				}
			}

			// Set up join completion delegate - separate paths for Steam vs EOS
			TWeakObjectPtr<UEML_Subsystem> WeakThis(this);
			if (SubsystemName == TEXT("Steam"))
			{
				// Steam join delegate - NO TRAVEL LOGIC
				DelegateHandleForJoinSession = SessionPtr->AddOnJoinSessionCompleteDelegate_Handle(
					FOnJoinSessionCompleteDelegate::CreateLambda([WeakThis, SessionPtr, SubsystemName](FName JoinedSessionName, EOnJoinSessionCompleteResult::Type Result)
					{
						// Check if subsystem is still valid
						if (!WeakThis.IsValid())
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession callback fired after subsystem destruction - ignoring"));
							return;
						}

						UEML_Subsystem* This = WeakThis.Get();
						if (This)
						{
							This->DelegateHandleForJoinSession.Reset();
						}
						
			// Log exact error code with enum name
			FString ResultString = UEML_Subsystem::GetJoinResultString(Result);
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession completed - SessionName: %s, Result: %s (%d), Subsystem: %s"), 
							*JoinedSessionName.ToString(), *ResultString, (int32)Result, *SubsystemName);

						if (Result == EOnJoinSessionCompleteResult::Success)
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession SUCCESS. Getting connect string for travel..."));
							
							// CRITICAL: For Steam P2P, we need to get the connect string and travel to it
							// Steam handles the P2P connection, but client must travel to sync with server's world
							FString ConnectString;
							if (SessionPtr->GetResolvedConnectString(JoinedSessionName, ConnectString))
							{
								if (!ConnectString.IsEmpty())
								{
									UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - ConnectString resolved: %s"), *ConnectString);
									
									UWorld* World = WeakThis->GetWorld();
									if (World)
									{
										APlayerController* PC = World->GetFirstPlayerController();
										if (PC)
										{
											// For Steam P2P, connect string format is typically: "steam.<SteamID>:<Port>"
											// Use ClientTravel to sync client to server's world
											UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Traveling to: %s"), *ConnectString);
											PC->ClientTravel(ConnectString, ETravelType::TRAVEL_Absolute);
											if (WeakThis.IsValid())
											{
												WeakThis->OnJoinSessionComplete.Broadcast(true);
											}
										}
										else
										{
											UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - No PlayerController found - cannot travel"));
											if (WeakThis.IsValid())
											{
												WeakThis->OnJoinSessionComplete.Broadcast(false);
											}
										}
									}
									else
									{
										UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - World is null - cannot travel"));
										if (WeakThis.IsValid())
										{
											WeakThis->OnJoinSessionComplete.Broadcast(false);
										}
									}
								}
								else
								{
									UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - ConnectString is empty - cannot travel"));
									if (WeakThis.IsValid())
									{
										WeakThis->OnJoinSessionComplete.Broadcast(false);
									}
								}
							}
							else
							{
								UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - Failed to get connect string for session %s"), *JoinedSessionName.ToString());
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(false);
								}
							}
						}
						else
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - JoinSession FAILED - Result: %s (%d), Subsystem: %s"), 
								*ResultString, (int32)Result, *SubsystemName);
							if (WeakThis.IsValid())
							{
								WeakThis->OnJoinSessionComplete.Broadcast(false);
							}
						}
					}));
			}
			else
			{
				// EOS/Other subsystems join delegate - WITH TRAVEL LOGIC
				DelegateHandleForJoinSession = SessionPtr->AddOnJoinSessionCompleteDelegate_Handle(
					FOnJoinSessionCompleteDelegate::CreateLambda([WeakThis, SessionPtr, SessionNameToJoin, SubsystemName](FName JoinedSessionName, EOnJoinSessionCompleteResult::Type Result)
					{
						// Check if subsystem is still valid
						if (!WeakThis.IsValid())
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS - JoinSession callback fired after subsystem destruction - ignoring"));
							return;
						}

						UEML_Subsystem* This = WeakThis.Get();
						if (This)
						{
							This->DelegateHandleForJoinSession.Reset();
						}
						
			// Log exact error code with enum name
			FString ResultString = UEML_Subsystem::GetJoinResultString(Result);
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS - JoinSession completed - SessionName: %s, Result: %s (%d), Subsystem: %s"), 
							*JoinedSessionName.ToString(), *ResultString, (int32)Result, *SubsystemName);

						if (Result == EOnJoinSessionCompleteResult::Success)
						{
							// Double-check validity before accessing
							if (!WeakThis.IsValid())
							{
								UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS - JoinSession succeeded but subsystem destroyed - cannot complete join"));
								return;
							}

							UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: EOS - JoinSession SUCCESS - Getting connect string and traveling"));

							// Verify session exists
							FNamedOnlineSession* JoinedSession = SessionPtr->GetNamedSession(JoinedSessionName);
							if (!JoinedSession)
							{
								UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - JoinSession succeeded but session '%s' not found in GetNamedSession"), 
									*JoinedSessionName.ToString());
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(false);
								}
								return;
							}

							if (!JoinedSession->SessionInfo.IsValid())
							{
								UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - Session '%s' has invalid SessionInfo"), *JoinedSessionName.ToString());
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(false);
								}
								return;
							}

							// Get connect string and travel (EOS only)
							FString ConnectString;
							if (SessionPtr->GetResolvedConnectString(JoinedSessionName, ConnectString))
							{
								UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: EOS - ConnectString resolved: %s"), *ConnectString);

								if (ConnectString.IsEmpty())
								{
									UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - ConnectString is empty - cannot travel"));
									if (WeakThis.IsValid())
									{
										WeakThis->OnJoinSessionComplete.Broadcast(false);
									}
									return;
								}

								// Check validity again before accessing world
								if (!WeakThis.IsValid())
								{
									UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS - Subsystem destroyed before travel - cannot complete join"));
									return;
								}

								// Travel to the session (EOS only)
								UWorld* World = WeakThis->GetWorld();
								if (World)
								{
									APlayerController* PC = World->GetFirstPlayerController();
									if (PC)
									{
										// EOS P2P connect string - format: EOS:ProductUserId:SocketName:Channel
										// Remove any accidentally appended map paths
										FString CleanConnectString = ConnectString;
										int32 MapPathIndex = CleanConnectString.Find(TEXT("/Game/"), ESearchCase::CaseSensitive);
										if (MapPathIndex == INDEX_NONE)
										{
											// Also check for other common map path patterns
											MapPathIndex = CleanConnectString.Find(TEXT("/"), ESearchCase::CaseSensitive);
										}
										if (MapPathIndex != INDEX_NONE)
										{
											CleanConnectString = CleanConnectString.Left(MapPathIndex);
											UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS - Removed map path from connect string, using: %s"), *CleanConnectString);
										}
										
										UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS - P2P connect string (cleaned): %s"), *CleanConnectString);
										UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: EOS - Traveling to: %s"), *CleanConnectString);
										// Use TRAVEL_Absolute to prevent map path appending
										PC->ClientTravel(CleanConnectString, ETravelType::TRAVEL_Absolute);
										if (WeakThis.IsValid())
										{
											WeakThis->OnJoinSessionComplete.Broadcast(true);
										}
									}
									else
									{
										UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - No PlayerController found - cannot travel"));
										if (WeakThis.IsValid())
										{
											WeakThis->OnJoinSessionComplete.Broadcast(false);
										}
									}
								}
								else
								{
									UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - World is null - cannot travel"));
									if (WeakThis.IsValid())
									{
										WeakThis->OnJoinSessionComplete.Broadcast(false);
									}
								}
							}
							else
							{
								UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - Failed to get connect string for session %s"), *JoinedSessionName.ToString());
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(false);
								}
							}
						}
						else
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: EOS - JoinSession FAILED - Result: %s (%d), Subsystem: %s"), 
								*ResultString, (int32)Result, *SubsystemName);
							if (WeakThis.IsValid())
							{
								WeakThis->OnJoinSessionComplete.Broadcast(false);
							}
						}
					}));
			}

			// Actually join the session - MUST be called AFTER delegate is set up
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession - Calling SessionPtr->JoinSession with SessionName: %s"), *SessionNameToJoin.ToString());
			bool bJoinStarted = SessionPtr->JoinSession(0, SessionNameToJoin, SessionResult.OnlineResult);
			if (!bJoinStarted)
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: JoinSession failed to start - JoinSession returned false"));
				SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(DelegateHandleForJoinSession);
				DelegateHandleForJoinSession.Reset();
				OnJoinSessionComplete.Broadcast(false);
				return false;
			}

			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: JoinSession started successfully for session: %s"), *SessionNameToJoin.ToString());
			return true;
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Session interface is null"));
			OnJoinSessionComplete.Broadcast(false);
		}
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Online subsystem is null"));
		OnJoinSessionComplete.Broadcast(false);
	}

	return false;
}

bool UEML_Subsystem::DestroyMultiplayerSession(FString SessionName)
{
	// UML BEHAVIOR: Default to NAME_GameSession (match sessions), NOT NAME_PartySession (lobby sessions)
	// This matches UML's stable behavior - lobby sessions are never destroyed via this function
	FName SessionNameToDestroy = SessionName.IsEmpty() ? NAME_GameSession : FName(*SessionName);
	
	// UML BEHAVIOR: Log what we're destroying for comparison
	if (SessionNameToDestroy == NAME_PartySession)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML vs UML: WARNING - DestroyMultiplayerSession called with NAME_PartySession! UML never destroys lobby sessions via this function."));
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML vs UML: DestroyMultiplayerSession called for %s (matching UML behavior - only destroys match sessions)"), *SessionNameToDestroy.ToString());
	}
	
	// Use SafeDestroySession to prevent unsafe destruction during lobby/match
	return SafeDestroySession(GetWorld(), SessionNameToDestroy, false);
}

bool UEML_Subsystem::SafeDestroyLobbySession(UObject* WorldContextObject)
{
	// FORENSIC LOGGING: Track all destruction attempts
	UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: 🔒 ATTEMPTED lobby session destruction from %s"), *FString(__FUNCTION__));

	if (!WorldContextObject)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroyLobbySession: WorldContextObject is null"));
		return false;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroyLobbySession: World is null"));
		return false;
	}

	// CRITICAL: Hard-block if guard flag is false
	if (!bAllowLobbySessionDestroy)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: 🚫 BLOCKED host-side lobby session destruction - bAllowLobbySessionDestroy=false. Lobby session must remain active."));
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: 💡 To allow destruction, call AllowLobbySessionDestroy(true) ONLY when match has ended or returning to main menu."));
		return false;
	}

	// Guard flag is true - proceed with destruction
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ✅ Allowing lobby session destruction (bAllowLobbySessionDestroy=true)"));
	return SafeDestroySession(WorldContextObject, NAME_PartySession, true);
}

void UEML_Subsystem::AllowLobbySessionDestroy(bool bAllow)
{
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Setting bAllowLobbySessionDestroy=%d (called from %s)"), bAllow ? 1 : 0, *FString(__FUNCTION__));
	bAllowLobbySessionDestroy = bAllow;
}

bool UEML_Subsystem::IsLobbySessionDestroyAllowed()
{
	return bAllowLobbySessionDestroy;
}

bool UEML_Subsystem::SafeDestroySession(UObject* WorldContextObject, FName SessionName, bool bForceDestroy)
{
	// CRITICAL: Block leaving lobby if matchmaking is in progress
	if (SessionName == NAME_PartySession && !bForceDestroy)
	{
		if (UEML_Subsystem* SubsystemInstance = WorldContextObject->GetWorld()->GetGameInstance()->GetSubsystem<UEML_Subsystem>())
		{
			if (SubsystemInstance->bIsMatchmakingInProgress)
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: 🚫 BLOCKED - Cannot leave/destroy lobby session while matchmaking is in progress. Cancel matchmaking first or wait for it to complete."));
				return false;
			}
		}
	}

	if (!WorldContextObject)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroySession: WorldContextObject is null"));
		return false;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroySession: World is null"));
		return false;
	}

	// CRITICAL: If this is a lobby session, use the special guard system
	if (SessionName == NAME_PartySession)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: 🔒 ATTEMPTED lobby session destruction via SafeDestroySession from %s"), *FString(__FUNCTION__));
		
		if (!bForceDestroy || !bAllowLobbySessionDestroy)
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: 🚫 BLOCKED lobby session destruction - use SafeDestroyLobbySession() instead, and ensure bAllowLobbySessionDestroy=true"));
			return false;
		}
	}

	// Safety checks: Block destruction if session is in progress or we're in lobby/match
	if (!bForceDestroy)
	{
		if (const IOnlineSubsystem* SubsystemRef = Online::GetSubsystem(World))
		{
			if (const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
			{
				if (FNamedOnlineSession* Session = SessionPtr->GetNamedSession(SessionName))
				{
					// CRITICAL: Block destruction if session is InProgress
					if (Session->SessionState == EOnlineSessionState::InProgress)
					{
						UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroySession: BLOCKED - Session '%s' is InProgress. Cannot destroy during active match."), *SessionName.ToString());
						return false;
					}

					// Check if we're in a lobby or match level
					FString CurrentMapName = World->GetMapName();
					FString CurrentMapPath = World->GetPathName();
					
					// Block if we're in a lobby level (common lobby map names)
					bool bIsLobbyLevel = CurrentMapName.Contains(TEXT("Lobby"), ESearchCase::IgnoreCase) ||
					                     CurrentMapPath.Contains(TEXT("Lobby"), ESearchCase::IgnoreCase);
					
					// Block if we're in a match level (not main menu)
					bool bIsMatchLevel = !CurrentMapName.Contains(TEXT("Menu"), ESearchCase::IgnoreCase) &&
					                     !CurrentMapPath.Contains(TEXT("Menu"), ESearchCase::IgnoreCase) &&
					                     !bIsLobbyLevel;

					if (bIsLobbyLevel)
					{
						UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroySession: BLOCKED - Currently in lobby level '%s'. Cannot destroy session while in lobby."), *CurrentMapName);
						return false;
					}

					if (bIsMatchLevel && Session->SessionState != EOnlineSessionState::Ended)
					{
						UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML::SafeDestroySession: BLOCKED - Currently in match level '%s' and session is not Ended. Cannot destroy during match."), *CurrentMapName);
						return false;
					}
				}
			}
		}
	}

	// Safety checks passed - proceed with destruction
	if (const IOnlineSubsystem* SubsystemRef = Online::GetSubsystem(World))
	{
		if (const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			// Get the subsystem instance to set up delegate
			if (UEML_Subsystem* SubsystemInstance = World->GetGameInstance()->GetSubsystem<UEML_Subsystem>())
			{
				SubsystemInstance->DelegateHandleForDestroySession = SessionPtr->AddOnDestroySessionCompleteDelegate_Handle(
					FOnDestroySessionCompleteDelegate::CreateLambda([SubsystemInstance](FName SessionName, bool bWasSuccessful)
					{
						SubsystemInstance->DelegateHandleForDestroySession.Reset();
						if (bWasSuccessful)
						{
							SubsystemInstance->OnDestroySessionComplete.Broadcast(true);
						}
						else
						{
							SubsystemInstance->OnDestroySessionComplete.Broadcast(false);
						}
					}));
			}

			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML::SafeDestroySession: Allowing destruction of session '%s' (bForceDestroy=%d)"), *SessionName.ToString(), bForceDestroy ? 1 : 0);
			return SessionPtr->DestroySession(SessionName);
		}
	}

	return false;
}


bool UEML_Subsystem::StartBasicGameMatchmaking(TMap<FString, FString> ExtraSettings, bool bUseLobbies, bool bUsePresence,
    int32 NumberOfPublicConnections, int32 NumberOfPrivateConnections, bool bUseVoiceChat, bool bAllowInvites,
    bool bShouldAdvertise)
{
	// CRITICAL: For matchmaking flow:
	// - Steam: Use PartySession for matchmaking (Steam doesn't allow 2 sessions, so reuse PartySession)
	// - EOS: Create/find NAME_GameSession (separate from PartySession)
	// 
	// Get subsystem name to check if we're using Steam
	FString SubsystemNameForMatchmaking = GetSelectedSubsystemName();
	if (SubsystemNameForMatchmaking.IsEmpty())
	{
		if (const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
		{
			SubsystemNameForMatchmaking = SubsystemRef->GetSubsystemName().ToString();
		}
	}
	bool bIsSteamForMatchmaking = SubsystemNameForMatchmaking == TEXT("Steam");
	
	// For Steam: Keep PartySession (don't force GameSession)
	// For EOS: Force GameSession for matchmaking
	if (!bIsSteamForMatchmaking)
	{
		// EOS: Force bUseLobbies=false to ensure GameSession is created for matchmaking
		bUseLobbies = false;
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: StartBasicGameMatchmaking - EOS: Forcing bUseLobbies=false to ensure GameSession is created for matchmaking"));
	}
	else
	{
		// Steam: Use PartySession for matchmaking (don't destroy it)
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: StartBasicGameMatchmaking - Steam: Using PartySession for matchmaking (will not create GameSession)"));
	}
	
	if(const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
	{
		if(const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			// Verify lobby session exists and will remain active
			FNamedOnlineSession* LobbySession = SessionPtr->GetNamedSession(NAME_PartySession);
			if (LobbySession)
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Starting matchmaking - lobby session (NAME_PartySession) will remain active. Lobby ID: %s"), 
					LobbySession->SessionInfo.IsValid() && LobbySession->SessionInfo->GetSessionId().IsValid()
						? *LobbySession->SessionInfo->GetSessionId().ToString()
						: TEXT("INVALID"));
			}
		}
	}

	this->MaxPublicConnections = NumberOfPublicConnections;
	this->MaxPrivateConnections = NumberOfPrivateConnections;
	this->bLobbiesEnabled = bUseLobbies;
	this->bPresenceEnabled = bUsePresence;
	this->bShouldAdvertiseSession = bShouldAdvertise;
	this->bVoiceChatEnabled = bUseVoiceChat;
	this->bAllowInvitesEnabled = bAllowInvites;
    CopiedExtraSettings = ExtraSettings;
    const IOnlineSubsystem* SubsystemRef = Online::GetSubsystem(GetWorld());
    if (!SubsystemRef)
    {
        UE_LOG(LogExtremeMultiplayer, Error, TEXT("Online subsystem not found."));
        OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
        return false;
    }

    const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface();
    if (!SessionPtr)
    {
        UE_LOG(LogExtremeMultiplayer, Error, TEXT("Online session interface not found."));
        OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
        return false;
    }

    bIsMatchmakingCanceled = false;
    bIsMatchmakingInProgress = true;

    SearchSettings = MakeShared<FOnlineSessionSearch, ESPMode::ThreadSafe>();
    SearchSettings->bIsLanQuery = false;
    SearchSettings->MaxSearchResults = 20;
    SearchSettings->TimeoutInSeconds = 20.f;
    
    // CRITICAL: Clear previous search params (important for Steam)
    SearchSettings->QuerySettings.SearchParams.Empty();
    
    // Get subsystem name to check if we're using Steam
    FString SubsystemName = SubsystemRef->GetSubsystemName().ToString();
    bool bIsSteam = SubsystemName == TEXT("Steam");
    
    // CRITICAL: Matchmaking search permissions:
    // - Steam: MUST search for lobbies (PartySession) - set SEARCH_LOBBIES=true
    // - EOS: MUST search for GameSessions (not lobbies) - do NOT set SEARCH_LOBBIES
    if (bIsSteam)
    {
        // For Steam, always search for lobbies when matchmaking (Steam uses PartySession for matchmaking)
        SearchSettings->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: StartBasicGameMatchmaking - Steam: Setting SEARCH_LOBBIES=true to search for lobbies (PartySession)"));
    }
    else
    {
        // For EOS, explicitly do NOT search for lobbies - search for GameSessions instead
        // Since bUseLobbies was forced to false for EOS matchmaking, we don't set SEARCH_LOBBIES
        // This ensures we search for GameSessions (matchmaking sessions), not PartySessions (lobbies)
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: StartBasicGameMatchmaking - EOS: NOT setting SEARCH_LOBBIES to search for GameSessions (matchmaking sessions), not lobbies"));
    }
    
    if (bUsePresence)
    {
        if (!bIsSteam)
        {
            // UE 5.5+: Use string literal for other subsystems (EOS, etc.)
            // Steam does NOT support PRESENCESEARCH or SEARCH_PRESENCE
            SearchSettings->QuerySettings.Set(FName("PRESENCESEARCH"), bUsePresence, EOnlineComparisonOp::Equals);
        }
    }
    for (const auto& KeyValuePair : ExtraSettings)
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Adding search setting: Key=%s, Value=%s"), *KeyValuePair.Key, *KeyValuePair.Value);
        SearchSettings->QuerySettings.Set(FName(*KeyValuePair.Key), KeyValuePair.Value, EOnlineComparisonOp::Equals);
    }

    DelegateHandleForFindSession = SessionPtr->AddOnFindSessionsCompleteDelegate_Handle(
        FOnFindSessionsCompleteDelegate::CreateUObject(this, &UEML_Subsystem::HandleFindSessionsComplete));

    return SessionPtr->FindSessions(0, SearchSettings.ToSharedRef());
}

void UEML_Subsystem::HandleFindSessionsComplete(bool bWasSuccessful)
{
    const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem();
    const IOnlineSessionPtr SessionPtr = SubsystemRef ? SubsystemRef->GetSessionInterface() : nullptr;

    if (bIsMatchmakingCanceled || !SessionPtr)
    {
        if (SessionPtr)
        {
            SessionPtr->ClearOnFindSessionsCompleteDelegate_Handle(DelegateHandleForFindSession);
        }
        bIsMatchmakingInProgress = false;
        OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
        return;
    }

    SessionPtr->ClearOnFindSessionsCompleteDelegate_Handle(DelegateHandleForFindSession);
    FOnlineSessionSearchResult DecidedSearchResult;
    
    // Get subsystem name to check if we're using Steam (needed for both finding and creating sessions)
    FString SubsystemName = GetSelectedSubsystemName();
    if (SubsystemName.IsEmpty())
    {
        SubsystemName = UEML_OnlineFunctions::GetOnlineSubsystemName(GetWorld());
    }
    bool bIsSteam = SubsystemName == TEXT("Steam");

    if (bWasSuccessful && SearchSettings.IsValid() && !SearchSettings->SearchResults.IsEmpty())
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleFindSessionsComplete - Found %d session(s) in search results"), SearchSettings->SearchResults.Num());
        
        // Get our own session IDs to filter them out
        FString LocalPartySessionId;
        FString LocalGameSessionId;
        if (const IOnlineSubsystem* LocalSubsystemRef = GetSelectedOnlineSubsystem())
        {
            if (const IOnlineSessionPtr LocalSessionPtr = LocalSubsystemRef->GetSessionInterface())
            {
                if (const FNamedOnlineSession* LocalPartySession = LocalSessionPtr->GetNamedSession(NAME_PartySession))
                {
                    if (LocalPartySession->SessionInfo.IsValid())
                    {
                        LocalPartySessionId = LocalPartySession->SessionInfo->GetSessionId().ToString();
                    }
                }
                if (const FNamedOnlineSession* LocalGameSession = LocalSessionPtr->GetNamedSession(NAME_GameSession))
                {
                    if (LocalGameSession->SessionInfo.IsValid())
                    {
                        LocalGameSessionId = LocalGameSession->SessionInfo->GetSessionId().ToString();
                    }
                }
            }
        }
        
        for (const auto& LocalSession : SearchSettings->SearchResults)
        {
            if (!LocalSession.IsValid())
            {
                continue;
            }
            
            // Get session ID to check if it's our own session
            FString SessionIdStr = TEXT("INVALID");
            if (LocalSession.Session.SessionInfo.IsValid())
            {
                SessionIdStr = LocalSession.Session.SessionInfo->GetSessionId().ToString();
            }
            
            // Skip our own sessions
            if (!LocalPartySessionId.IsEmpty() && SessionIdStr == LocalPartySessionId)
            {
                UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: HandleFindSessionsComplete - Skipping own PartySession: %s"), *SessionIdStr);
                continue;
            }
            if (!LocalGameSessionId.IsEmpty() && SessionIdStr == LocalGameSessionId)
            {
                UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: HandleFindSessionsComplete - Skipping own GameSession: %s"), *SessionIdStr);
                continue;
            }
            
            // For Steam: Check if session has open connections (more lenient check)
            // For other subsystems: Use stricter check
            bool bHasOpenConnections = false;
            int32 TotalConnections = LocalSession.Session.SessionSettings.NumPublicConnections + LocalSession.Session.SessionSettings.NumPrivateConnections;
            int32 OpenConnections = LocalSession.Session.NumOpenPublicConnections + LocalSession.Session.NumOpenPrivateConnections;
            
            if (bIsSteam)
            {
                // For Steam lobbies, accept sessions with any open connections (even if full, might have slots)
                // Also accept if we can't determine connection count (Steam lobbies sometimes don't report this accurately)
                bHasOpenConnections = (OpenConnections > 0) || (TotalConnections == 0) || (OpenConnections == TotalConnections && TotalConnections > 0);
                UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: HandleFindSessionsComplete - Steam session: Open=%d, Total=%d, Valid=%d"), 
                       OpenConnections, TotalConnections, bHasOpenConnections ? 1 : 0);
            }
            else
            {
                // For EOS and others: Session must have open connections
                bHasOpenConnections = OpenConnections > 0 && OpenConnections < TotalConnections;
                UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: HandleFindSessionsComplete - Non-Steam session: Open=%d, Total=%d, Valid=%d"), 
                       OpenConnections, TotalConnections, bHasOpenConnections ? 1 : 0);
            }
            
            if (bHasOpenConnections)
            {
                DecidedSearchResult = LocalSession;
                UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleFindSessionsComplete - Session found with open connections: %d/%d"),
                       OpenConnections, TotalConnections);
                break;
            }
            else
            {
                UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: HandleFindSessionsComplete - Session filtered out (no open connections): %d/%d"),
                       OpenConnections, TotalConnections);
            }
        }
    }
    else if (bWasSuccessful && SearchSettings.IsValid() && SearchSettings->SearchResults.IsEmpty())
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleFindSessionsComplete - Search succeeded but no sessions found in results"));
    }
    else if (!bWasSuccessful)
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleFindSessionsComplete - Search failed"));
    }

    if (DecidedSearchResult.IsValid())
    {
        FBlueprintSessionResult SessionRef;
        SessionRef.OnlineResult = DecidedSearchResult;
        bIsMatchmakingInProgress = false;
        
        // For Steam: Use PartySession for matchmaking
        // For EOS: Use GameSession for matchmaking
        FString SessionNameToBroadcast = bIsSteam ? "PartySession" : "GameSession";
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleFindSessionsComplete - Broadcasting matchmaking success with session: %s (Subsystem: %s)"), *SessionNameToBroadcast, *SubsystemName);
        OnStartMatchmakingComplete.Broadcast(false, true, SessionRef, SessionNameToBroadcast);
        CurrentRetry = 0;
    }
    else
    {
        HandleMatchmakingRetry(SessionPtr);
    }
}

void UEML_Subsystem::HandleMatchmakingRetry(const IOnlineSessionPtr& SessionPtr)
{
    CurrentRetry++;
    if (CurrentRetry < MaxRetries)
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("No sessions found. Retrying (%d/%d)..."), CurrentRetry, MaxRetries);
        StartBasicGameMatchmaking(CopiedExtraSettings, bLobbiesEnabled, bPresenceEnabled, 
                                  MaxPublicConnections, MaxPrivateConnections, 
                                  bVoiceChatEnabled, bAllowInvitesEnabled, bShouldAdvertiseSession);
    }
    else
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Max retries reached. Creating a new session..."));
        CreateNewSession(SessionPtr);
    }
}

void UEML_Subsystem::CreateNewSession(const IOnlineSessionPtr& SessionPtr)
{
    // Use the selected subsystem from checkbox instead of default
    FString SubsystemName = GetSelectedSubsystemName();
    if (SubsystemName.IsEmpty())
    {
        // Fallback to default if no subsystem selected
        SubsystemName = UEML_OnlineFunctions::GetOnlineSubsystemName(GetWorld());
    }

    FOnlineSessionSettings SessionSettings;
    SessionSettings.bUsesPresence = bPresenceEnabled;
    SessionSettings.bAllowJoinInProgress = true;
    SessionSettings.bIsDedicated = false;
    SessionSettings.bIsLANMatch = false;
    // CRITICAL: For matchmaking, sessions MUST be advertised to be discoverable
    // Always set bShouldAdvertise=true when creating a session for matchmaking
    SessionSettings.bShouldAdvertise = true;
    SessionSettings.NumPublicConnections = MaxPublicConnections;
    SessionSettings.NumPrivateConnections = MaxPrivateConnections;
    SessionSettings.bUseLobbiesIfAvailable = bLobbiesEnabled;

    for (const auto& KeyValuePair : CopiedExtraSettings)
    {
        UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("Adding session setting: Key=%s, Value=%s"), *KeyValuePair.Key, *KeyValuePair.Value);
        SessionSettings.Set(FName(*KeyValuePair.Key), KeyValuePair.Value, EOnlineDataAdvertisementType::ViaOnlineService);
    }

    // Determine session name based on bLobbiesEnabled setting
    // When bLobbiesEnabled = true: use NAME_PartySession for both Steam and EOS (lobby)
    // When bLobbiesEnabled = false: use NAME_GameSession for both Steam and EOS (listen server session)
    FName SessionNameToCreate;
    
    if (bLobbiesEnabled)
    {
        // Creating a lobby - use PartySession for both Steam and EOS
        SessionNameToCreate = NAME_PartySession;
        UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("CreateNewSession - Creating lobby (bLobbiesEnabled=true), using NAME_PartySession for subsystem: %s"), *SubsystemName);
    }
    else
    {
        // Creating a listen server session - use GameSession for both Steam and EOS
        SessionNameToCreate = NAME_GameSession;
        UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("CreateNewSession - Creating listen server session (bLobbiesEnabled=false), using NAME_GameSession for subsystem: %s"), *SubsystemName);
        
        // CRITICAL: For Steam, set port 7778 for GameSession to avoid conflict with PartySession (port 7777)
        // Steam doesn't allow 2 sessions on the same port
        if (SubsystemName == TEXT("Steam"))
        {
            SessionSettings.Set(FName(TEXT("ServerPort")), FString::Printf(TEXT("%d"), 7778), EOnlineDataAdvertisementType::ViaOnlineService);
            UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Steam GameSession: Setting port to 7778 (PartySession uses 7777)"));
        }
    }

    // CRITICAL: For Steam matchmaking, use PartySession (don't destroy it)
    // For EOS matchmaking, create GameSession (may need to leave PartySession first)
    if (SessionNameToCreate == NAME_GameSession)
    {
        const FNamedOnlineSession* ExistingPartySession = SessionPtr->GetNamedSession(NAME_PartySession);
        if (ExistingPartySession != nullptr)
        {
            // For Steam: Use existing PartySession for matchmaking (don't destroy it)
            if (SubsystemName == TEXT("Steam"))
            {
                // Check if PartySession is in a valid state
                if (ExistingPartySession->SessionState == EOnlineSessionState::Pending || 
                    ExistingPartySession->SessionState == EOnlineSessionState::Creating ||
                    ExistingPartySession->SessionState == EOnlineSessionState::InProgress)
                {
                    UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Steam matchmaking: Using existing PartySession (not creating GameSession)"));
                    
                    // Broadcast success with PartySession
                    bIsMatchmakingInProgress = false;
                    FBlueprintSessionResult SessionRef;
                    // Create a session result from the existing PartySession
                    FOnlineSessionSearchResult SearchResult;
                    SearchResult.Session = ExistingPartySession->SessionSettings;
                    SearchResult.PingInMs = 0;
                    SessionRef.OnlineResult = SearchResult;
                    OnStartMatchmakingComplete.Broadcast(true, false, SessionRef, "PartySession");
                    return;
                }
            }
            else
            {
                // For EOS: EOK plugin handles session transitions automatically
                // No need to explicitly leave/destroy PartySession - proceed directly to creating GameSession
                // The EOK plugin will manage the transition from PartySession to GameSession seamlessly
                if (ExistingPartySession->SessionState == EOnlineSessionState::Pending || 
                    ExistingPartySession->SessionState == EOnlineSessionState::Creating ||
                    ExistingPartySession->SessionState == EOnlineSessionState::InProgress)
                {
                    UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - EOS GameSession requested but PartySession (lobby) exists. EOK plugin will handle transition automatically. Proceeding to create GameSession..."));
                    
                    // Proceed directly to creating GameSession - EOK plugin handles the transition
                    // No need to leave/destroy PartySession manually
                }
            }
        }
    }

    // CRITICAL: Check if session already exists
    const FNamedOnlineSession* ExistingSession = SessionPtr->GetNamedSession(SessionNameToCreate);
    if (ExistingSession != nullptr)
    {
        // For Steam: Proceed with existing session (Steam doesn't allow 2 sessions at a time)
        if (SubsystemName == TEXT("Steam"))
        {
            UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Steam session '%s' already exists. Proceeding with existing session..."), *SessionNameToCreate.ToString());
            
            // Check if session is in a valid state
            if (ExistingSession->SessionState == EOnlineSessionState::Pending || 
                ExistingSession->SessionState == EOnlineSessionState::Creating ||
                ExistingSession->SessionState == EOnlineSessionState::InProgress)
            {
                UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Existing Steam session is in state: %d. Broadcasting success."), (int32)ExistingSession->SessionState);
                
                // Broadcast success with existing session
                bIsMatchmakingInProgress = false;
                OnStartMatchmakingComplete.Broadcast(true, false, FBlueprintSessionResult(), SessionNameToCreate.ToString());
                return;
            }
            else if (ExistingSession->SessionState == EOnlineSessionState::Ended || 
                     ExistingSession->SessionState == EOnlineSessionState::Destroying)
            {
                UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Existing Steam session is in invalid state: %d. Destroying before recreate..."), (int32)ExistingSession->SessionState);
                // Fall through to destroy logic below
            }
            else
            {
                UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Existing Steam session is in state: %d. Proceeding with existing session."), (int32)ExistingSession->SessionState);
                bIsMatchmakingInProgress = false;
                OnStartMatchmakingComplete.Broadcast(true, false, FBlueprintSessionResult(), SessionNameToCreate.ToString());
                return;
            }
        }
        
        // For EOS GameSession: Leave the session instead of destroying it (after search)
        // For other cases: Destroy before recreate
        if (SubsystemName == TEXT("EOK") || SubsystemName == TEXT("EOS"))
        {
            if (SessionNameToCreate == NAME_GameSession)
            {
                // EOS GameSession found after search - leave it instead of destroying
                UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - EOS GameSession '%s' already exists after search. Leaving session instead of destroying..."), *SessionNameToCreate.ToString());
                
                // Store settings for recreation after leave
                PendingSessionSettings = SessionSettings;
                PendingSessionName = SessionNameToCreate;
                bPendingSessionCreate = true;
                
                // Set up leave completion delegate (using EndSession for GameSession)
                TWeakObjectPtr<UEML_Subsystem> WeakThis(this);
                FOnEndSessionCompleteDelegate EndDelegate = FOnEndSessionCompleteDelegate::CreateLambda(
                    [WeakThis, SessionPtr](FName EndedSessionName, bool bWasSuccessful)
                    {
                        if (!WeakThis.IsValid())
                        {
                            return;
                        }
                        UEML_Subsystem* Subsystem = WeakThis.Get();
                        // Clear the delegate handle
                        if (SessionPtr.IsValid())
                        {
                            SessionPtr->ClearOnEndSessionCompleteDelegate_Handle(Subsystem->DelegateHandleForDestroySession);
                        }
                        // After leaving, proceed with creating new session
                        if (bWasSuccessful)
                        {
                            UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - EOS GameSession '%s' left successfully. Creating new session..."), *EndedSessionName.ToString());
                            Subsystem->HandleDestroyBeforeCreateComplete(EndedSessionName, true);
                        }
                        else
                        {
                            UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: CreateNewSession - Failed to leave EOS GameSession '%s'"), *EndedSessionName.ToString());
                            Subsystem->bPendingSessionCreate = false;
                            Subsystem->OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
                            Subsystem->bIsMatchmakingInProgress = false;
                        }
                    });
                
                // Add delegate handle for EndSession completion
                DelegateHandleForDestroySession = SessionPtr->AddOnEndSessionCompleteDelegate_Handle(EndDelegate);
                
                // Use EndSession to leave the GameSession (for EOS, this leaves without destroying for others)
                if (!SessionPtr->EndSession(SessionNameToCreate))
                {
                    UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: CreateNewSession - Failed to start leaving EOS GameSession '%s'"), *SessionNameToCreate.ToString());
                    SessionPtr->ClearOnEndSessionCompleteDelegate_Handle(DelegateHandleForDestroySession);
                    bPendingSessionCreate = false;
                    OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
                    bIsMatchmakingInProgress = false;
                    return;
                }
                
                // Wait for end callback - CreateSession will be called in HandleDestroyBeforeCreateComplete
                return;
            }
        }
        
        // For non-EOS or PartySession: Destroy before recreate
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: CreateNewSession - Session '%s' already exists. Destroying before recreate..."), *SessionNameToCreate.ToString());
        
        // Store settings for recreation after destroy
        PendingSessionSettings = SessionSettings;
        PendingSessionName = SessionNameToCreate;
        bPendingSessionCreate = true;
        
        // Set up destroy completion delegate
        TWeakObjectPtr<UEML_Subsystem> WeakThis(this);
        FOnDestroySessionCompleteDelegate DestroyDelegate = FOnDestroySessionCompleteDelegate::CreateLambda(
            [WeakThis](FName DestroyedSessionName, bool bWasSuccessful)
            {
                if (!WeakThis.IsValid())
                {
                    return;
                }
                UEML_Subsystem* Subsystem = WeakThis.Get();
                Subsystem->HandleDestroyBeforeCreateComplete(DestroyedSessionName, bWasSuccessful);
            });
        
        DelegateHandleForDestroySession = SessionPtr->AddOnDestroySessionCompleteDelegate_Handle(DestroyDelegate);
        
        // Destroy existing session - will trigger HandleDestroyBeforeCreateComplete on completion
        if (!SessionPtr->DestroySession(SessionNameToCreate))
        {
            UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: CreateNewSession - Failed to start destroying existing session '%s'"), *SessionNameToCreate.ToString());
            SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(DelegateHandleForDestroySession);
            bPendingSessionCreate = false;
            OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
            bIsMatchmakingInProgress = false;
            return;
        }
        
        // Wait for destroy callback - CreateSession will be called in HandleDestroyBeforeCreateComplete
        return;
    }

    // No existing session - proceed with direct creation
    PerformCreateSessionAfterDestroy(SessionPtr);
}

void UEML_Subsystem::PerformCreateSessionAfterDestroy(const IOnlineSessionPtr& SessionPtr)
{
    FName SessionNameToCreate = PendingSessionName;
    FOnlineSessionSettings SessionSettings = PendingSessionSettings;
    
    // If no pending session, use current settings
    if (SessionNameToCreate == NAME_None)
    {
        FString SubsystemName = GetSelectedSubsystemName();
        if (SubsystemName.IsEmpty())
        {
            SubsystemName = UEML_OnlineFunctions::GetOnlineSubsystemName(GetWorld());
        }
        
        SessionNameToCreate = NAME_GameSession;
        if (SubsystemName == TEXT("Steam") && bLobbiesEnabled)
        {
            SessionNameToCreate = NAME_PartySession;
        }
        
    SessionSettings.bUsesPresence = bPresenceEnabled;
    SessionSettings.bAllowJoinInProgress = true;
    SessionSettings.bIsDedicated = false;
    SessionSettings.bIsLANMatch = false;
    SessionSettings.bShouldAdvertise = bShouldAdvertiseSession;
    SessionSettings.NumPublicConnections = MaxPublicConnections;
    SessionSettings.NumPrivateConnections = MaxPrivateConnections;
    SessionSettings.bUseLobbiesIfAvailable = bLobbiesEnabled;
        
        for (const auto& KeyValuePair : CopiedExtraSettings)
        {
            SessionSettings.Set(FName(*KeyValuePair.Key), KeyValuePair.Value, EOnlineDataAdvertisementType::ViaOnlineService);
        }
    }
    
    // Clear pending state
    bPendingSessionCreate = false;
    PendingSessionName = NAME_None;
    
    UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformCreateSessionAfterDestroy - Creating session '%s'"), *SessionNameToCreate.ToString());
    
    DelegateHandleForCreateSession = SessionPtr->AddOnCreateSessionCompleteDelegate_Handle(
        FOnCreateSessionCompleteDelegate::CreateUObject(this, &UEML_Subsystem::HandleCreateSessionComplete));

    SessionPtr->CreateSession(0, SessionNameToCreate, SessionSettings);
}

void UEML_Subsystem::HandleDestroyBeforeCreateComplete(FName DestroyedSessionName, bool bWasSuccessful)
{
    const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem();
    const IOnlineSessionPtr SessionPtr = SubsystemRef ? SubsystemRef->GetSessionInterface() : nullptr;
    
    if (!SessionPtr)
    {
        UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: HandleDestroyBeforeCreateComplete - SessionPtr is invalid"));
        bPendingSessionCreate = false;
        PendingSessionName = NAME_None;
        OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
        bIsMatchmakingInProgress = false;
        return;
    }
    
    SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(DelegateHandleForDestroySession);
    
    if (bWasSuccessful)
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleDestroyBeforeCreateComplete - Session '%s' destroyed successfully. Shutting down net driver and waiting before creating new session..."), *DestroyedSessionName.ToString());
        
        // CRITICAL: For Steam, explicitly shutdown the net driver to close the listen socket
        // Steam doesn't allow 2 sessions on the same port, so we must ensure the old net driver is fully closed
        FString SubsystemName = GetSelectedSubsystemName();
        if (SubsystemName.IsEmpty())
        {
            if (const IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
            {
                SubsystemName = OnlineSub->GetSubsystemName().ToString();
            }
        }
        
        if (SubsystemName == TEXT("Steam"))
        {
            // For Steam, explicitly shutdown the GameNetDriver to close the listen socket
            if (UWorld* World = GetWorld())
            {
                if (UNetDriver* NetDriver = World->GetNetDriver())
                {
                    UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleDestroyBeforeCreateComplete - Steam: Shutting down net driver to close listen socket..."));
                    // Shutdown the net driver to close the listen socket
                    NetDriver->Shutdown();
                }
                
                // Also try to destroy the named net driver if it exists
                if (GEngine)
                {
                    GEngine->DestroyNamedNetDriver(World, NAME_GameNetDriver);
                    UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleDestroyBeforeCreateComplete - Steam: Attempted to destroy named net driver"));
                }
            }
        }
        
        // Wait longer for Steam to ensure the listen socket is fully closed
        float DelayTime = (SubsystemName == TEXT("Steam")) ? 3.0f : 0.1f;
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleDestroyBeforeCreateComplete - Waiting %.1f seconds for net driver cleanup (Subsystem: %s)"), DelayTime, *SubsystemName);
        
        FTimerHandle CreateSessionTimerHandle;
        GetWorld()->GetTimerManager().SetTimer(CreateSessionTimerHandle, [this, SessionPtr]()
        {
            UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleDestroyBeforeCreateComplete - Delay complete, creating GameSession..."));
            PerformCreateSessionAfterDestroy(SessionPtr);
        }, DelayTime, false);
    }
    else
    {
        UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: HandleDestroyBeforeCreateComplete - Failed to destroy session '%s'"), *DestroyedSessionName.ToString());
        bPendingSessionCreate = false;
        PendingSessionName = NAME_None;
        OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
        bIsMatchmakingInProgress = false;
    }
}

void UEML_Subsystem::HandleCreateSessionComplete(FName CreatedSessionName, bool bWasSuccessful)
{
    const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem();
    const IOnlineSessionPtr SessionPtr = SubsystemRef ? SubsystemRef->GetSessionInterface() : nullptr;

    if (!SessionPtr)
    {
        UE_LOG(LogExtremeMultiplayer, Error, TEXT("SessionPtr is invalid during delegate execution."));
        return;
    }

    SessionPtr->ClearOnCreateSessionCompleteDelegate_Handle(DelegateHandleForCreateSession);

    if (bWasSuccessful)
    {
        UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Session created successfully: %s"), *CreatedSessionName.ToString());
        OnStartMatchmakingComplete.Broadcast(true, false, FBlueprintSessionResult(), CreatedSessionName.ToString());
    }
    else
    {
        UE_LOG(LogExtremeMultiplayer, Error, TEXT("Failed to create session."));
        OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
    }
    bIsMatchmakingInProgress = false;
}

void UEML_Subsystem::CancelMatchmaking()
{
	bIsMatchmakingCanceled = true;

	// Optionally clear delegates to ensure no further matchmaking logic runs
	if (const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
	{
		if (const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			SessionPtr->ClearOnFindSessionsCompleteDelegate_Handle(DelegateHandleForFindSession);
			SessionPtr->ClearOnCreateSessionCompleteDelegate_Handle(DelegateHandleForCreateSession);
		}
	}
	OnStartMatchmakingComplete.Broadcast(false, false, FBlueprintSessionResult(), "");
}

bool UEML_Subsystem::IsMatchmakingInProgress(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return false;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World || !World->GetGameInstance())
	{
		return false;
	}

	if (UEML_Subsystem* SubsystemInstance = World->GetGameInstance()->GetSubsystem<UEML_Subsystem>())
	{
		return SubsystemInstance->bIsMatchmakingInProgress;
	}

	return false;
}

FString UEML_Subsystem::GetJoinResultString(EOnJoinSessionCompleteResult::Type Result)
{
	switch (Result)
	{
		case EOnJoinSessionCompleteResult::Success:
			return TEXT("Success");
		case EOnJoinSessionCompleteResult::SessionIsFull:
			return TEXT("SessionIsFull");
		case EOnJoinSessionCompleteResult::SessionDoesNotExist:
			return TEXT("SessionDoesNotExist");
		case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress:
			return TEXT("CouldNotRetrieveAddress");
		case EOnJoinSessionCompleteResult::AlreadyInSession:
			return TEXT("AlreadyInSession");
		case EOnJoinSessionCompleteResult::UnknownError:
			return TEXT("UnknownError");
		default:
			return FString::Printf(TEXT("Unknown(%d)"), (int32)Result);
	}
}

void UEML_Subsystem::PerformSteamJoinSession(IOnlineSessionPtr SessionPtr, const FBlueprintSessionResult& SessionResult, FName SessionNameToJoin, const FString& SubsystemName)
{
	// Validate session result before joining
	if (!SessionResult.OnlineResult.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - PerformSteamJoinSession - Invalid session result provided"));
		OnJoinSessionComplete.Broadcast(false);
		return;
	}

	// Validate session info
	if (!SessionResult.OnlineResult.Session.SessionInfo.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - PerformSteamJoinSession - Session has invalid SessionInfo. Cannot join."));
		OnJoinSessionComplete.Broadcast(false);
		return;
	}

	// Set up join completion delegate - NO TRAVEL LOGIC FOR STEAM
	TWeakObjectPtr<UEML_Subsystem> WeakThis(this);
	DelegateHandleForJoinSession = SessionPtr->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateLambda([WeakThis, SessionPtr, SubsystemName](FName JoinedSessionName, EOnJoinSessionCompleteResult::Type Result)
		{
			// Check if subsystem is still valid
			if (!WeakThis.IsValid())
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession callback fired after subsystem destruction - ignoring"));
				return;
			}

			UEML_Subsystem* This = WeakThis.Get();
			if (This)
			{
				This->DelegateHandleForJoinSession.Reset();
			}
			
			// Log exact error code with enum name
			FString ResultString = UEML_Subsystem::GetJoinResultString(Result);
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession completed - SessionName: %s, Result: %s (%d), Subsystem: %s"), 
				*JoinedSessionName.ToString(), *ResultString, (int32)Result, *SubsystemName);

			if (Result == EOnJoinSessionCompleteResult::Success)
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession SUCCESS. Getting connect string for travel..."));
				
				// CRITICAL: For Steam P2P, we need to get the connect string and travel to it
				// Steam handles the P2P connection, but client must travel to sync with server's world
				FString ConnectString;
				if (SessionPtr->GetResolvedConnectString(JoinedSessionName, ConnectString))
				{
					if (!ConnectString.IsEmpty())
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - ConnectString resolved: %s"), *ConnectString);
						
						UWorld* World = WeakThis.IsValid() ? WeakThis->GetWorld() : nullptr;
						if (World)
						{
							APlayerController* PC = World->GetFirstPlayerController();
							if (PC)
							{
								// For Steam P2P, connect string format is typically: "steam.<SteamID>:<Port>"
								// Use ClientTravel to sync client to server's world
								UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Traveling to: %s"), *ConnectString);
								PC->ClientTravel(ConnectString, ETravelType::TRAVEL_Absolute);
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(true);
								}
							}
							else
							{
								UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - No PlayerController found - cannot travel"));
								if (WeakThis.IsValid())
								{
									WeakThis->OnJoinSessionComplete.Broadcast(false);
								}
							}
						}
						else
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - World is null - cannot travel"));
							if (WeakThis.IsValid())
							{
								WeakThis->OnJoinSessionComplete.Broadcast(false);
							}
						}
					}
					else
					{
						UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - ConnectString is empty - cannot travel"));
						if (WeakThis.IsValid())
						{
							WeakThis->OnJoinSessionComplete.Broadcast(false);
						}
					}
				}
				else
				{
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - Failed to get connect string for session %s"), *JoinedSessionName.ToString());
					if (WeakThis.IsValid())
					{
						WeakThis->OnJoinSessionComplete.Broadcast(false);
					}
				}
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - JoinSession FAILED - Result: %s (%d), Subsystem: %s"), 
					*ResultString, (int32)Result, *SubsystemName);
				if (WeakThis.IsValid())
				{
					WeakThis->OnJoinSessionComplete.Broadcast(false);
				}
			}
		}));

	// Actually join the session
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - Calling SessionPtr->JoinSession with SessionName: %s"), *SessionNameToJoin.ToString());
	bool bJoinStarted = SessionPtr->JoinSession(0, SessionNameToJoin, SessionResult.OnlineResult);
	if (!bJoinStarted)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Steam - JoinSession failed to start - JoinSession returned false"));
		SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(DelegateHandleForJoinSession);
		DelegateHandleForJoinSession.Reset();
		OnJoinSessionComplete.Broadcast(false);
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam - JoinSession started successfully for session: %s"), *SessionNameToJoin.ToString());
	}
}

void UEML_Subsystem::Deinitialize()
{
	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Deinitialize - Cleaning up all delegate handles to prevent callstack errors"));

	// Clear all delegate handles to prevent callbacks from firing after subsystem destruction
	if (const IOnlineSubsystem* SubsystemRef = GetSelectedOnlineSubsystem())
	{
		if (const IOnlineSessionPtr SessionPtr = SubsystemRef->GetSessionInterface())
		{
			// Clear all session delegates
			if (DelegateHandleForFindSession.IsValid())
			{
				SessionPtr->ClearOnFindSessionsCompleteDelegate_Handle(DelegateHandleForFindSession);
				DelegateHandleForFindSession.Reset();
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Cleared FindSession delegate handle"));
			}

			if (DelegateHandleForCreateSession.IsValid())
			{
				SessionPtr->ClearOnCreateSessionCompleteDelegate_Handle(DelegateHandleForCreateSession);
				DelegateHandleForCreateSession.Reset();
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Cleared CreateSession delegate handle"));
			}

			if (DelegateHandleForJoinSession.IsValid())
			{
				SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(DelegateHandleForJoinSession);
				DelegateHandleForJoinSession.Reset();
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Cleared JoinSession delegate handle"));
			}

			if (DelegateHandleForDestroySession.IsValid())
			{
				SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(DelegateHandleForDestroySession);
				DelegateHandleForDestroySession.Reset();
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Cleared DestroySession delegate handle"));
			}
		}
	}

	// Reset shared pointers
	SearchSettings.Reset();
	CopiedExtraSettings.Empty();

	// Reset matchmaking state
	bIsMatchmakingInProgress = false;
	bIsMatchmakingCanceled = false;
	CurrentRetry = 0;

	// Call parent Deinitialize
	Super::Deinitialize();

	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Deinitialize complete"));
}
