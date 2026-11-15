// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "SSK_FindSessions_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSSK_FindSession_Delegate, const TArray<FSSessionFindStruct>&, SessionResults);

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_FindSessions_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable, DisplayName="Success")
	FSSK_FindSession_Delegate OnSuccess;
	UPROPERTY(BlueprintAssignable, DisplayName="Failure")
	FSSK_FindSession_Delegate OnFail;
	/*
	This C++ method searches for sessions in an online subsystem using the selected method and sets up a callback function to handle the search response.
	Documentation link: https://betide-studio.gitbook.io/eos-integration-kit/sessions/
	For Input Parameters, please refer to the documentation link above.
	*/
	UFUNCTION(BlueprintCallable, DisplayName="Find SIK Sessions",meta = (BlueprintInternalUseOnly = "true",AutoCreateRefTerm = SessionSettings), Category="Steam Subsystem Kit || Game Functions || Sessions")
	static USSK_FindSessions_AsyncFunction* FindSIKSessions(TMap<FName, FSIKAttribute> SessionSettings, ESMatchType MatchType = ESMatchType::MT_Lobby, int32 MaxResults = 15, bool bLanSearch = false, bool bEmptyServerOnly = false, bool bSecureServerOnly = false);


	virtual void Activate() override;

	void FindSession();

	void OnFindSessionCompleted(bool bWasSuccess);

	// This is a C++ variable for storing a reference to an online session search.
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	TMap<FName, FSIKAttribute> SessionSettings;
	ESMatchType E_MatchType;
	int32 I_MaxResults;
	bool B_bLanSearch;
	bool B_bEmptyServerOnly;
	bool B_bSecureServerOnly;

	bool bDelegateCalled = false;

};
