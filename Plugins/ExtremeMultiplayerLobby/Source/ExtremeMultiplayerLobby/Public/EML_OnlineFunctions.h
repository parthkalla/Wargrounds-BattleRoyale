// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FindSessionsCallbackProxy.h"
#include "OnlineStats.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "OnlineSubsystemUtils.h"
#include "EML_LobbyGameState.h"
#include "GameFramework/OnlineReplStructs.h"
#include "Interfaces/OnlineStatsInterface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EML_OnlineFunctions.generated.h"

USTRUCT(BlueprintType)
struct FEML_Friend
{
	GENERATED_BODY()

	// Online status and identification
	UPROPERTY(BlueprintReadOnly, Category="Extreme Multiplayer Lobby|Online Functions")
	bool bIsOnline = false;

	UPROPERTY(BlueprintReadOnly, Category="Extreme Multiplayer Lobby|Online Functions")
	FUniqueNetIdRepl UniqueNetId;

	// Display information
	UPROPERTY(BlueprintReadOnly, Category="Extreme Multiplayer Lobby|Online Functions")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category="Extreme Multiplayer Lobby|Online Functions")
	FString RealName;

	UPROPERTY(BlueprintReadOnly, Category="Extreme Multiplayer Lobby|Online Functions")
	FString Presence;

	// Helper methods
	bool IsValid() const { return UniqueNetId.IsValid(); }
	FString GetDisplayNameOrFallback() const { return DisplayName.IsEmpty() ? RealName : DisplayName; }
};

USTRUCT(BlueprintType)
struct FEML_PlayerStat
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FString StatName;

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FString StatValue;
};


USTRUCT(BlueprintType)
struct FEML_LeaderboardEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FString PlayerName;

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	int32 Rank = 0;

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	int32 Score = 0;
};

USTRUCT(BlueprintType)
struct FEML_Achievement
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FString Id = "";

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	double Progress = 0.0;

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FText Title = FText::FromString("");

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FText LockedDesc = FText::FromString("");
 
	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FText UnlockedDesc = FText::FromString("");

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	bool bIsHidden = false;

	UPROPERTY(BlueprintReadWrite, Category="Extreme Multiplayer Lobby|Online Functions")
	FDateTime UnlockTime;
	
};

USTRUCT(BlueprintType)
struct FEML_OffersStruct
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FString ItemID;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FText ItemName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FText LongDescription;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FText RegularPriceText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	int64 RegularPrice = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FText PriceText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	int64 NumericPrice = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FDateTime ReleaseDate = FDateTime::MinValue();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FDateTime ExpirationDate = FDateTime::MinValue();

	// Image Ref for the offer, if you have image url, you can use it to download the image and set it below
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	UTexture2D* Image;

	// Image Url for the offer, if you have image url, you can use it to download the image and set it
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Online Functions")
	FString ImageUrl;

	// Constructor to initialize object pointer
	FEML_OffersStruct()
		: RegularPrice(0)
		, NumericPrice(0)
		, ReleaseDate(FDateTime::MinValue())
		, ExpirationDate(FDateTime::MinValue())
		, Image(nullptr)
	{
	}
};



