// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

// Implementation for Extreme Multiplayer Lobby online functionality
// Provides login, friends management, statistics, and e-commerce utilities

#include "../Public/EML_OnlineFunctions.h"
#include "ExtremeMultiplayerLobby.h"

// Log category is declared in ExtremeMultiplayerLobby.h and defined in ExtremeMultiplayerLobby.cpp

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

#include "Online.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemTypes.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineStatsInterface.h"
#include "Interfaces/OnlineLeaderboardInterface.h"
#include "Interfaces/OnlineAchievementsInterface.h"
#include "Interfaces/OnlineStoreInterfaceV2.h"
#include "Interfaces/OnlinePurchaseInterface.h"
#include "Interfaces/OnlineUserInterface.h"
#include "Runtime/Launch/Resources/Version.h" // ENGINE_MAJOR_VERSION / ENGINE_MINOR_VERSION
#include "Engine/Texture2D.h"
#include "Online/OnlineSessionNames.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ScopeLock.h"
#include "Containers/Map.h"

// Steam API includes (if available through OnlineSubsystemSteam)
#if USING_ONLINESUBSYSTEMSTEAM || USING_STEAM
#include "steam/steam_api.h"
#endif

// ---------------------------------------------------------------------------
// Basic identity helpers
// ---------------------------------------------------------------------------

bool UEML_OnlineFunctions::CheckLoginStatus(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return false;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			return Identity->GetLoginStatus(0) == ELoginStatus::LoggedIn;
		}
	}

	return false;
}

// Helper function to create Steam avatar texture from image data
static bool CreateSteamAvatarTextureFromData(int32 PictureHandle, uint32 Width, uint32 Height, UTexture2D*& OutTexture)
{
	if (Width == 0 || Height == 0)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Invalid avatar dimensions: %dx%d"), Width, Height);
		return false;
	}

	// Allocate buffer for RGBA data
	const int32 BufferSize = Width * Height * 4;
	TArray<uint8> AvatarBuffer;
	AvatarBuffer.SetNumUninitialized(BufferSize);

#if USING_ONLINESUBSYSTEMSTEAM || USING_STEAM
	ISteamUtils* SteamUtilsInterface = SteamUtils();
	if (!SteamUtilsInterface)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("SteamUtils interface is unavailable"));
		return false;
	}

	// Retrieve RGBA data from Steam
	if (!SteamUtilsInterface->GetImageRGBA(PictureHandle, AvatarBuffer.GetData(), BufferSize))
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Failed to retrieve Steam avatar image data"));
		return false;
	}
#else
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Steam avatar decode requested but Steam support is not compiled"));
	return false;
#endif

	// Create transient texture
	UTexture2D* AvatarTexture = UTexture2D::CreateTransient(Width, Height, PF_R8G8B8A8);
	if (!AvatarTexture)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("Failed to create transient texture for avatar"));
		return false;
	}

	// Copy data to texture mip
	uint8* MipData = static_cast<uint8*>(AvatarTexture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
	FMemory::Memcpy(MipData, AvatarBuffer.GetData(), BufferSize);
	AvatarTexture->GetPlatformData()->Mips[0].BulkData.Unlock();

	// Configure texture properties
	AvatarTexture->GetPlatformData()->SetNumSlices(1);
	AvatarTexture->NeverStream = true;
	AvatarTexture->UpdateResource();

	OutTexture = AvatarTexture;
	return true;
}

FString UEML_OnlineFunctions::GetPlayerNickname(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return FString();
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			return Identity->GetPlayerNickname(0);
		}
	}

	return FString();
}

// ---------------------------------------------------------------------------
// Friends list + presence (reader side)
// ---------------------------------------------------------------------------

// Synchronization for friends list updates to prevent concurrent calls
static bool bFriendsListUpdateInProgress = false;
static FCriticalSection FriendsListUpdateMutex;

// Map to track active ReadFriendsList calls per world context
struct FActiveFriendsListCall
{
	TWeakObjectPtr<UObject> WorldContext;
	IOnlineFriendsPtr Friends;
	FOnReadFriendsListComplete Delegate;
};

static TMap<UObject*, FActiveFriendsListCall> ActiveFriendsListCalls;
static FCriticalSection ActiveFriendsListCallsMutex;

