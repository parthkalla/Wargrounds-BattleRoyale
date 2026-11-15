// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "EML_LobbyController.h"
#include "ExtremeMultiplayerLobby.h"

// Log category is declared in ExtremeMultiplayerLobby.h and defined in ExtremeMultiplayerLobby.cpp

#include "CineCameraActor.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "EML_LobbyGameState.h"
#include "OnlineSubsystemUtils.h"
#include "EML_LobbyPlayerState.h"
#include "EML_Subsystem.h"
#include "EML_OnlineFunctions.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "Runtime/Core/Public/Async/Async.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "TimerManager.h"

static bool IsInLobbyMap(UWorld* World)
{
	if (!World)
	{
		return false;
	}
	
	FString MapName = World->GetMapName();
	return MapName.Contains(TEXT("Lobby"), ESearchCase::IgnoreCase) || 
		   MapName.Contains(TEXT("L_Lobby"), ESearchCase::IgnoreCase);
}

static bool EML_DoesPackageExist(const FString& PackagePath)
{
	FString UnusedFilename;
	return FPackageName::DoesPackageExist(PackagePath, &UnusedFilename);
}

static FString EML_NormalizeMatchMapPath(const FString& InGameMapPath)
{
	FString CleanPath = InGameMapPath;
	CleanPath.TrimStartAndEndInline();

	const int32 QuestionMarkIndex = CleanPath.Find(TEXT("?"), ESearchCase::CaseSensitive);
	if (QuestionMarkIndex != INDEX_NONE)
	{
		CleanPath = CleanPath.Left(QuestionMarkIndex);
	}

	if (CleanPath.IsEmpty())
	{
		return CleanPath;
	}

	const FString ShortMapName = FPackageName::GetShortName(CleanPath);
	if (ShortMapName.IsEmpty())
	{
		return CleanPath;
	}

	const TArray<FString> PreferredCandidates = {
		FString::Printf(TEXT("/Game/ThirdPerson/Maps/%s"), *ShortMapName),
		FString::Printf(TEXT("/Game/Maps/%s"), *ShortMapName),
		FString::Printf(TEXT("/Game/%s"), *ShortMapName)
	};

	for (const FString& Candidate : PreferredCandidates)
	{
		if (EML_DoesPackageExist(Candidate))
		{
			return Candidate;
		}
	}

	if (CleanPath.StartsWith(TEXT("/")) && EML_DoesPackageExist(CleanPath))
	{
		return CleanPath;
	}

	return CleanPath;
}

const IOnlineSubsystem* AEML_LobbyController::GetSelectedOnlineSubsystem() const
{
	// Use the checkbox values from this controller
	if (bUseSteam)
	{
		// Try to get Steam subsystem by name
		const IOnlineSubsystem* SteamSubsystem = Online::GetSubsystem(GetWorld(), TEXT("Steam"));
		if (SteamSubsystem)
		{
			return SteamSubsystem;
		}
		// If Steam not found, log warning and fall back to default
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Steam checkbox checked but Steam subsystem not found, using default subsystem"));
	}
	else if (bUseEOS)
	{
		// For EOS/EOK, use the default subsystem (which should be EOS/EOK based on DefaultEngine.ini)
		// This follows UML flow - EOS checkbox means "use default subsystem" (which is EOS)
		const IOnlineSubsystem* DefaultSubsystem = Online::GetSubsystem(GetWorld());
		if (DefaultSubsystem)
		{
			FString DefaultSubsystemName = DefaultSubsystem->GetSubsystemName().ToString();
			// Verify it's actually EOS/EOK
			if (DefaultSubsystemName.Contains(TEXT("EOS"), ESearchCase::IgnoreCase) || 
			    DefaultSubsystemName.Contains(TEXT("EOK"), ESearchCase::IgnoreCase))
			{
				return DefaultSubsystem;
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EOS checkbox checked but default subsystem is '%s', not EOS/EOK"), *DefaultSubsystemName);
			}
		}
	}
	
	// Fallback to default subsystem if none selected or if selected subsystem not found
	return Online::GetSubsystem(GetWorld());
}

FString AEML_LobbyController::GetSelectedSubsystemName() const
{
	if (bUseSteam)
	{
		return TEXT("Steam");
	}
	else if (bUseEOS)
	{
		return TEXT("EOS");
	}
	// Return empty string to use default subsystem
	return TEXT("");
}

void AEML_LobbyController::SendTextMessage(const FString& Message)
{
	ServerSendTextMessage(Message);
}

void AEML_LobbyController::ServerSendTextMessage_Implementation(const FString& Message)
{
	// Validate message
	if (Message.IsEmpty() || Message.TrimStartAndEnd().IsEmpty())
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Attempted to send empty chat message"));
		return;
	}

	// Validate PlayerState
	if (!PlayerState)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PlayerState is null, cannot send chat message"));
		return;
	}

	FString SenderName = PlayerState->GetPlayerName();
	if (SenderName.IsEmpty())
	{
		SenderName = TEXT("Unknown Player");
	}

	FEML_ChatMessage ChatMessage;
	ChatMessage.Sender = SenderName;
	ChatMessage.Message = Message;
	
	if(AEML_LobbyGameState* BaseGameState = GetWorld()->GetGameState<AEML_LobbyGameState>())
	{
		UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Distributing chat message from '%s': '%s'"), *SenderName, *Message);
		BaseGameState->DistributeNewChatMessage(ChatMessage);
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: GameState is null, cannot distribute chat message"));
	}
}

bool AEML_LobbyController::IsEveryoneReadyInLobby()
{
	if(HasAuthority())
	{
		if(AGameStateBase* GameState = GetWorld()->GetGameState())
		{
			if(GameState->PlayerArray.Num() > 1)
			{
				for(auto PlayerRef : GameState->PlayerArray)
				{
					if(AEML_LobbyPlayerState* BasePlayerState = Cast<AEML_LobbyPlayerState>(PlayerRef))
					{
						//Check if unique net id is same as host
						if(BasePlayerState->GetUniqueId() == GameState->PlayerArray[0]->GetUniqueId())
						{
							continue;
						}
						if(!BasePlayerState->bIsReady)
						{
							return false;
						}
					}
				}
			}
			return true;
		}
	}
	return false;
}

void AEML_LobbyController::ServerSetReady_Implementation(bool bReady)
{
	SetReady(bReady);
}

void AEML_LobbyController::SetReady(bool bReady)
{
	if(HasAuthority())
	{
		if(AEML_LobbyPlayerState* BasePlayerState = Cast<AEML_LobbyPlayerState>(PlayerState))
		{
			BasePlayerState->SetReady(bReady);
		}
	}
	else
	{
		ServerSetReady(bReady);
	}
}

