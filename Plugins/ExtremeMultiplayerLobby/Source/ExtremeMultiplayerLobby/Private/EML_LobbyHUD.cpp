// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "EML_LobbyHUD.h"
#include "ExtremeMultiplayerLobby.h"

#include "OnlineSessionSettings.h"
#include "OnlineSubsystemUtils.h"
#include "EML_LobbyController.h"
#include "EML_OnlineFunctions.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "GameFramework/OnlineReplStructs.h"

#if USING_ONLINESUBSYSTEMSTEAM
#include "steam/steam_api.h"
#endif

bool AEML_LobbyHUD::OnLoggedIn_Implementation()
{
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnLoggedIn called"));
	
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	
	FString CurrentMapName = World->GetMapName();
	if (!CurrentMapName.Contains(TEXT("Lobby"), ESearchCase::IgnoreCase) && 
		!CurrentMapName.Contains(TEXT("L_Lobby"), ESearchCase::IgnoreCase))
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnLoggedIn - Not in lobby map (current: %s), ignoring"), *CurrentMapName);
		return true;
	}
	
	FString LobbyId = TEXT("None");
	if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World))
	{
		if(IOnlineSessionPtr SessionPtr = OnlineSub->GetSessionInterface())
		{
			if(FOnlineSession* SessionInfo = SessionPtr->GetNamedSession(NAME_PartySession))
			{
				if(SessionInfo->SessionInfo.IsValid())
				{
					const FUniqueNetId& SessionIdRef = SessionInfo->SessionInfo->GetSessionId();
					if(SessionIdRef.IsValid())
					{
						LobbyId = SessionIdRef.ToString();
					}
					else
					{
						LobbyId = SessionInfo->SessionInfo->ToString();
					}
				}
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: PartySession exists - Lobby ID: %s"), *LobbyId);
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: No PartySession found - Lobby ID: %s"), *LobbyId);
			}
		}
	}
	
	// Always remove login progress widget if it exists
	if(LoginInProgressWidget)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Removing LoginInProgressWidget"));
		LoginInProgressWidget->RemoveFromParent();
		LoginInProgressWidget = nullptr;
	}
	
	// Try to get widget class from CDO if not set (for blueprint properties that might not be loaded yet)
	if(!LobbyMenuWidgetClass)
	{
		if(AEML_LobbyHUD* CDO = GetClass()->GetDefaultObject<AEML_LobbyHUD>())
		{
			LobbyMenuWidgetClass = CDO->LobbyMenuWidgetClass;
		}
	}
	
	// Create widget if class is set (silently skip if not using HUD widget)
	if(LobbyMenuWidgetClass)
	{
		if(!LobbyMenuWidget || !IsValid(LobbyMenuWidget) || !LobbyMenuWidget->IsInViewport())
		{
			// Remove invalid widget if it exists
			if(LobbyMenuWidget && (!IsValid(LobbyMenuWidget) || !LobbyMenuWidget->IsInViewport()))
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Removing invalid or hidden LobbyMenuWidget"));
				if(IsValid(LobbyMenuWidget))
				{
					LobbyMenuWidget->RemoveFromParent();
				}
				LobbyMenuWidget = nullptr;
			}
			// Create new widget
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Creating LobbyMenuWidget from class: %s"), *LobbyMenuWidgetClass->GetName());
			LobbyMenuWidget = CreateWidget<UUserWidget>(GetWorld(), LobbyMenuWidgetClass);
			if(LobbyMenuWidget)
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: LobbyMenuWidget created successfully, adding to viewport"));
				LobbyMenuWidget->AddToViewport();
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: LobbyMenuWidget added to viewport, IsInViewport: %d"), LobbyMenuWidget->IsInViewport());
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Failed to create LobbyMenuWidget"));
			}
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: LobbyMenuWidget already exists and is valid, skipping creation"));
		}
	}
	// Silently skip widget creation if LobbyMenuWidgetClass is not set (user is not using HUD widget)
	
	if(GetOwningPlayerController())
	{
		if(AEML_LobbyController* LobbyController = Cast<AEML_LobbyController>(GetOwningPlayerController()))
		{
			const FString Nickname = UEML_OnlineFunctions::GetPlayerNickname(this);
			if(!Nickname.IsEmpty())
			{
				if(LobbyController->HasAuthority())
				{
					LobbyController->ApplyPlayerDisplayName(Nickname);
				}
				else
				{
					LobbyController->ServerSetPlayerDisplayName(Nickname);
				}
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Display name unavailable, skipping player name update."));
			}
			FString MapNameCheck = World->GetMapName();
			if (MapNameCheck.Contains(TEXT("Lobby"), ESearchCase::IgnoreCase) || 
				MapNameCheck.Contains(TEXT("L_Lobby"), ESearchCase::IgnoreCase))
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Calling ReadyToHostLobby from OnLoggedIn"));
				LobbyController->ReadyToHostLobby();
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnLoggedIn - Map check failed (%s), blocking ReadyToHostLobby"), *MapNameCheck);
			}
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: PlayerController is not AEML_LobbyController"));
		}
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: GetOwningPlayerController() returned null"));
	}
	return true;
}