#if USING_STEAM
static void GetSteamFriendPresence(const FUniqueNetIdRepl& UniqueNetId, bool& bOutIsOnline, FString& OutPresenceStatusStr, EOnlinePresenceState::Type& OutPresenceState)
{
	bOutIsOnline = false;
	OutPresenceStatusStr = TEXT("Offline");
	OutPresenceState = EOnlinePresenceState::Offline;

	if (!SteamAPI_IsSteamRunning())
	{
		return;
	}

	ISteamFriends* SteamFriendsPtr = SteamFriends();
	if (!SteamFriendsPtr)
	{
		return;
	}

	FString UniqueNetIdString = UniqueNetId.GetUniqueNetId().Get()->ToString();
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
		bOutIsOnline = true;
		OutPresenceState = EOnlinePresenceState::Online;
		if (PersonaState == k_EPersonaStateAway)
		{
			OutPresenceStatusStr = TEXT("Away");
		}
		else if (PersonaState == k_EPersonaStateBusy)
		{
			OutPresenceStatusStr = TEXT("Busy");
		}
		else
		{
			OutPresenceStatusStr = TEXT("Online");
		}
		break;
	case k_EPersonaStateOffline:
	case k_EPersonaStateSnooze:
	default:
		bOutIsOnline = false;
		OutPresenceState = EOnlinePresenceState::Offline;
		OutPresenceStatusStr = TEXT("Offline");
		break;
	}
}
#endif

static void ProcessFriendsListSafe(
	IOnlineFriendsPtr Friends,
	const TArray<TSharedRef<FOnlineFriend>>& FriendList,
	TArray<FEML_Friend>& OutResult,
	bool bIsSteam = false)
{
	OutResult.Reserve(FriendList.Num());

	// Transform online friends to our friend structure
	for (const TSharedRef<FOnlineFriend>& OnlineFriend : FriendList)
	{
		FEML_Friend ProcessedFriend;
		
		// Extract user identification first
		FUniqueNetIdPtr UserId = OnlineFriend->GetUserId();
		if (!UserId.IsValid())
		{
			FString DisplayName = OnlineFriend->GetDisplayName();
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("ProcessFriendsListSafe - Friend has invalid UniqueNetId, skipping: %s"), *DisplayName);
			continue;
		}

		ProcessedFriend.UniqueNetId = FUniqueNetIdRepl(UserId.ToSharedRef());

		// Determine online status and presence
		FString PresenceStatusText = TEXT("Offline");
		bool bFriendIsOnline = false;
		EOnlinePresenceState::Type PresenceState = EOnlinePresenceState::Offline;

		if (!bIsSteam)
		{
			const FOnlineUserPresence& UserPresence = OnlineFriend->GetPresence();
			bFriendIsOnline = UserPresence.bIsOnline;
			PresenceStatusText = UserPresence.Status.StatusStr;
			PresenceState = UserPresence.Status.State;
		}
#if USING_STEAM
		else
		{
			GetSteamFriendPresence(ProcessedFriend.UniqueNetId, bFriendIsOnline, PresenceStatusText, PresenceState);
		}
#endif

		// Set online status (matches new struct order)
		ProcessedFriend.bIsOnline = bFriendIsOnline;
		
		// Set display information
		ProcessedFriend.DisplayName = OnlineFriend->GetDisplayName();
		ProcessedFriend.RealName = OnlineFriend->GetRealName();
		ProcessedFriend.Presence = PresenceStatusText;

		OutResult.Add(ProcessedFriend);
	}
}