bool AEML_LobbyController::IsReady() const
{
	if(AEML_LobbyPlayerState* BasePlayerState = Cast<AEML_LobbyPlayerState>(PlayerState))
	{
		return BasePlayerState->bIsReady;
	}
	return false;
}

void AEML_LobbyController::ApplyPlayerDisplayName(const FString& InDisplayName)
{
	ApplyPlayerDisplayNameInternal(InDisplayName);
}

void AEML_LobbyController::ServerSetPlayerDisplayName_Implementation(const FString& InDisplayName)
{
	ApplyPlayerDisplayNameInternal(InDisplayName);
}
 
void AEML_LobbyController::HostLobby_Implementation()
{
	// CRITICAL FIX: Use GetSelectedOnlineSubsystem() to match ReadyToHostLobby() and ensure consistency
	// This ensures we use the same subsystem that was selected (Steam vs EOS)
	if(IOnlineSubsystem* OnlineSub = const_cast<IOnlineSubsystem*>(GetSelectedOnlineSubsystem()))
	{
		if(IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
		{
			FOnlineSessionSettings SessionSettings;
			SessionSettings.bIsLANMatch = false;
			SessionSettings.bShouldAdvertise = bShouldAdvertise;
			SessionSettings.bUsesPresence = bUsesPresence;
			SessionSettings.NumPublicConnections = NumPublicConnections;
			SessionSettings.bIsDedicated = false;
			SessionSettings.bAllowInvites = bAllowInvites;
			SessionSettings.bUseLobbiesIfAvailable = true;
			SessionSettings.bUseLobbiesVoiceChatIfAvailable = bUseLobbiesVoiceChatIfAvailable;	
			SessionSettings.bAllowJoinInProgress = true;
			SessionSettings.bAllowJoinViaPresence = bAllowJoinViaPresence;
			
			// Store the current map path in session settings so clients know which map to travel to
			UWorld* World = GetWorld();
			if (World)
			{
				FString CurrentMapPath = World->GetOutermost()->GetPathName();
				// Remove .umap extension and world name suffix
				FString MapName = World->GetMapName();
				if (!MapName.IsEmpty())
				{
					CurrentMapPath.RemoveFromEnd(TEXT(".") + MapName);
					CurrentMapPath.RemoveFromEnd(TEXT(".") + World->GetOutermost()->GetName());
				}
				
				// Fallback if path is still invalid
				if (CurrentMapPath.IsEmpty() || CurrentMapPath.Contains(TEXT(":")))
				{
					CurrentMapPath = FString::Printf(TEXT("/Game/Maps/%s"), *MapName);
				}
				
				// Remove .MapName suffix if present
				if (CurrentMapPath.Contains(TEXT(".")))
				{
					int32 DotIndex = CurrentMapPath.Find(TEXT("."), ESearchCase::CaseSensitive);
					if (DotIndex != INDEX_NONE)
					{
						CurrentMapPath = CurrentMapPath.Left(DotIndex);
					}
				}
				
				SessionSettings.Set(FName(TEXT("MAPNAME")), CurrentMapPath, EOnlineDataAdvertisementType::ViaOnlineService);
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Storing map path in session settings: %s"), *CurrentMapPath);
			}
			
			// CRITICAL: Determine the correct session name based on bUseLobbiesIfAvailable
			// When bUseLobbiesIfAvailable = true: use NAME_PartySession for both Steam and EOS (lobby)
			// When bUseLobbiesIfAvailable = false: use NAME_GameSession for both Steam and EOS (listen server session)
			FString SubsystemName = OnlineSub->GetSubsystemName().ToString();
			FName SessionNameToUse;
			
			if (SessionSettings.bUseLobbiesIfAvailable)
			{
				// Creating a lobby - use PartySession for both Steam and EOS
				SessionNameToUse = NAME_PartySession;
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Creating lobby (bUseLobbiesIfAvailable=true), using NAME_PartySession for subsystem: %s"), *SubsystemName);
			}
			else
			{
				// Creating a listen server session - use GameSession for both Steam and EOS
				SessionNameToUse = NAME_GameSession;
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Creating listen server session (bUseLobbiesIfAvailable=false), using NAME_GameSession for subsystem: %s"), *SubsystemName);
			}
			
			// CRITICAL: Check if session already exists
			const FNamedOnlineSession* ExistingSession = SessionPtr->GetNamedSession(SessionNameToUse);
			if (ExistingSession != nullptr)
			{
				// Check if we're using Steam (SubsystemName already declared above)
				bool bIsSteam = SubsystemName == TEXT("Steam");
				
				// For Steam: Proceed with existing session (Steam doesn't allow 2 sessions at a time)
				if (bIsSteam)
				{
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Steam session '%s' already exists. Proceeding with existing session..."), *SessionNameToUse.ToString());
					
					// Check if session is in a valid state
					if (ExistingSession->SessionState == EOnlineSessionState::Pending || 
						ExistingSession->SessionState == EOnlineSessionState::Creating ||
						ExistingSession->SessionState == EOnlineSessionState::InProgress)
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Existing Steam session is in state: %d. Calling OnHostLobbySuccess."), (int32)ExistingSession->SessionState);
						
						// Proceed with existing session
						OnHostLobbySuccess();
						return;
					}
					else if (ExistingSession->SessionState == EOnlineSessionState::Ended || 
							 ExistingSession->SessionState == EOnlineSessionState::Destroying)
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Existing Steam session is in invalid state: %d. Destroying before recreate..."), (int32)ExistingSession->SessionState);
						// Fall through to destroy logic below
					}
					else
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Existing Steam session is in state: %d. Proceeding with existing session."), (int32)ExistingSession->SessionState);
						OnHostLobbySuccess();
						return;
					}
				}
				
				// For non-Steam or invalid Steam session state: Destroy before recreate
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HostLobby - Session '%s' already exists. Destroying before recreate..."), *SessionNameToUse.ToString());
				
				// Store settings for recreation after destroy
				PendingHostLobbySettings = SessionSettings;
				PendingHostLobbySessionName = SessionNameToUse; // Store the session name for recreation
				bPendingHostLobbyCreate = true;
				
				// Set up destroy completion delegate
				TWeakObjectPtr<AEML_LobbyController> WeakThis(this);
				FOnDestroySessionCompleteDelegate DestroyDelegate = FOnDestroySessionCompleteDelegate::CreateLambda(
					[WeakThis, SessionPtr](FName DestroyedSessionName, bool bWasSuccessful)
					{
						if (!WeakThis.IsValid())
						{
							return;
						}
						AEML_LobbyController* Controller = WeakThis.Get();
						Controller->HandleHostLobbyDestroyBeforeCreate(DestroyedSessionName, bWasSuccessful, SessionPtr);
					});
				
				PendingHostLobbyDestroyHandle = SessionPtr->AddOnDestroySessionCompleteDelegate_Handle(DestroyDelegate);
				
				// Destroy existing session - will trigger HandleHostLobbyDestroyBeforeCreate on completion
				if (!SessionPtr->DestroySession(SessionNameToUse))
				{
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: HostLobby - Failed to start destroying existing session '%s'"), *SessionNameToUse.ToString());
					SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(PendingHostLobbyDestroyHandle);
					bPendingHostLobbyCreate = false;
					OnHostLobbyFailed();
					return;
				}
				
				// Wait for destroy callback - CreateSession will be called in HandleHostLobbyDestroyBeforeCreate
				return;
			}
			
			// No existing session - proceed with direct creation
			PendingHostLobbySessionName = SessionNameToUse; // Store the session name for creation
			PerformHostLobbyCreateAfterDestroy(SessionPtr);
		}
	}
}

