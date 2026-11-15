// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "SSK_JoinSession_AsyncFunction.generated.h"


UENUM(BlueprintType)
enum class ESIKJoinResult : uint8 {
	Success       UMETA(DisplayName="Success"),
	SessionIsFull               UMETA(DisplayName="Session Is Full"),
	SessionDoesNotExist        UMETA(DisplayName="Session Does Not Exist"),
	CouldNotRetrieveAddress        UMETA(DisplayName="Could Not Retrieve Address"),
	AlreadyInSession              UMETA(DisplayName="Already In Session"),
	UnknownError              UMETA(DisplayName="UnknownError"),
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSSK_JoinSession_Delegate, ESIKJoinResult, Result, FString, SessionJoinAddress);
/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_JoinSession_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	bool bDelegateCalled = false;
	FName Var_SessionName;
	
	UPROPERTY(BlueprintAssignable, DisplayName="Success")
	FSSK_JoinSession_Delegate OnSuccess;
	
	UPROPERTY(BlueprintAssignable, DisplayName="Failure")
	FSSK_JoinSession_Delegate OnFail;

	UFUNCTION(BlueprintCallable, DisplayName="Join SIK Session",meta = (BlueprintInternalUseOnly = "true",  WorldContext = "WorldContextObject"), Category="Steam Subsystem Kit || Game Functions || Sessions")
	static USSK_JoinSession_AsyncFunction* JoinSIKSessions(UObject* WorldContextObject,
		FName SessionName = "GameSession",
		FSSessionFindStruct SessionToJoin = FSSessionFindStruct());

	FSSessionFindStruct Var_SessionToJoin;

	UPROPERTY()
	TObjectPtr<UObject> Var_WorldContextObject;


	void Activate() override;

	void JoinSession();

	void OnJoinSessionCompleted(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
};