void UEML_OnlineFunctions::UpdateFriendsList(UObject* WorldContextObject, FEML_OnFriendsListRefreshed OnFriendsListRefreshed)
{
	TArray<FEML_Friend> EmptyResult;

	if (!WorldContextObject)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList - WorldContextObject is null"));
		OnFriendsListRefreshed.ExecuteIfBound(EmptyResult);
		return;
	}

	{
		FScopeLock Lock(&FriendsListUpdateMutex);
		if (bFriendsListUpdateInProgress)
		{
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("UpdateFriendsList - Update already in progress, skipping duplicate request"));
			OnFriendsListRefreshed.ExecuteIfBound(EmptyResult);
			return;
		}
		bFriendsListUpdateInProgress = true;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList - World is null"));
		{
			FScopeLock Lock(&FriendsListUpdateMutex);
			bFriendsListUpdateInProgress = false;
		}
		OnFriendsListRefreshed.ExecuteIfBound(EmptyResult);
		return;
	}

	IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World);
	if (!OnlineSub)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList - OnlineSubsystem is null"));
		{
			FScopeLock Lock(&FriendsListUpdateMutex);
			bFriendsListUpdateInProgress = false;
		}
		OnFriendsListRefreshed.ExecuteIfBound(EmptyResult);
		return;
	}

	IOnlineFriendsPtr FriendsInterface = OnlineSub->GetFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList - Friends interface is invalid"));
		{
			FScopeLock Lock(&FriendsListUpdateMutex);
			bFriendsListUpdateInProgress = false;
		}
		OnFriendsListRefreshed.ExecuteIfBound(EmptyResult);
		return;
	}

	IOnlineIdentityPtr IdentityInterface = OnlineSub->GetIdentityInterface();
	int32 LocalUserIndex = 0;
	if (IdentityInterface.IsValid())
	{
		FUniqueNetIdPtr LocalUserId = IdentityInterface->GetUniquePlayerId(LocalUserIndex);
		if (!LocalUserId.IsValid())
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList - No valid local user found"));
			{
				FScopeLock Lock(&FriendsListUpdateMutex);
				bFriendsListUpdateInProgress = false;
			}
			OnFriendsListRefreshed.ExecuteIfBound(EmptyResult);
			return;
		}
	}

	TWeakObjectPtr<UObject> WeakWorldContext = WorldContextObject;
	const bool bUsingSteamSubsystem = (OnlineSub->GetSubsystemName() == TEXT("Steam"));

	FOnReadFriendsListComplete UpdateDelegate;
	UpdateDelegate.BindLambda([FriendsInterface, OnFriendsListRefreshed, WeakWorldContext, LocalUserIndex, bUsingSteamSubsystem](int32 CallbackUserIndex, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr)
	{
		{
			FScopeLock Lock(&FriendsListUpdateMutex);
			bFriendsListUpdateInProgress = false;
		}

		TArray<FEML_Friend> ProcessedFriends;

		if (!WeakWorldContext.IsValid())
		{
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("UpdateFriendsList callback - WorldContextObject no longer valid"));
			return;
		}

		if (!FriendsInterface.IsValid())
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList callback - Friends interface invalid"));
			OnFriendsListRefreshed.ExecuteIfBound(ProcessedFriends);
			return;
		}

		if (!bWasSuccessful)
		{
			UE_LOG(LogExtremeMultiplayer, Error, TEXT("UpdateFriendsList - ReadFriendsList failed: %s"), *ErrorStr);
			OnFriendsListRefreshed.ExecuteIfBound(ProcessedFriends);
			return;
		}

		if (ListName.IsEmpty())
		{
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("UpdateFriendsList callback - ListName is empty"));
			OnFriendsListRefreshed.ExecuteIfBound(ProcessedFriends);
			return;
		}

		TArray<TSharedRef<FOnlineFriend>> OnlineFriendList;
		if (!FriendsInterface->GetFriendsList(CallbackUserIndex, ListName, OnlineFriendList))
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("UpdateFriendsList - GetFriendsList returned false"));
			OnFriendsListRefreshed.ExecuteIfBound(ProcessedFriends);
			return;
		}

		if (OnlineFriendList.Num() == 0)
		{
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("UpdateFriendsList - No friends found in list"));
			OnFriendsListRefreshed.ExecuteIfBound(ProcessedFriends);
			return;
		}

		ProcessFriendsListSafe(FriendsInterface, OnlineFriendList, ProcessedFriends, bUsingSteamSubsystem);

		if (WeakWorldContext.IsValid())
		{
			OnFriendsListRefreshed.ExecuteIfBound(ProcessedFriends);
		}

		{
			FScopeLock Lock(&ActiveFriendsListCallsMutex);
			ActiveFriendsListCalls.Remove(WeakWorldContext.Get());
		}
	});

	{
		FScopeLock Lock(&ActiveFriendsListCallsMutex);
		FActiveFriendsListCall& ActiveCall = ActiveFriendsListCalls.Add(WorldContextObject);
		ActiveCall.WorldContext = WeakWorldContext;
		ActiveCall.Friends = FriendsInterface;
		ActiveCall.Delegate = UpdateDelegate;
	}

	UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("UpdateFriendsList - Initiating ReadFriendsList for user %d"), LocalUserIndex);
	FriendsInterface->ReadFriendsList(LocalUserIndex, TEXT("default"), UpdateDelegate);
}