void AEML_LobbyController::PerformHostLobbyCreateAfterDestroy(IOnlineSessionPtr SessionPtr)
{
	FOnlineSessionSettings SessionSettings = PendingHostLobbySettings;
	
	// If no pending session, use current settings
	if (!bPendingHostLobbyCreate)
	{
		SessionSettings.bIsLANMatch = false;
		SessionSettings.bShouldAdvertise = bShouldAdvertise;
		SessionSettings.bUsesPresence = bUsesPresence;
		SessionSettings.NumPublicConnections = NumPublicConnections;
		SessionSettings.bIsDedicated = false;
		SessionSettings.bAllowInvites = bAllowInvites;
		SessionSettings.bUseLobbiesIfAvailable = true;
		SessionSettings.bUseLobbiesVoiceChatIfAvailable = bUseLobbiesVoiceChatIfAvailable;	
		SessionSettings.bAllowJoinInProgress = true;
		SessionSettings.bAllowJoinViaPresence = bAllowJoinViaPresence;
	}
	
	// Clear pending state
	bPendingHostLobbyCreate = false;
	
	// Get the session name that was determined in HostLobby()
	FName SessionNameToCreate = PendingHostLobbySessionName;
	if (SessionNameToCreate == NAME_None)
	{
		// Fallback: determine based on current subsystem
		if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
		{
			FString SubsystemName = OnlineSub->GetSubsystemName().ToString();
			if (SubsystemName == TEXT("Steam"))
			{
				SessionNameToCreate = NAME_PartySession;
			}
			else
			{
				SessionNameToCreate = NAME_GameSession;
			}
		}
		else
		{
			// Ultimate fallback
			SessionNameToCreate = NAME_PartySession;
		}
	}
	
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformHostLobbyCreateAfterDestroy - Creating session '%s'"), *SessionNameToCreate.ToString());
	
	TWeakObjectPtr<AEML_LobbyController> WeakThis(this);
	SessionPtr->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateLambda([WeakThis, SessionPtr](FName SessionName, bool bWasSuccessful)
	{
		if (!WeakThis.IsValid())
		{
			return;
		}

		AEML_LobbyController* Controller = WeakThis.Get();
		SessionPtr->ClearOnCreateSessionCompleteDelegates(Controller);

		if (bWasSuccessful)
		{
			if (!IsInGameThread())
			{
				AsyncTask(ENamedThreads::GameThread, [Controller, SessionName, bWasSuccessful]()
				{
					Controller->OnHostLobbySuccess();
				});
				return;
			}
			Controller->OnHostLobbySuccess();
		}
		else
		{
			Controller->OnHostLobbyFailed();
		}
	}));
	
	SessionPtr->CreateSession(0, SessionNameToCreate, SessionSettings);
}

void AEML_LobbyController::HandleHostLobbyDestroyBeforeCreate(FName DestroyedSessionName, bool bWasSuccessful, IOnlineSessionPtr SessionPtr)
{
	if (!SessionPtr)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: HandleHostLobbyDestroyBeforeCreate - SessionPtr is invalid"));
		bPendingHostLobbyCreate = false;
		OnHostLobbyFailed();
		return;
	}
	
	SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(PendingHostLobbyDestroyHandle);
	
	if (bWasSuccessful)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: HandleHostLobbyDestroyBeforeCreate - Session '%s' destroyed successfully. Creating new session..."), *DestroyedSessionName.ToString());
		
		// Wait one frame to ensure Steam has fully cleaned up the session
		// This prevents "session already exists" errors from Steam's internal state
		GetWorld()->GetTimerManager().SetTimerForNextTick([this, SessionPtr]()
		{
			PerformHostLobbyCreateAfterDestroy(SessionPtr);
		});
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: HandleHostLobbyDestroyBeforeCreate - Failed to destroy session '%s'"), *DestroyedSessionName.ToString());
		bPendingHostLobbyCreate = false;
		OnHostLobbyFailed();
	}
}


void AEML_LobbyController::OnHostLobbyFailed_Implementation()
{
}

