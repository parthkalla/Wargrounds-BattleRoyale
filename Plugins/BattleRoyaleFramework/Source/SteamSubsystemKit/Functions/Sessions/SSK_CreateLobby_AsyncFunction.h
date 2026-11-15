// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSubsystem.h"
#include "SSK_SharedFile.h"
#include "Engine/LocalPlayer.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/GameplayStatics.h"
#include "SSK_CreateLobby_AsyncFunction.generated.h"

USTRUCT(BlueprintType)
struct FSIKCreateLobbySettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bIsLanMatch = false;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bAllowInvites = true;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	int32 NumberOfPrivateConnections = 0;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bShouldAdvertise = true;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bAllowJoinInProgress = true;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit")
	bool bUsePresence = true;
	
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_CreateLobby_Delegate, const FSSK_SteamId&, LobbyID);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_CreateLobby_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	int32 NumberOfPublicConnections;
	TMap<FString, FSIKAttribute> SessionSettings;
	FSIKCreateLobbySettings Var_CreateLobbySettings;
	bool bDelegateCalled = false;
	FName VSessionName;
	
	UPROPERTY(BlueprintAssignable, DisplayName="Success")
	FSSK_CreateLobby_Delegate OnSuccess;
	UPROPERTY(BlueprintAssignable, DisplayName="Failure")
	FSSK_CreateLobby_Delegate OnFail;

	virtual void Activate() override;

	void CreateLobby();

	void OnCreateLobbyCompleted(FName SessionName, bool bWasSuccessful);

	/*
	This function is used to create a lobby with the given settings and returns a result delegate which can be used to determine if the lobby was created successfully or not.

	*/
	UFUNCTION(BlueprintCallable, DisplayName="Create Listen Server Session",meta = (BlueprintInternalUseOnly = "true",AutoCreateRefTerm=SessionSettings), Category="Steam Subsystem Kit || Game Functions || Sessions")
	static USSK_CreateLobby_AsyncFunction* CreateSIKLobby(
		TMap<FString, FSIKAttribute> SessionSettings,
		FName SessionName = "GameSession",
		int32 NumberOfPublicConnections = 0,
		FSIKCreateLobbySettings ExtraSettings = FSIKCreateLobbySettings());
};