void UEML_OnlineFunctions::CleanupFriendsDelegates(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return;
	}

	{
		FScopeLock Lock(&ActiveFriendsListCallsMutex);
		ActiveFriendsListCalls.Remove(WorldContextObject);
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
			return;
		}

	IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World);
	if (!OnlineSub)
	{
		return;
	}

	IOnlineFriendsPtr Friends = OnlineSub->GetFriendsInterface();
	if (!Friends.IsValid())
	{
		return;
	}

	IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface();
	if (!Identity.IsValid())
	{
		return;
	}

	int32 LocalUserNum = 0;
	FUniqueNetIdPtr LocalUserId = Identity->GetUniquePlayerId(LocalUserNum);
	if (!LocalUserId.IsValid())
	{
		return;
	}

	UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("CleanupFriendsDelegates - Cleared pending ReadFriendsList calls for WorldContextObject"));
}

// ---------------------------------------------------------------------------
// Online identity helper (subsystem-agnostic)
// ---------------------------------------------------------------------------

void UEML_OnlineFunctions::EnsureEOSKitIdentityLoggedIn(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EnsureEOSKitIdentityLoggedIn - WorldContextObject is null"));
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		UE_LOG(LogExtremeMultiplayer, Error, TEXT("EnsureEOSKitIdentityLoggedIn - World is null"));
		return;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World))
	{
		if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			if (Identity->GetLoginStatus(0) == ELoginStatus::LoggedIn)
			{
				UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("EnsureEOSKitIdentityLoggedIn - already logged in"));
				return;
			}

			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("EnsureEOSKitIdentityLoggedIn - logging in with PersistentAuth"));
			FOnlineAccountCredentials Creds(TEXT("persistentauth"), TEXT(""), TEXT(""));
			Identity->Login(0, Creds);
		}
	}
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------

void UEML_OnlineFunctions::RetrievePlayerStatistics(UObject* WorldContextObject, const TArray<FString> StatNames, FEML_OnPlayerStatsRefreshed OnPlayerStatsRefreshed)
{
	TArray<FEML_PlayerStat> Empty;
	if (!WorldContextObject)
	{
		OnPlayerStatsRefreshed.ExecuteIfBound(Empty);
		return;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			if (IOnlineStatsPtr Stats = OnlineSub->GetStatsInterface())
			{
				TSharedPtr<const FUniqueNetId> UserId = Identity->GetUniquePlayerId(0);
				if (!UserId.IsValid())
				{
					OnPlayerStatsRefreshed.ExecuteIfBound(Empty);
					return;
				}

				TArray<TSharedRef<const FUniqueNetId>> Users;
				Users.Add(UserId.ToSharedRef());

				Stats->QueryStats(UserId.ToSharedRef(), Users, StatNames,
					FOnlineStatsQueryUsersStatsComplete::CreateLambda([OnPlayerStatsRefreshed](const FOnlineError& Result, const TArray<TSharedRef<const FOnlineStatsUserStats>>& UsersStats)
					{
						TArray<FEML_PlayerStat> Out;
						if (Result.WasSuccessful())
						{
							for (const TSharedRef<const FOnlineStatsUserStats>& UserStats : UsersStats)
							{
								for (const TPair<FString, FOnlineStatValue>& Pair : UserStats->Stats)
								{
									int32 Value = 0;
									Pair.Value.GetValue(Value);

									FEML_PlayerStat S;
									S.StatName = Pair.Key;
									S.StatValue = FString::FromInt(Value);
									Out.Add(S);
								}
							}
						}
						OnPlayerStatsRefreshed.ExecuteIfBound(Out);
					}));
				return;
			}
		}
	}

	OnPlayerStatsRefreshed.ExecuteIfBound(Empty);
}