void AEML_LobbyController::OnHostLobbySuccess_Implementation()
{
	if (!IsValid(this))
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	// CRITICAL: Auto-detect the currently open map and get its full path
	// This ensures we reopen the exact same map that's currently loaded when creating the lobby
	FString MapPath;
	FString MapName = World->GetMapName();
	
	// Method 1: Try to get the map path from the world's package name (most reliable)
	FString WorldPackageName = World->GetOutermost()->GetName();
	if (!WorldPackageName.IsEmpty())
	{
		// Get the full package path
		FString PackagePath = World->GetOutermost()->GetPathName();
		
		// Remove any .umap or .MapName suffixes
		// Package path format: "/Game/Path/To/Map.Map" or "/Game/Path/To/Map"
		if (PackagePath.Contains(TEXT(".")))
		{
			// Find the last dot by searching from the end of the string
			int32 LastDotIndex = INDEX_NONE;
			for (int32 i = PackagePath.Len() - 1; i >= 0; --i)
			{
				if (PackagePath[i] == TEXT('.'))
				{
					LastDotIndex = i;
					break;
				}
			}
			
			if (LastDotIndex != INDEX_NONE)
			{
				// Check if it's a .umap extension or .MapName format
				FString AfterDot = PackagePath.Mid(LastDotIndex + 1);
				if (AfterDot == TEXT("umap") || AfterDot == MapName)
				{
					MapPath = PackagePath.Left(LastDotIndex);
				}
				else
				{
					// It might be "/Package/Path.MapName" format
					MapPath = PackagePath.Left(LastDotIndex);
				}
			}
			else
			{
				MapPath = PackagePath;
			}
		}
		else
		{
			MapPath = PackagePath;
		}
		
		// Validate the path - should start with /Game/ or /Engine/ etc.
		if (!MapPath.StartsWith(TEXT("/")))
		{
			MapPath.Empty();
		}
	}
	
	// Method 2: If Method 1 failed, try using World->GetPathName()
	if (MapPath.IsEmpty())
	{
		FString WorldPath = World->GetPathName();
		if (!WorldPath.IsEmpty())
		{
			// Remove ":PersistentLevel" suffix
			WorldPath.RemoveFromEnd(TEXT(":PersistentLevel"));
			
			// Remove .MapName suffix if present
			if (WorldPath.Contains(TEXT(".")))
			{
				int32 DotIndex = WorldPath.Find(TEXT("."), ESearchCase::CaseSensitive);
				if (DotIndex != INDEX_NONE)
				{
					MapPath = WorldPath.Left(DotIndex);
				}
				else
				{
					MapPath = WorldPath;
				}
			}
			else
			{
				MapPath = WorldPath;
			}
		}
	}
	
	// Method 3: Fallback - construct from map name (less reliable but better than nothing)
	if (MapPath.IsEmpty() || !MapPath.StartsWith(TEXT("/")))
	{
		if (!MapName.IsEmpty())
		{
			// Try common map locations
			MapPath = FString::Printf(TEXT("/Game/Maps/%s"), *MapName);
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnHostLobbySuccess - Using fallback map path: %s"), *MapPath);
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnHostLobbySuccess - Could not determine current map path!"));
			return;
		}
	}
	
	// Final cleanup: Ensure no .umap or .MapName suffix remains, and remove any existing URL parameters
	if (MapPath.Contains(TEXT(".")))
	{
		int32 DotIndex = MapPath.Find(TEXT("."), ESearchCase::CaseSensitive);
		if (DotIndex != INDEX_NONE)
		{
			FString AfterDot = MapPath.Mid(DotIndex + 1);
			// If it's .umap or matches the map name, remove it
			if (AfterDot == TEXT("umap") || AfterDot == MapName)
			{
				MapPath = MapPath.Left(DotIndex);
			}
		}
	}
	
	// Remove any existing URL parameters (like ?listen, ?game, etc.) to avoid double ??
	if (MapPath.Contains(TEXT("?")))
	{
		int32 QuestionIndex = MapPath.Find(TEXT("?"), ESearchCase::CaseSensitive);
		if (QuestionIndex != INDEX_NONE)
		{
			MapPath = MapPath.Left(QuestionIndex);
		}
	}
	
	// Normalize to a deterministic project map path to avoid duplicate short-name collisions
	MapPath = EML_NormalizeMatchMapPath(MapPath);

	// Check which subsystem we're using
	const IOnlineSubsystem* OnlineSub = GetSelectedOnlineSubsystem();
	FString SubsystemName = OnlineSub ? OnlineSub->GetSubsystemName().ToString() : TEXT("Unknown");
	
	// CRITICAL: Both EOS and Steam require ?listen when hosting a lobby/session
	// The host must run as a listen server for clients to connect, regardless of whether it's a lobby or session
	bool bNeedsListen = true;
	FString ListenParam = TEXT("?listen");
	
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnHostLobbySuccess - Auto-detected current map: '%s' (MapName: '%s'). Subsystem: %s. Always using ?listen for hosting. Scheduling reopen in 2 seconds."), 
		*MapPath, *MapName, *SubsystemName);
	
	// Schedule the map open with a 2 second delay (matching user's previous request)
	FTimerHandle MapOpenTimerHandle;
	FTimerDelegate MapOpenDelegate;
	MapOpenDelegate.BindLambda([this, MapName, MapPath, SubsystemName, bNeedsListen, ListenParam]()
	{
		if (MapPath.IsEmpty())
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnHostLobbySuccess - MapPath is empty, cannot reopen map"));
			return;
		}
		
		// Always use fully-qualified package path for deterministic map resolution.
		FString Command = FString::Printf(TEXT("open %s%s"), *MapPath, *ListenParam);
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnHostLobbySuccess - Reopening map '%s' (MapName: '%s') with command: '%s' (Subsystem: %s)"), 
			*MapPath, *MapName, *Command, *SubsystemName);
		ConsoleCommand(Command);
	});
	
	World->GetTimerManager().SetTimer(MapOpenTimerHandle, MapOpenDelegate, 2.0f, false);
}


void AEML_LobbyController::ReadyToHostLobby()
{
	// Match Ultimate Multiplayer Lobby pattern
	if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
	{
		if(IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
		{
			// Check if PartySession already exists
			if(FOnlineSession* SessionInfo = SessionPtr->GetNamedSession(NAME_PartySession))
			{
				// Session exists - register invite delegate
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ReadyToHostLobby - PartySession exists, registering invite delegate"));
				SessionPtr->OnSessionUserInviteAcceptedDelegates.AddUObject(this, &AEML_LobbyController::OnSessionUserInviteAccepted);
			}
			else
			{
				// No session exists
				if(HasAuthority())
				{
					// Server - create the session
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ReadyToHostLobby - No session exists, hosting lobby"));
					HostLobby();
				}
				else
				{
					// Client - register invite delegate
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ReadyToHostLobby - Client, registering invite delegate"));
					SessionPtr->OnSessionUserInviteAcceptedDelegates.AddUObject(this, &AEML_LobbyController::OnSessionUserInviteAccepted);
				}
			}
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: ReadyToHostLobby - Session interface is null"));
		}
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: ReadyToHostLobby - Online subsystem is null"));
	}
}

void AEML_LobbyController::KickPlayerFromLobby(AEML_LobbyController* ControllerRef)
{
	if(HasAuthority())
	{
		if(ControllerRef)
		{
			ControllerRef->ClientKickPlayer();
		}
	}
}

void AEML_LobbyController::ClientKickPlayer_Implementation()
{
	// CRITICAL: This function is called when a player is kicked from the lobby.
	// We MUST NOT destroy the session here as it would disconnect all other players.
	// Instead, the kicked player should just disconnect and return to main menu.
	// The session should remain active for other players.

	// Ensure the controller is valid
	if (!IsValid(this))
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("ClientKickPlayer: Controller is invalid."));
		return;
	}

	// Ensure the world context is valid
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("ClientKickPlayer: GetWorld() returned null."));
		return;
	}

	if (IsLocalController())
	{
		// SAFETY: Do NOT destroy session - it would disconnect all players
		// Instead, just disconnect this client and return to main menu
		// Use ServerTravel to return to main menu (not OpenLevel which is forbidden)
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("ClientKickPlayer: Player kicked - returning to main menu WITHOUT destroying session (session must remain for other players)"));
		
		// Travel to main menu - this will disconnect the client without destroying the session
		// The session will remain active for other players
		FString MainMenuMap = TEXT("/Game/MainMenu"); // Adjust this path to your main menu map
		ClientTravel(MainMenuMap, ETravelType::TRAVEL_Absolute);
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("ClientKickPlayer: Not the local controller."));
	}
}