bool AEML_LobbyHUD::OnLoggedOut_Implementation()
{
	return false;
}

bool AEML_LobbyHUD::OnLoginFailed_Implementation()
{
	return false;
}

bool AEML_LobbyHUD::OnLoginProcessStarted_Implementation()
{
	if(LoginInProgressWidgetClass)
	{
		LoginInProgressWidget = CreateWidget<UUserWidget>(GetWorld(), LoginInProgressWidgetClass);
		if(LoginInProgressWidget)
		{
			LoginInProgressWidget->AddToViewport();
		}
	}
	if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
	{
		if(IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			Identity->AutoLogin(0);
		}
	}
	return true;
}

bool AEML_LobbyHUD::OnManualLoginRequired_Implementation()
{
	if(LoginInProgressWidgetClass)
	{
		LoginInProgressWidget = CreateWidget<UUserWidget>(GetWorld(), LoginInProgressWidgetClass);
		if(LoginInProgressWidget)
		{
			LoginInProgressWidget->AddToViewport();
			return true;
		}
	}
	return false;
}

void AEML_LobbyHUD::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: LobbyHUD BeginPlay called"));
	
	// Set up login completion delegate
	if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
	{
		if(IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Setting up login completion delegate"));
			OnLoginCompleteDelegateHandle = Identity->AddOnLoginCompleteDelegate_Handle(0, FOnLoginCompleteDelegate::CreateUObject(this, &AEML_LobbyHUD::OnLoginComplete));
		}
		
		// Set up friends change delegate for real-time friend status updates
		// When friends' presence changes, this will fire and we can update the UI
		if(IOnlineFriendsPtr Friends = OnlineSub->GetFriendsInterface())
		{
			OnFriendsChangeDelegateHandle = Friends->AddOnFriendsChangeDelegate_Handle(0,
				FOnFriendsChangeDelegate::CreateUObject(this, &AEML_LobbyHUD::OnFriendsChange));
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Setting up OnFriendsChange delegate for real-time presence updates"));
		}
	}
	
	// Note: Don't create widget in BeginPlay when session exists - wait for OnLoggedIn() to be called
	// This ensures the user is logged in and the widget class is properly loaded
	
	if(UEML_OnlineFunctions::IsLoggedIn(this))
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Already logged in at BeginPlay, calling OnLoggedIn"));
		OnLoggedIn();
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Not logged in at BeginPlay, starting login process"));
		if(bAutoLogin)
		{
			OnLoginProcessStarted();
		}
		else
		{
			OnManualLoginRequired();
		}
	}
}

void AEML_LobbyHUD::OnLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error)
{
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: OnLoginComplete delegate fired - LocalUserNum: %d, Success: %d, Error: %s"), LocalUserNum, bWasSuccessful, *Error);
	if(bWasSuccessful)
	{
		// Set presence to Online/In Menu immediately after successful login
		if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
		{
			if(IOnlinePresencePtr Presence = OnlineSub->GetPresenceInterface())
			{
				FOnlineUserPresenceStatus PresenceStatus;
				PresenceStatus.State = EOnlinePresenceState::Online;
				PresenceStatus.StatusStr = TEXT("In Menu");
				
				FUniqueNetIdPtr LocalUserId = OnlineSub->GetIdentityInterface()->GetUniquePlayerId(LocalUserNum);
				if(LocalUserId.IsValid())
				{
					Presence->SetPresence(*LocalUserId, PresenceStatus, IOnlinePresence::FOnPresenceTaskCompleteDelegate::CreateUObject(
						this, &AEML_LobbyHUD::OnSetPresenceComplete));
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: SetPresence called - State: Online, Status: In Menu"));
				}
				else
				{
					UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Failed to get LocalUserId for SetPresence"));
				}
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Presence interface not available, skipping SetPresence"));
			}
		}
		
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: Login successful, calling OnLoggedIn"));
		OnLoggedIn();
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: Login failed: %s"), *Error);
		OnLoginFailed();
	}
}

