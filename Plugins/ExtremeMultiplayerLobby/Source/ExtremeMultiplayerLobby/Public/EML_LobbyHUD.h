// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/HUD.h"
#include "TimerManager.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "GameFramework/OnlineReplStructs.h"
#include "EML_LobbyHUD.generated.h"

/**
 * 
 */
UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API AEML_LobbyHUD : public AHUD
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	bool OnLoggedIn();

	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	bool OnLoggedOut();

	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	bool OnLoginFailed();

	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	bool OnLoginProcessStarted();

	UFUNCTION(BlueprintNativeEvent, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	bool OnManualLoginRequired();

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	TSubclassOf<UUserWidget> LoginInProgressWidgetClass;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	TSubclassOf<UUserWidget> LobbyMenuWidgetClass;

	UPROPERTY(BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	UUserWidget* LoginInProgressWidget;

	UPROPERTY(BlueprintReadWrite, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	UUserWidget* LobbyMenuWidget;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Lobby HUD")
	bool bAutoLogin = true;
	
	/** Delegate fired when a friend's presence is updated in real-time.
	 *  PresenceState is the integer value of EOnlinePresenceState::Type for Blueprint consumption.
	 */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnFriendPresenceUpdated, const FUniqueNetIdRepl&, UserId, int32, PresenceState, const FString&, StatusStr, bool, bIsOnline);
	
	UPROPERTY(BlueprintAssignable, Category = "Extreme Multiplayer Lobby|Lobby HUD|Presence")
	FOnFriendPresenceUpdated OnFriendPresenceUpdated;

protected:
	virtual void BeginPlay() override;
	virtual void BeginDestroy() override;
	void OnLoginComplete(int32 LocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);
	void OnSetPresenceComplete(const FUniqueNetId& UserId, bool bWasSuccessful);
	void OnFriendsChange();
	
	FDelegateHandle OnLoginCompleteDelegateHandle;
	FDelegateHandle OnFriendsChangeDelegateHandle;
};

