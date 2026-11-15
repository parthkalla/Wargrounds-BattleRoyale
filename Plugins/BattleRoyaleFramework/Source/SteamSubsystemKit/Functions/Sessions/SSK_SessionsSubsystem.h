// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_SessionsSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FSSK_CurrentSessionInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit || Game Functions || Sessions")
	FString SessionName;

	UPROPERTY(BlueprintReadWrite, Category="Steam Subsystem Kit || Game Functions || Sessions")
	FSSK_SteamId LobbyId;

	FSSK_CurrentSessionInfo()
	{
		SessionName = "";
		LobbyId = FSSK_SteamId();
	}
	FSSK_CurrentSessionInfo(FString InSessionName, FSSK_SteamId InLobbyId)
	{
		SessionName = InSessionName;
		LobbyId = InLobbyId;
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSSK_OnSessionUserInviteAccepted, bool, bWasSuccesfull, const FBlueprintSessionResult&, AcceptedSession);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SessionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void Func_OnSessionUserInviteAccepted(bool bArg, int I, TSharedPtr<const FUniqueNetId> UniqueNetId, const FOnlineSessionSearchResult& OnlineSessionSearchResult);
	
	USSK_SessionsSubsystem();
	~USSK_SessionsSubsystem();

	FDelegateHandle OnSessionUserInviteAcceptedDelegateHandle;
	
	UPROPERTY(BlueprintAssignable, DisplayName="On Session User Invite Accepted")
	FSSK_OnSessionUserInviteAccepted OnSessionUserInviteAccepted;
	
	
	UFUNCTION(BlueprintCallable, DisplayName="Get All Joined Sessions And Lobbies", Category="Steam Subsystem Kit || Game Functions || Sessions", meta=( WorldContext = "Context" ))
	static TArray<FSSK_CurrentSessionInfo> GetAllJoinedSessionsAndLobbies(UObject* Context);

	UFUNCTION(BlueprintCallable, DisplayName="Is SIK Active", Category="Steam Subsystem Kit || Game Functions || Sessions", meta=( WorldContext = "Context" ))
	static bool IsSIKActive(UObject* Context);

	
};