void UEML_OnlineFunctions::UpdatePlayerStatistics(UObject* WorldContextObject, const FString& StatName, int32 StatValue)
{
	if (!WorldContextObject)
	{
		return;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
		{
			if (IOnlineStatsPtr Stats = OnlineSub->GetStatsInterface())
			{
				TSharedPtr<const FUniqueNetId> UserId = Identity->GetUniquePlayerId(0);
				if (!UserId.IsValid())
				{
					return;
				}

				FOnlineStatUpdate Update;
				FOnlineStatValue Value;
				Value.SetValue(StatValue);
				Update.Set(Value, FOnlineStatUpdate::EOnlineStatModificationType::Set);

				TArray<FOnlineStatsUserUpdatedStats> Updates;
				FOnlineStatsUserUpdatedStats UserStats(UserId.ToSharedRef());
				UserStats.Stats.Add(StatName, Update);
				Updates.Add(UserStats);

				Stats->UpdateStats(UserId.ToSharedRef(), Updates,
					FOnlineStatsUpdateStatsComplete::CreateLambda([](const FOnlineError& Result)
					{
						UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("UpdatePlayerStatistics - %s"), *Result.ToLogString());
					}));
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Invites / friends mapping helpers
// ---------------------------------------------------------------------------

void UEML_OnlineFunctions::InviteUserToGame(UObject* WorldContextObject, const FEML_Friend& Friend)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return;
	}

	if (!Friend.UniqueNetId.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("InviteUserToGame - invalid friend id"));
		return;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World))
	{
		if (IOnlineSessionPtr Sessions = OnlineSub->GetSessionInterface())
		{
			FName SessionName = NAME_PartySession;
			if (!Sessions->GetNamedSession(SessionName))
			{
				SessionName = NAME_GameSession;
			}

			if (Sessions->GetNamedSession(SessionName))
			{
				if (const FUniqueNetId* FriendId = Friend.UniqueNetId.GetUniqueNetId().Get())
				{
					Sessions->SendSessionInviteToFriend(0, SessionName, *FriendId);
				}
			}
		}
	}
}

void UEML_OnlineFunctions::PreCacheFriendMappings(UObject* WorldContextObject, FEML_OnFriendMappingsCached OnFriendMappingsCached)
{
	// Minimal stub: succeed immediately so callers don't block.
	OnFriendMappingsCached.ExecuteIfBound(true);
}

// ---------------------------------------------------------------------------
// Session helpers
// ---------------------------------------------------------------------------

bool UEML_OnlineFunctions::IsInOnlineGameSession(UObject* WorldContextObject, FName SessionName)
{
	if (!WorldContextObject)
	{
		return false;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineSessionPtr Sessions = OnlineSub->GetSessionInterface())
		{
			return Sessions->GetNamedSession(SessionName) != nullptr;
		}
	}
	return false;
}

bool UEML_OnlineFunctions::IsFriendInOnlineGameSession(UObject* WorldContextObject, const FUniqueNetIdRepl& UniqueNetId)
{
	if (!WorldContextObject)
	{
		return false;
	}
	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return false;
	}
	AGameStateBase* GameState = World->GetGameState();
	if (!GameState)
	{
		return false;
	}

	for (APlayerState* PS : GameState->PlayerArray)
	{
		if (PS && PS->GetUniqueId() == UniqueNetId)
		{
			return true;
		}
	}
	return false;
}

FUniqueNetIdRepl UEML_OnlineFunctions::GetSessionOwner(UObject* WorldContextObject, FName SessionName, bool& bIsValid)
{
	bIsValid = false;
	if (!WorldContextObject)
	{
		return FUniqueNetIdRepl();
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineSessionPtr Sessions = OnlineSub->GetSessionInterface())
		{
			if (FOnlineSession* Session = Sessions->GetNamedSession(SessionName))
			{
				bIsValid = true;
				return Session->OwningUserId;
			}
		}
	}
	return FUniqueNetIdRepl();
}

bool UEML_OnlineFunctions::IsUniqueNetIdEqual(const FUniqueNetIdRepl& UniqueNetId1, const FUniqueNetIdRepl& UniqueNetId2)
{
	return UniqueNetId1 == UniqueNetId2;
}

// ---------------------------------------------------------------------------
// Profile images
// ---------------------------------------------------------------------------