void AEML_LobbyHUD::OnSetPresenceComplete(const FUniqueNetId& UserId, bool bWasSuccessful)
{
	if(bWasSuccessful)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: SetPresence completed successfully for user: %s"), *UserId.ToDebugString());
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EML: SetPresence failed for user: %s"), *UserId.ToDebugString());
	}
}

void AEML_LobbyHUD::OnFriendsChange()
{
	UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: OnFriendsChange - Friend presence or status changed, querying updated presence"));
	
	if(IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
	{
		bool bIsSteam = (OnlineSub->GetSubsystemName() == TEXT("Steam"));
		
		if(IOnlineFriendsPtr Friends = OnlineSub->GetFriendsInterface())
		{
			TArray< TSharedRef<FOnlineFriend> > FriendList;
			if(Friends->GetFriendsList(0, TEXT("default"), FriendList))
			{
				for(const auto& Friend : FriendList)
				{
					EOnlinePresenceState::Type PresenceState = EOnlinePresenceState::Offline;
					FString StatusStr = TEXT("Offline");
					bool bIsOnline = false;
					
					FUniqueNetIdPtr FriendId = Friend->GetUserId();
					if(!FriendId.IsValid())
					{
						continue;
					}

					FUniqueNetIdRepl FriendIdRepl(FriendId);
					
					if (!bIsSteam)
					{
						const FOnlineUserPresence& FriendPresence = Friend->GetPresence();
						PresenceState = FriendPresence.Status.State;
						StatusStr = FriendPresence.Status.StatusStr;
						bIsOnline = (PresenceState == EOnlinePresenceState::Online || 
									PresenceState == EOnlinePresenceState::Away || 
									PresenceState == EOnlinePresenceState::ExtendedAway || 
									PresenceState == EOnlinePresenceState::DoNotDisturb);
					}
#if USING_STEAM
					else
					{
						if (SteamAPI_IsSteamRunning())
						{
							ISteamFriends* SteamFriendsPtr = SteamFriends();
							if (SteamFriendsPtr)
							{
								FString UniqueNetIdString = FriendIdRepl.GetUniqueNetId().Get()->ToString();
								uint64 SteamID64 = FCString::Atoi64(*UniqueNetIdString);
								CSteamID FriendSteamID(SteamID64);
								EPersonaState PersonaState = SteamFriendsPtr->GetFriendPersonaState(FriendSteamID);

								switch (PersonaState)
								{
								case k_EPersonaStateOnline:
								case k_EPersonaStateAway:
								case k_EPersonaStateBusy:
								case k_EPersonaStateLookingToPlay:
								case k_EPersonaStateLookingToTrade:
									bIsOnline = true;
									PresenceState = EOnlinePresenceState::Online;
									if (PersonaState == k_EPersonaStateAway)
									{
										StatusStr = TEXT("Away");
									}
									else if (PersonaState == k_EPersonaStateBusy)
									{
										StatusStr = TEXT("Busy");
									}
									else
									{
										StatusStr = TEXT("Online");
									}
									break;
								case k_EPersonaStateOffline:
								case k_EPersonaStateSnooze:
								default:
									bIsOnline = false;
									PresenceState = EOnlinePresenceState::Offline;
									StatusStr = TEXT("Offline");
									break;
								}
							}
						}
					}
#endif
					
					OnFriendPresenceUpdated.Broadcast(FriendIdRepl, static_cast<int32>(PresenceState), StatusStr, bIsOnline);
					UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("EML: Broadcasted presence update for friend: %s (State: %d, Online: %d)"), 
						*Friend->GetDisplayName(), (int32)PresenceState, bIsOnline);
				}
			}
		}
	}
}

void AEML_LobbyHUD::BeginDestroy()
{
	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(GetWorld()))
	{
		if (IOnlineFriendsPtr Friends = OnlineSub->GetFriendsInterface())
		{
			if (OnFriendsChangeDelegateHandle.IsValid())
			{
				Friends->ClearOnFriendsChangeDelegate_Handle(0, OnFriendsChangeDelegateHandle);
				OnFriendsChangeDelegateHandle.Reset();
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: BeginDestroy - Cleared OnFriendsChange delegate"));
			}
		}

		if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			if (OnLoginCompleteDelegateHandle.IsValid())
			{
				Identity->ClearOnLoginCompleteDelegate_Handle(0, OnLoginCompleteDelegateHandle);
				OnLoginCompleteDelegateHandle.Reset();
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: BeginDestroy - Cleared OnLoginComplete delegate"));
			}
		}
	}

	UEML_OnlineFunctions::CleanupFriendsDelegates(this);

	Super::BeginDestroy();
}