void AEML_LobbyController::BeginPlay()
{
	Super::BeginPlay();
	ApplyPendingDisplayNameIfNeeded();
	
	// Initialize invite processing guard
	bProcessingInvite = false;
	
	// Auto-detect and set the correct subsystem flag based on DefaultEngine.ini configuration
	// This ensures the checkbox selection matches the actual default subsystem
	if (IOnlineSubsystem* DefaultSubsystem = Online::GetSubsystem(GetWorld()))
	{
		FString DefaultSubsystemName = DefaultSubsystem->GetSubsystemName().ToString();
		
		// If default is Steam, ensure bUseSteam is set and bUseEOS is cleared
		if (DefaultSubsystemName.Contains(TEXT("Steam"), ESearchCase::IgnoreCase))
		{
			if (!bUseSteam || bUseEOS)
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Auto-correcting subsystem flags - Default is Steam, setting bUseSteam=true, bUseEOS=false"));
				bUseSteam = true;
				bUseEOS = false;
			}
		}
		// If default is EOS/EOK, ensure bUseEOS is set and bUseSteam is cleared
		else if (DefaultSubsystemName.Contains(TEXT("EOS"), ESearchCase::IgnoreCase) || 
		         DefaultSubsystemName.Contains(TEXT("EOK"), ESearchCase::IgnoreCase))
		{
			if (!bUseEOS || bUseSteam)
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Auto-correcting subsystem flags - Default is EOS/EOK, setting bUseEOS=true, bUseSteam=false"));
				bUseEOS = true;
				bUseSteam = false;
			}
		}
	}
	
	// Check for Steam lobby invite via command line (when game is launched from Steam invite)
	FString CommandLine = FCommandLine::Get();
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: BeginPlay - Command line: %s"), *CommandLine);
	
	if (CommandLine.Contains(TEXT("+connect_lobby"), ESearchCase::IgnoreCase))
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: BeginPlay - Found +connect_lobby in command line! Steam invite detected."));
		
		// Parse the lobby ID from command line
		TArray<FString> CommandLineArgs;
		CommandLine.ParseIntoArray(CommandLineArgs, TEXT(" "), true);
		
		int32 ConnectLobbyIndex = CommandLineArgs.Find(TEXT("+connect_lobby"));
		if (ConnectLobbyIndex != INDEX_NONE && ConnectLobbyIndex + 1 < CommandLineArgs.Num())
		{
			FString LobbyIdString = CommandLineArgs[ConnectLobbyIndex + 1];
			LobbyIdString = LobbyIdString.Replace(TEXT("\""), TEXT(""));
			LobbyIdString = LobbyIdString.Replace(TEXT("'"), TEXT(""));
			
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: BeginPlay - Steam lobby ID from command line: %s"), *LobbyIdString);
			
			// Try to join the lobby using FindSessionById or by triggering a search
			// For now, we'll rely on the delegate to handle it, but this shows the invite was detected
		}
	}
	
	// Register invite delegate early in BeginPlay as a backup
	// This ensures invites work even if ReadyToHostLobby hasn't been called yet
	if(IOnlineSubsystem* OnlineSub = const_cast<IOnlineSubsystem*>(GetSelectedOnlineSubsystem()))
	{
		if(IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
		{
			// Clear any existing delegate first
			if (OnSessionUserInviteAcceptedHandle.IsValid())
			{
				SessionPtr->ClearOnSessionUserInviteAcceptedDelegate_Handle(OnSessionUserInviteAcceptedHandle);
				OnSessionUserInviteAcceptedHandle.Reset();
			}
			
			// Register invite delegate
			OnSessionUserInviteAcceptedHandle = SessionPtr->AddOnSessionUserInviteAcceptedDelegate_Handle(
				FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &AEML_LobbyController::OnSessionUserInviteAccepted));
			
			if (OnSessionUserInviteAcceptedHandle.IsValid())
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: BeginPlay - Invite delegate registered successfully"));
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: BeginPlay - Failed to register invite delegate!"));
			}
		}
	}
	
	if(IsLocalController())
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), ACineCameraActor::StaticClass(), TEXT("LobbyCamera"), FoundActors);
		if(FoundActors.Num() > 0)
		{
			ACineCameraActor* CameraActor = Cast<ACineCameraActor>(FoundActors[0]);
			SetViewTarget(CameraActor);
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("No Camera Actor Found. Please add a CineCameraActor to the level with the tag 'LobbyCamera'"));
		}
		SetInputMode(FInputModeUIOnly());
		bShowMouseCursor = true;
	}
}

void AEML_LobbyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ApplyPendingDisplayNameIfNeeded();
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), ACineCameraActor::StaticClass(), TEXT("LobbyCamera"), FoundActors);
	if(FoundActors.Num() > 0)
	{
		ACineCameraActor* CameraActor = Cast<ACineCameraActor>(FoundActors[0]);
		SetViewTarget(CameraActor);  
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("No Camera Actor Found. Please add a CineCameraActor to the level with the tag 'LobbyCamera'"));
	}
	SetInputMode(FInputModeUIOnly());
	bShowMouseCursor = true;
}

void AEML_LobbyController::OnUnPossess()
{
	Super::OnUnPossess();
	if(HasAuthority() && GetPawn())
	{
		GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), GetPawn()->GetActorLocation(), GetPawn()->GetActorRotation());
	}
	Super::OnUnPossess();
}