bool UEML_OnlineFunctions::RequestPlayerProfileImage(UObject* WorldContextObject, const FUniqueNetIdRepl& UniqueNetId, UTexture2D* DefaultTexture, UTexture2D*& OutTexture, bool& RequestInProgress)
{
	RequestInProgress = false;
	OutTexture = DefaultTexture;
	
	if (!WorldContextObject)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - WorldContextObject is null"));
		return false;
	}
	
	if (!UniqueNetId.IsValid())
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - UniqueNetId is invalid"));
		return false;
	}
	
	// Attempt to locate Steam subsystem using multiple methods
	IOnlineSubsystem* OnlineSub = nullptr;
	
	#ifdef STEAM_SUBSYSTEM
	OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld(), STEAM_SUBSYSTEM);
	#endif
	
	if (!OnlineSub)
	{
		OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld(), TEXT("Steam"));
	}
	
	if (!OnlineSub)
	{
		OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld());
		if (OnlineSub && OnlineSub->GetSubsystemName() != TEXT("Steam"))
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Active subsystem is not Steam: %s"), *OnlineSub->GetSubsystemName().ToString());
			return false;
		}
	}
	
	if (OnlineSub)
	{
#if USING_STEAM
		if (!SteamAPI_Init())
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Steam API initialization failed"));
			OutTexture = DefaultTexture;
			return false;
		}

		ISteamFriends* SteamFriendsInterface = SteamFriends();
		if (!SteamFriendsInterface)
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Steam Friends interface unavailable"));
			OutTexture = DefaultTexture;
			return false;
		}

		// Convert UniqueNetId to Steam ID
		FString UniqueNetIdString = UniqueNetId.GetUniqueNetId().Get()->ToString();
		uint64 SteamID64 = FCString::Atoi64(*UniqueNetIdString);
		
		if (SteamID64 == 0)
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Invalid Steam ID conversion (result: 0)"));
			OutTexture = DefaultTexture;
			return false;
		}

		// Retrieve avatar handle from Steam
		int32 AvatarHandle = SteamFriendsInterface->GetSmallFriendAvatar(SteamID64);
		
		if (AvatarHandle == -1)
		{
			// Avatar is still loading, request user information
			SteamFriendsInterface->RequestUserInformation(SteamID64, false);
			RequestInProgress = true;
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("RequestPlayerProfileImage - Avatar loading in progress for Steam ID: %llu"), SteamID64);
			OutTexture = DefaultTexture;
			return false;
		}

		if (AvatarHandle == 0)
		{
			// No avatar available
			SteamFriendsInterface->RequestUserInformation(SteamID64, false);
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("RequestPlayerProfileImage - No avatar available for Steam ID: %llu"), SteamID64);
			OutTexture = DefaultTexture;
			return false;
		}

		// Get image dimensions
		uint32 ImageWidth = 0;
		uint32 ImageHeight = 0;
		if (!SteamUtils()->GetImageSize(AvatarHandle, &ImageWidth, &ImageHeight))
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Failed to retrieve image dimensions"));
			OutTexture = DefaultTexture;
			return false;
		}

		// Create texture from Steam avatar data
		if (CreateSteamAvatarTextureFromData(AvatarHandle, ImageWidth, ImageHeight, OutTexture))
		{
			UE_LOG(LogExtremeMultiplayer, Verbose, TEXT("RequestPlayerProfileImage - Successfully created avatar texture (%dx%d)"), ImageWidth, ImageHeight);
			return true;
		}

		OutTexture = DefaultTexture;
		return false;
#else
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Steam support not compiled. Enable USING_STEAM in Build.cs"));
		OutTexture = DefaultTexture;
		return false;
#endif
	}
	
	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("RequestPlayerProfileImage - Steam subsystem not available"));
	OutTexture = DefaultTexture;
	return false;
}

// ---------------------------------------------------------------------------
// Leaderboards / Achievements / Store (minimal but functional)
// ---------------------------------------------------------------------------

