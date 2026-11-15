// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "SSK_DestroySession_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSSK_DestroySession_Delegate);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_DestroySession_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:

	bool bDelegateCalled = false;
	FName Var_SessionName;
	
	UPROPERTY(BlueprintAssignable, DisplayName="Success")
	FSSK_DestroySession_Delegate OnSuccess;
	
	UPROPERTY(BlueprintAssignable, DisplayName="Failure")
	FSSK_DestroySession_Delegate OnFail;
	
	UFUNCTION(BlueprintCallable, DisplayName="Destroy SIK Session",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || Game Functions || Sessions")
	static USSK_DestroySession_AsyncFunction* DestroySIKSessions(FName SessionName = "GameSession");


	virtual void Activate() override;

	void DestroySession();

	void OnDestroySessionCompleted(FName SessionName, bool bWasSuccess);
};