DECLARE_DYNAMIC_DELEGATE_OneParam(FEML_OnLeaderboardRefreshed, const TArray<FEML_LeaderboardEntry>&, LeaderboardEntries);
DECLARE_DYNAMIC_DELEGATE_OneParam(FEML_OnFriendsListRefreshed, const TArray<FEML_Friend>&, FriendsList);
DECLARE_DYNAMIC_DELEGATE_OneParam(FEML_OnPlayerStatsRefreshed, const TArray<FEML_PlayerStat>&, PlayerStats);
DECLARE_DYNAMIC_DELEGATE_OneParam(FEML_OnAchievementsRefreshed, const TArray<FEML_Achievement>&, Achievements);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FEML_OnOffersRefreshed, bool, bWasSuccess, const TArray<FEML_OffersStruct>&, Offers);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FEML_OnStorePurchaseComplete, bool, bWasSuccess, const FString&, TransactionId);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FEM_OnInventoryRefreshed, bool, bWasSuccess, const TArray<FString>&, OwnedItems);
DECLARE_DYNAMIC_DELEGATE_OneParam(FEML_OnFriendMappingsCached, bool, bWasSuccessful);
UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API UEML_OnlineFunctions : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static bool CheckLoginStatus(UObject* WorldContextObject);

	// Deprecated: Use CheckLoginStatus instead
	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject", DeprecatedFunction, DeprecationMessage = "Use CheckLoginStatus instead"))
	static bool IsLoggedIn(UObject* WorldContextObject) { return CheckLoginStatus(WorldContextObject); }

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static FString GetPlayerNickname(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject", CallInEditor = "true"))
	static void UpdateFriendsList(UObject* WorldContextObject, FEML_OnFriendsListRefreshed OnFriendsListRefreshed);

	// Deprecated: Use UpdateFriendsList instead
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject", DeprecatedFunction, DeprecationMessage = "Use UpdateFriendsList instead"))
	static void RefreshFriendsList(UObject* WorldContextObject, FEML_OnFriendsListRefreshed OnFriendsListRefreshed) { UpdateFriendsList(WorldContextObject, OnFriendsListRefreshed); }

	// Ensures the online identity layer is logged in (subsystem-agnostic).
	// For EOS: Uses PersistentAuth
	// For Steam: Uses AutoLogin
	// For other subsystems: Uses AutoLogin
	// Call this ONCE from Blueprint after your custom \"Login using Auth Interface\"
	// async node reports success.
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void EnsureEOSKitIdentityLoggedIn(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void RetrievePlayerStatistics(UObject* WorldContextObject, const TArray<FString> StatNames, FEML_OnPlayerStatsRefreshed OnPlayerStatsRefreshed);

	// Deprecated: Use RetrievePlayerStatistics instead
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject", DeprecatedFunction, DeprecationMessage = "Use RetrievePlayerStatistics instead"))
	static void GetPlayerStats(UObject* WorldContextObject, const TArray<FString> StatName, FEML_OnPlayerStatsRefreshed OnPlayerStatsRefreshed) { RetrievePlayerStatistics(WorldContextObject, StatName, OnPlayerStatsRefreshed); }

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void UpdatePlayerStatistics(UObject* WorldContextObject, const FString& StatName, int32 StatValue);

	// Deprecated: Use UpdatePlayerStatistics instead
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject", DeprecatedFunction, DeprecationMessage = "Use UpdatePlayerStatistics instead"))
	static void SetPlayerStats(UObject* WorldContextObject, const FString& StatName, int32 StatValue) { UpdatePlayerStatistics(WorldContextObject, StatName, StatValue); }
	
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void InviteUserToGame(UObject* WorldContextObject, const FEML_Friend& Friend);

	/**
	 * Pre-cache EpicAccountId → ProductUserId mappings for friends list.
	 * Call this during login to ensure invites work instantly and reliably.
	 * This queries mappings for all friends and caches them for future invites.
	 * 
	 * @param WorldContextObject - World context
	 * @param OnFriendMappingsCached - Delegate called when mapping is complete (success or failure)
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void PreCacheFriendMappings(UObject* WorldContextObject, FEML_OnFriendMappingsCached OnFriendMappingsCached);

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static bool IsInOnlineGameSession(UObject* WorldContextObject, FName SessionName = "PartySession");

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static bool IsFriendInOnlineGameSession(UObject* WorldContextObject, const FUniqueNetIdRepl& UniqueNetId);

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static FUniqueNetIdRepl GetSessionOwner(UObject* WorldContextObject, FName SessionName, bool& bIsValid);

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static bool IsUniqueNetIdEqual(const FUniqueNetIdRepl& UniqueNetId1, const FUniqueNetIdRepl& UniqueNetId2);

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static AEML_LobbyGameState* GetBaseGameState(UObject* WorldContextObject)
	{
		if(!WorldContextObject)
		{
			return nullptr;
		}
		if(!WorldContextObject->GetWorld())
		{
			return nullptr;
		}
		if(!WorldContextObject->GetWorld()->GetGameState())
		{
			return nullptr;
		}
		if(AGameStateBase* GameState = WorldContextObject->GetWorld()->GetGameState())
		{
			return Cast<AEML_LobbyGameState>(GameState);
		}
		return nullptr;
	}

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static bool RequestPlayerProfileImage(UObject* WorldContextObject, const FUniqueNetIdRepl& UniqueNetId, UTexture2D* DefaultTexture, UTexture2D*& OutTexture, bool& RequestInProgress);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void GetLeaderboard(UObject* WorldContextObject, FName LeaderboardName, int32 Rank, int32 Range, FEML_OnLeaderboardRefreshed OnLeaderboardRefreshed);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void GetAchievements(UObject* WorldContextObject, FEML_OnAchievementsRefreshed OnAchievementsRefreshed);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static void QueryOffers(UObject* WorldContextObject, FEML_OnOffersRefreshed OnOffersRefreshed);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static void PurchaseOffer(UObject* WorldContextObject, const FString& OfferId, const FEML_OnStorePurchaseComplete& OnPurchaseComplete);

	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static void GetOwnedItems(UObject* WorldContextObject, const FEM_OnInventoryRefreshed& OnOwnedItemsRefreshed);

	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static bool IsRunningSteamSubsystem(UObject* WorldContextObject);

	/**
	 * Get the name of the active online subsystem (e.g., "EOS", "Steam", "NULL").
	 * @param WorldContextObject - World context
	 * @return Subsystem name as FString, or "NULL" if no subsystem is active
	 */
	UFUNCTION(BlueprintPure, Category = "Extreme Multiplayer Lobby|Helpers", meta = (WorldContext = "WorldContextObject"))
	static FString GetOnlineSubsystemName(UObject* WorldContextObject);
	
	/**
	 * Cleanup all Steam friends delegates for a given world context.
	 * Call this from BeginDestroy/EndPlay to prevent callbacks after object destruction.
	 */
	UFUNCTION(BlueprintCallable, Category = "Extreme Multiplayer Lobby|Online Functions", meta = (WorldContext = "WorldContextObject"))
	static void CleanupFriendsDelegates(UObject* WorldContextObject);
	
};