void UEML_OnlineFunctions::GetLeaderboard(UObject* WorldContextObject, FName LeaderboardName, int32 Rank, int32 Range, FEML_OnLeaderboardRefreshed OnLeaderboardRefreshed)
{
	TArray<FEML_LeaderboardEntry> Empty;
	if (!WorldContextObject)
	{
		OnLeaderboardRefreshed.ExecuteIfBound(Empty);
		return;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineLeaderboardsPtr Leaderboards = OnlineSub->GetLeaderboardsInterface())
		{
			// Create leaderboard read object
			FOnlineLeaderboardReadRef ReadRef = MakeShared<FOnlineLeaderboardRead, ESPMode::ThreadSafe>();
			// UE 5.5+ uses FNameDeprecationWrapper for LeaderboardName which assigns from FString; older versions keep original behavior.
#if defined(ENGINE_MAJOR_VERSION) && defined(ENGINE_MINOR_VERSION) && (ENGINE_MAJOR_VERSION == 5) && (ENGINE_MINOR_VERSION >= 5)
			FString LeaderboardNameString = LeaderboardName.ToString();
			ReadRef->LeaderboardName = LeaderboardNameString;
#else
			ReadRef->LeaderboardName = LeaderboardName;
#endif
			
			// Set up completion delegate
			Leaderboards->AddOnLeaderboardReadCompleteDelegate_Handle(
				FOnLeaderboardReadComplete::FDelegate::CreateLambda([OnLeaderboardRefreshed, ReadRef](bool bWasSuccessful)
				{
					TArray<FEML_LeaderboardEntry> LeaderboardEntries;
					
					if (bWasSuccessful)
					{
						// Convert FOnlineLeaderboardRead rows to FEML_LeaderboardEntry
						// In UE 5.7, Rows is a TArray<FOnlineStatsRow>
						for (const FOnlineStatsRow& Row : ReadRef->Rows)
						{
							
							FEML_LeaderboardEntry Entry;
							Entry.PlayerName = Row.NickName;
							Entry.Rank = Row.Rank;
							
							// Get score from columns (use first column value as score)
							if (Row.Columns.Num() > 0)
							{
								int32 ScoreValue = 0;
								// Columns is a TMap<FString, FOnlineStatValue>, iterate to get first value
								for (const auto& ColumnPair : Row.Columns)
								{
									ColumnPair.Value.GetValue(ScoreValue);
									break; // Use first column
								}
								Entry.Score = ScoreValue;
							}
							else
							{
								Entry.Score = 0;
							}
							
							LeaderboardEntries.Add(Entry);
						}
						
						UE_LOG(LogExtremeMultiplayer, Log, TEXT("UEML_OnlineFunctions::GetLeaderboard: Successfully retrieved %d leaderboard entries"), LeaderboardEntries.Num());
					}
					else
					{
						UE_LOG(LogExtremeMultiplayer, Warning, TEXT("UEML_OnlineFunctions::GetLeaderboard: Leaderboard query failed or returned no results"));
					}
					
					OnLeaderboardRefreshed.ExecuteIfBound(LeaderboardEntries);
				})
			);
			
			// Query leaderboard around rank
			Leaderboards->ReadLeaderboardsAroundRank(Rank, Range, ReadRef);
			return;
		}
	}

	UE_LOG(LogExtremeMultiplayer, Warning, TEXT("UEML_OnlineFunctions::GetLeaderboard: Leaderboards interface not available"));
	OnLeaderboardRefreshed.ExecuteIfBound(Empty);
}