void AEML_LobbyController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (OnSessionUserInviteAcceptedHandle.IsValid())
	{
		if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
		{
			if (IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
			{
				SessionPtr->ClearOnSessionUserInviteAcceptedDelegate_Handle(OnSessionUserInviteAcceptedHandle);
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: EndPlay - Cleared invite delegate"));
			}
		}
		OnSessionUserInviteAcceptedHandle.Reset();
	}
	
	// Clear invite-related delegate handles
	if (OnInviteAcceptedDestroyHandle.IsValid())
	{
		if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
		{
			if (IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
			{
				SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(OnInviteAcceptedDestroyHandle);
			}
		}
		OnInviteAcceptedDestroyHandle.Reset();
	}
	
	if (OnInviteAcceptedJoinHandle.IsValid())
	{
		if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
		{
			if (IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
			{
				SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(OnInviteAcceptedJoinHandle);
			}
		}
		OnInviteAcceptedJoinHandle.Reset();
	}
	
	if (OnMatchmakingJoinHandle.IsValid())
	{
		if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
		{
			if (IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
			{
				SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(OnMatchmakingJoinHandle);
			}
		}
		OnMatchmakingJoinHandle.Reset();
	}
	
	Super::EndPlay(EndPlayReason);
}

void AEML_LobbyController::OnSessionUserInviteAccepted(bool bWasSuccesful, int32 ControllerId,
	TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& InviteResult)
{
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ========== INVITE ACCEPTED =========="));
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted called - bWasSuccessful: %d, ControllerId: %d"), bWasSuccesful ? 1 : 0, ControllerId);
	
	// Guard against double processing
	if (bProcessingInvite)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - Already processing an invite, ignoring duplicate"));
		return;
	}
	
	if(!bWasSuccesful)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnSessionUserInviteAccepted - Invite was not successful"));
		return;
	}
	
	// Set guard flag
	bProcessingInvite = true;

	// Use TWeakObjectPtr for safety in lambdas
	TWeakObjectPtr<AEML_LobbyController> WeakThis(this);
	
	if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
	{
		if(IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
		{
			// CRITICAL: According to Steam documentation, invites should ALWAYS join the LOBBY (PartySession)
			// Lobbies are temporary chat rooms where users gather BEFORE starting the game
			// The GameSession is created later when matchmaking starts or host starts the game
			// Users join the lobby first, then travel together to the game session
			FString SubsystemName = OnlineSub->GetSubsystemName().ToString();
			FName SessionNameToUse = NAME_PartySession; // Always use PartySession for invites
			
			// For Steam, ALL invites should join the lobby (PartySession), not GameSession
			// The GameSession is only created when matchmaking completes or host starts the game
			if (SubsystemName == TEXT("Steam"))
			{
				SessionNameToUse = NAME_PartySession;
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - Steam: All invites join lobby (PartySession), not GameSession"));
			}
			else
			{
				// For EOS and other subsystems, determine from invite result
				if (InviteResult.Session.SessionSettings.bUseLobbiesIfAvailable)
				{
					SessionNameToUse = NAME_PartySession;
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - EOS: Invite is for lobby session, using NAME_PartySession"));
				}
				else
				{
					SessionNameToUse = NAME_GameSession;
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - EOS: Invite is for game session, using NAME_GameSession"));
				}
			}
			
			// Step 1: Check if the session with the determined name exists
			const FNamedOnlineSession* ExistingSession = SessionPtr->GetNamedSession(SessionNameToUse);
			
			if (ExistingSession != nullptr)
			{
				// Step 2: Session exists - destroy it first
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - Session '%s' exists, destroying before join"), *SessionNameToUse.ToString());
					
					// Set up destroy completion delegate
					FOnDestroySessionCompleteDelegate DestroyDelegate = FOnDestroySessionCompleteDelegate::CreateLambda(
					[WeakThis, SessionPtr, InviteResult, SessionNameToUse](FName SessionName, bool bWasSuccessful)
					{
						if (!WeakThis.IsValid())
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - Controller invalidated during destroy"));
							return;
						}
						
						if (!bWasSuccessful)
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnSessionUserInviteAccepted - Failed to destroy session '%s'"), *SessionName.ToString());
							WeakThis->bProcessingInvite = false; // Reset guard on error
							return;
						}
						
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - Session '%s' destroyed successfully, scheduling join with delay"), *SessionName.ToString());
						
						// Step 3: Add a small delay using SetTimerForNextTick (crucial for Steam state updates)
						UWorld* World = WeakThis->GetWorld();
						if (!World)
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnSessionUserInviteAccepted - World is null after destroy"));
							return;
						}
						
						World->GetTimerManager().SetTimerForNextTick([WeakThis, SessionPtr, InviteResult, SessionNameToUse]()
						{
							if (!WeakThis.IsValid())
							{
								UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - Controller invalidated during timer delay"));
								return;
							}
							
							// Execute join logic with the correct session name
							WeakThis->ExecuteJoinSessionFromInvite(SessionPtr, InviteResult, SessionNameToUse);
						});
					});
				
				// Store the delegate handle
				OnInviteAcceptedDestroyHandle = SessionPtr->AddOnDestroySessionCompleteDelegate_Handle(DestroyDelegate);
				
				// Destroy the existing session
				if (!SessionPtr->DestroySession(SessionNameToUse))
				{
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnSessionUserInviteAccepted - Failed to start destroying session '%s'"), *SessionNameToUse.ToString());
					SessionPtr->ClearOnDestroySessionCompleteDelegate_Handle(OnInviteAcceptedDestroyHandle);
					OnInviteAcceptedDestroyHandle.Reset();
					bProcessingInvite = false; // Reset guard on error
					}
				}
				else
				{
				// Step 3: No session exists - execute join logic immediately
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnSessionUserInviteAccepted - No session '%s' exists, joining immediately"), *SessionNameToUse.ToString());
				ExecuteJoinSessionFromInvite(SessionPtr, InviteResult, SessionNameToUse);
			}
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnSessionUserInviteAccepted - Session interface is null"));
			bProcessingInvite = false; // Reset guard on error
		}
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: OnSessionUserInviteAccepted - Online subsystem is null"));
		bProcessingInvite = false; // Reset guard on error
	}
}