void UEML_OnlineFunctions::GetAchievements(UObject* WorldContextObject, FEML_OnAchievementsRefreshed OnAchievementsRefreshed)
{
	TArray<FEML_Achievement> Empty;
	if (!WorldContextObject)
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - WorldContextObject is null"));
		OnAchievementsRefreshed.ExecuteIfBound(Empty);
		return;
	}

	if (IOnlineSubsystem* OnlineSub = Online::GetSubsystem(WorldContextObject->GetWorld()))
	{
		if (IOnlineAchievementsPtr Achievements = OnlineSub->GetAchievementsInterface())
		{
			if (IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface())
			{
				TSharedPtr<const FUniqueNetId> UserId = Identity->GetUniquePlayerId(0);
				if (!UserId.IsValid())
				{
					UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - UserId is invalid"));
					OnAchievementsRefreshed.ExecuteIfBound(Empty);
					return;
				}

				// First query achievement descriptions (definitions), then query player achievements
				UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: GetAchievements - Querying achievement descriptions first"));
				Achievements->QueryAchievementDescriptions(*UserId,
					FOnQueryAchievementsCompleteDelegate::CreateLambda([Achievements, UserId, OnAchievementsRefreshed](const FUniqueNetId& InId, bool bWasSuccessful)
					{
						if (!bWasSuccessful)
						{
							UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - QueryAchievementDescriptions failed"));
						}
						
						// Now query player achievements (progress)
						UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: GetAchievements - Querying player achievements"));
						Achievements->QueryAchievements(*UserId,
							FOnQueryAchievementsCompleteDelegate::CreateLambda([OnAchievementsRefreshed, Achievements, UserId](const FUniqueNetId& InId, bool bWasSuccessful)
							{
								TArray<FEML_Achievement> Out;
								if (bWasSuccessful)
								{
									TArray<FOnlineAchievement> Cached;
									EOnlineCachedResult::Type CacheResult = Achievements->GetCachedAchievements(InId, Cached);
									
									if (CacheResult == EOnlineCachedResult::Success)
									{
										UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: GetAchievements - Found %d cached achievements"), Cached.Num());
										
										for (const FOnlineAchievement& A : Cached)
										{
											FOnlineAchievementDesc Desc;
											EOnlineCachedResult::Type DescResult = Achievements->GetCachedAchievementDescription(A.Id, Desc);
											
											FEML_Achievement EA;
											EA.Id = A.Id;
											EA.Progress = A.Progress;
											
											if (DescResult == EOnlineCachedResult::Success)
											{
												EA.Title = Desc.Title;
												EA.LockedDesc = Desc.LockedDesc;
												EA.UnlockedDesc = Desc.UnlockedDesc;
												EA.bIsHidden = Desc.bIsHidden;
												EA.UnlockTime = Desc.UnlockTime;
											}
											else
											{
												// Description not found, use defaults
												UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - Description not found for achievement: %s"), *A.Id);
												EA.Title = FText::FromString(A.Id);
												EA.LockedDesc = FText::GetEmpty();
												EA.UnlockedDesc = FText::GetEmpty();
												EA.bIsHidden = false;
											}
											
											Out.Add(EA);
										}
									}
									else
									{
										UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - GetCachedAchievements returned: %d"), (int32)CacheResult);
									}
								}
								else
								{
									UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - QueryAchievements failed"));
								}
								
								UE_LOG(LogExtremeMultiplayer, Log, TEXT("EML: GetAchievements - Returning %d achievements"), Out.Num());
								OnAchievementsRefreshed.ExecuteIfBound(Out);
							}));
					}));
				return;
			}
			else
			{
				UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - Identity interface not available"));
			}
		}
		else
		{
			UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - Achievements interface not available"));
		}
	}
	else
	{
		UE_LOG(LogExtremeMultiplayer, Warning, TEXT("EML: GetAchievements - OnlineSubsystem not available"));
	}

	OnAchievementsRefreshed.ExecuteIfBound(Empty);
}

void UEML_OnlineFunctions::QueryOffers(UObject* WorldContextObject, FEML_OnOffersRefreshed OnOffersRefreshed)
{
	TArray<FEML_OffersStruct> Empty;
	OnOffersRefreshed.ExecuteIfBound(false, Empty);
}

void UEML_OnlineFunctions::PurchaseOffer(UObject* WorldContextObject, const FString& OfferId, const FEML_OnStorePurchaseComplete& OnPurchaseComplete)
{
	OnPurchaseComplete.ExecuteIfBound(false, TEXT("Store purchase not implemented in simplified EML_OnlineFunctions"));
}

void UEML_OnlineFunctions::GetOwnedItems(UObject* WorldContextObject, const FEM_OnInventoryRefreshed& OnOwnedItemsRefreshed)
{
	TArray<FString> Empty;
	OnOwnedItemsRefreshed.ExecuteIfBound(false, Empty);
}

bool UEML_OnlineFunctions::IsRunningSteamSubsystem(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return false;
	}

	return Online::GetSubsystem(WorldContextObject->GetWorld(), TEXT("Steam")) != nullptr;
}

FString UEML_OnlineFunctions::GetOnlineSubsystemName(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return TEXT("NULL");
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return TEXT("NULL");
	}

	IOnlineSubsystem* OnlineSub = Online::GetSubsystem(World);
	if (!OnlineSub)
	{
		return TEXT("NULL");
	}

	FName SubsystemName = OnlineSub->GetSubsystemName();
	return SubsystemName.ToString();
}