void AEML_LobbyController::ExecuteJoinSessionFromInvite(IOnlineSessionPtr SessionPtr, const FOnlineSessionSearchResult& InviteResult, FName SessionNameToUse)
{
	if (!IsValid(this))
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: ExecuteJoinSessionFromInvite - Controller is invalid"));
		return;
	}
	
	// Use TWeakObjectPtr for safety in lambdas
	TWeakObjectPtr<AEML_LobbyController> WeakThis(this);
	
	// Step 4: Join Logic
	// Clear existing join delegates first
	if (OnInviteAcceptedJoinHandle.IsValid())
	{
		SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(OnInviteAcceptedJoinHandle);
		OnInviteAcceptedJoinHandle.Reset();
	}
	
	// Bind OnJoinSessionComplete
	FOnJoinSessionCompleteDelegate JoinDelegate = FOnJoinSessionCompleteDelegate::CreateLambda(
		[WeakThis, SessionPtr](FName JoinedSessionName, EOnJoinSessionCompleteResult::Type Result)
		{
			if (!WeakThis.IsValid())
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - Controller invalidated during join"));
				if (WeakThis.IsValid())
				{
					WeakThis->bProcessingInvite = false; // Reset guard
				}
				return;
			}
			
			if (Result == EOnJoinSessionCompleteResult::Success)
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - JoinSession SUCCESS, getting connect string and traveling"));
				
				// Get subsystem name to determine connection method
				FString SubsystemName;
				if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WeakThis->GetWorld()))
				{
					SubsystemName = OnlineSub->GetSubsystemName().ToString();
				}
				
				FString ConnectString;
				if (SessionPtr->GetResolvedConnectString(JoinedSessionName, ConnectString))
				{
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - ConnectString: %s, Subsystem: %s"), *ConnectString, *SubsystemName);
					
					// For Steam P2P, when JoinSession succeeds, the P2P connection is already established
					// The connect string format is: "steam.<SteamID>:<Port>"
					// CRITICAL: For Steam, we need to use ConsoleCommand with "open" to prevent Unreal from appending the map path
					// ClientTravel automatically appends the current map, but "open" command handles Steam connect strings correctly
					if (SubsystemName == TEXT("Steam"))
					{
						UWorld* World = WeakThis->GetWorld();
						if (World && WeakThis.IsValid() && WeakThis->IsLocalController())
						{
							// Clean the connect string - remove any accidentally appended map paths
							FString CleanConnectString = ConnectString;
							
							// Check if connect string accidentally includes a map path (shouldn't happen, but be safe)
							int32 SlashIndex = CleanConnectString.Find(TEXT("/"), ESearchCase::CaseSensitive);
							if (SlashIndex != INDEX_NONE)
							{
								// Extract just the connection part (steam.SteamID:Port)
								CleanConnectString = CleanConnectString.Left(SlashIndex);
								UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - Steam: Removed map path from connect string, using: %s"), *CleanConnectString);
							}
							
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - Steam: Using connect string directly: %s"), *CleanConnectString);
							
							// CRITICAL: For Steam Sockets, we must use ConsoleCommand("open ...") instead of ClientTravel
							// ClientTravel appends the current map path even with TRAVEL_Absolute
							// The "open" command properly handles Steam Sockets network URLs without modifying them
							FTimerHandle TravelTimerHandle;
							World->GetTimerManager().SetTimer(TravelTimerHandle, [WeakThis, CleanConnectString]()
							{
								if (WeakThis.IsValid() && WeakThis->IsLocalController())
								{
									UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - Steam: Executing open command with connect string: %s"), *CleanConnectString);
									// Use ConsoleCommand with "open" to properly handle Steam Sockets network URLs
									// This prevents Unreal from appending the map path
									WeakThis->ConsoleCommand(FString::Printf(TEXT("open %s"), *CleanConnectString), true);
									// Reset guard after travel is initiated
									WeakThis->bProcessingInvite = false;
								}
							}, 0.1f, false);
						}
						else
						{
							WeakThis->bProcessingInvite = false; // Reset guard on error
						}
					}
					else
					{
						// For EOS and other subsystems, use connect string directly
						if (WeakThis.IsValid() && WeakThis->IsLocalController())
						{
							WeakThis->ClientTravel(ConnectString, ETravelType::TRAVEL_Absolute);
							WeakThis->bProcessingInvite = false; // Reset guard after travel
						}
						else
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: ExecuteJoinSessionFromInvite - Controller is invalid or not local"));
							WeakThis->bProcessingInvite = false; // Reset guard on error
						}
					}
				}
				else
				{
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: ExecuteJoinSessionFromInvite - Failed to get connect string for session %s"), *JoinedSessionName.ToString());
					WeakThis->bProcessingInvite = false; // Reset guard on error
				}
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: ExecuteJoinSessionFromInvite - JoinSession FAILED with result: %d"), (int32)Result);
				WeakThis->bProcessingInvite = false; // Reset guard on error
			}
		});

	// Store the delegate handle
	OnInviteAcceptedJoinHandle = SessionPtr->AddOnJoinSessionCompleteDelegate_Handle(JoinDelegate);

	// Call JoinSession with the correct session name (matching what the host used)
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: ExecuteJoinSessionFromInvite - Calling JoinSession with session name: '%s' (bUseLobbiesIfAvailable=%d)"), 
		*SessionNameToUse.ToString(), InviteResult.Session.SessionSettings.bUseLobbiesIfAvailable ? 1 : 0);
	SessionPtr->JoinSession(0, SessionNameToUse, InviteResult);
}

void AEML_LobbyController::TravelToMatch(const FBlueprintSessionResult& SessionResult, const FString& GameMapPath)
{
	if (HasAuthority())
	{
		// Server - handle travel directly
		TravelToMatchInternal(SessionResult, GameMapPath);
	}
	else
	{
		// Client - call server RPC
		ServerTravelToMatch(SessionResult, GameMapPath);
	}
}

void AEML_LobbyController::ServerTravelToMatch_Implementation(const FBlueprintSessionResult& SessionResult, const FString& GameMapPath)
{
	// Server handles the travel
	TravelToMatchInternal(SessionResult, GameMapPath);
}

void AEML_LobbyController::TravelToMatchInternal(const FBlueprintSessionResult& SessionResult, const FString& GameMapPath)
{
	if (!HasAuthority())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: TravelToMatchInternal - Must be called on server"));
					return;
				}

	UWorld* World = GetWorld();
	if (!World)
				{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: TravelToMatchInternal - World is null"));
					return;
				}

	// Use TWeakObjectPtr for safety in lambdas
	TWeakObjectPtr<AEML_LobbyController> WeakThis(this);
	
	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World))
	{
		if (IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
		{
			// CRITICAL: Matchmaking always uses NAME_GameSession
			// PartySession is destroyed before creating GameSession (for both Steam and EOS)
			FName MatchSessionName = NAME_GameSession;
			
			// Check if we need to join a found session, or if we're already in the created session
			const FNamedOnlineSession* ExistingGameSession = SessionPtr->GetNamedSession(MatchSessionName);
			
			if (SessionResult.OnlineResult.IsValid() && !ExistingGameSession)
			{
				// Session was found - need to join it first
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: TravelToMatchInternal - Joining found GameSession before travel"));
				
				// Clear existing join delegates
				if (OnMatchmakingJoinHandle.IsValid())
				{
					SessionPtr->ClearOnJoinSessionCompleteDelegate_Handle(OnMatchmakingJoinHandle);
					OnMatchmakingJoinHandle.Reset();
				}
				
				// Bind join completion delegate
				FOnJoinSessionCompleteDelegate JoinDelegate = FOnJoinSessionCompleteDelegate::CreateLambda(
					[WeakThis, SessionPtr, GameMapPath](FName JoinedSessionName, EOnJoinSessionCompleteResult::Type Result)
					{
						if (!WeakThis.IsValid())
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: TravelToMatchInternal - Controller invalidated during join"));
						return;
					}

						if (Result == EOnJoinSessionCompleteResult::Success)
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: TravelToMatchInternal - Joined GameSession successfully, traveling to match"));
							WeakThis->PerformMatchTravel(SessionPtr, GameMapPath);
						}
						else
						{
							UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: TravelToMatchInternal - Failed to join GameSession, result: %d"), (int32)Result);
						}
					});
				
				OnMatchmakingJoinHandle = SessionPtr->AddOnJoinSessionCompleteDelegate_Handle(JoinDelegate);
				
				// Join the found session
				SessionPtr->JoinSession(0, MatchSessionName, SessionResult.OnlineResult);
			}
			else if (ExistingGameSession)
			{
				// Session was created or already exists - travel directly
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: TravelToMatchInternal - GameSession already exists, traveling directly to match"));
				PerformMatchTravel(SessionPtr, GameMapPath);
					}
					else
					{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: TravelToMatchInternal - No GameSession found and SessionResult is invalid"));
					}
				}
				else
				{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: TravelToMatchInternal - Session interface is null"));
				}
			}
			else
			{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: TravelToMatchInternal - Online subsystem is null"));
	}
}

void AEML_LobbyController::PerformMatchTravel(IOnlineSessionPtr SessionPtr, const FString& GameMapPath)
{
	if (!HasAuthority())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: PerformMatchTravel - Must be called on server"));
		return;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: PerformMatchTravel - World is null"));
		return;
	}
	
	// CRITICAL: For Steam matchmaking, use PartySession (Steam doesn't allow 2 sessions)
	// For EOS matchmaking, use GameSession
	FName MatchSessionName;
	
	// Get subsystem name to check if we're using Steam
	FString SubsystemName = GetSelectedSubsystemName();
	if (SubsystemName.IsEmpty())
	{
		if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World))
		{
			SubsystemName = OnlineSub->GetSubsystemName().ToString();
		}
	}
	bool bIsSteam = SubsystemName == TEXT("Steam");
	
	// For Steam: Use PartySession for matchmaking
	// For EOS: Use GameSession for matchmaking
	if (bIsSteam)
	{
		MatchSessionName = NAME_PartySession;
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - Steam: Using PartySession for matchmaking travel"));
	}
	else
	{
		MatchSessionName = NAME_GameSession;
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - EOS: Using GameSession for matchmaking travel"));
	}
	
	// CRITICAL: For matchmaking travel, remove ?listen from GameMapPath if present
	// ?listen is only needed when creating a lobby, not when traveling to match (session is already created)
	FString CleanGameMapPath = GameMapPath;
	if (CleanGameMapPath.Contains(TEXT("?")))
	{
		int32 QuestionIndex = CleanGameMapPath.Find(TEXT("?"), ESearchCase::CaseSensitive);
		if (QuestionIndex != INDEX_NONE)
		{
			// Remove everything after ? (including ?listen)
			CleanGameMapPath = CleanGameMapPath.Left(QuestionIndex);
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - Removed ?listen from map path for matchmaking travel. Clean path: %s"), *CleanGameMapPath);
		}
	}

	const FString ResolvedGameMapPath = EML_NormalizeMatchMapPath(CleanGameMapPath);
	if (!ResolvedGameMapPath.Equals(CleanGameMapPath, ESearchCase::CaseSensitive))
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - Resolved map path from '%s' to '%s' to avoid ambiguous package selection"), *CleanGameMapPath, *ResolvedGameMapPath);
		CleanGameMapPath = ResolvedGameMapPath;
	}
	
	FString ConnectString;
	
	// Try to get connect string from GameSession (for both Steam and EOS)
	if (SessionPtr->GetResolvedConnectString(MatchSessionName, ConnectString))
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - Got connect string: %s"), *ConnectString);
		
		// CRITICAL: For Steam, travel with ?listen since we're using PartySession (same session as lobby)
		// The PartySession already has the listen socket, so we can use ?listen
		// For EOS, travel with connect string (can use ?listen if needed)
		if (bIsSteam)
		{
			// Steam: Travel with connect string and ?listen (PartySession is already active)
			FString TravelURL = FString::Printf(TEXT("%s?listen?%s"), *CleanGameMapPath, *ConnectString);
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - Steam: Traveling with connect string and ?listen (using PartySession): %s"), *TravelURL);
			World->ServerTravel(TravelURL, true, false);
		}
		else
		{
			// EOS: Travel with connect string (can use ?listen if needed)
			FString TravelURL = FString::Printf(TEXT("%s?%s"), *CleanGameMapPath, *ConnectString);
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - EOS: Traveling with connect string: %s"), *TravelURL);
			World->ServerTravel(TravelURL, false, false);
		}
	}
	else
	{
		// Fallback: Travel to map without connect string
		// For Steam, don't use ?listen to avoid socket conflict
		// For EOS, can use ?listen
		if (bIsSteam)
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - Steam: Could not get connect string, traveling without ?listen: %s"), *CleanGameMapPath);
			World->ServerTravel(CleanGameMapPath, true, false);
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PerformMatchTravel - EOS: Could not get connect string, traveling to map directly: %s"), *CleanGameMapPath);
			World->ServerTravel(CleanGameMapPath, false, false);
		}
	}
}

void AEML_LobbyController::ApplyPlayerDisplayNameInternal(const FString& InDisplayName)
{
	FString SanitizedName = InDisplayName;
	SanitizedName.TrimStartAndEndInline();
	constexpr int32 MaxNameCharacters = 32;
	if (SanitizedName.Len() > MaxNameCharacters)
	{
		SanitizedName.LeftInline(MaxNameCharacters, EAllowShrinking::No);
	}

	if (SanitizedName.IsEmpty())
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Ignoring empty display name."));
		return;
	}

	if (!PlayerState)
	{
		PendingPlayerDisplayName = SanitizedName;
		UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("EML: PlayerState not ready, caching display name '%s'"), *SanitizedName);
		return;
	}

	if (PlayerState->GetPlayerName().Equals(SanitizedName, ESearchCase::CaseSensitive))
	{
		PendingPlayerDisplayName.Reset();
		return;
	}

	PendingPlayerDisplayName.Reset();
	PlayerState->SetPlayerName(SanitizedName);
	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: Player display name set to '%s'"), *SanitizedName);
}

void AEML_LobbyController::ApplyPendingDisplayNameIfNeeded()
{
	if (!PendingPlayerDisplayName.IsEmpty() && PlayerState)
	{
		ApplyPlayerDisplayNameInternal(PendingPlayerDisplayName);
	}
}

