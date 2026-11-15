// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_FriendsLibrary.h"
#include "SSK_SharedFile.h"
#include "SSK_RequestClanOfficerList_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRequestClanOfficerList, int32, NumberOfOfficers);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestClanOfficerList_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, DisplayName="Request Steam Clan Officer List",meta = (BlueprintInternalUseOnly = "true",Keywords="RequestClanOfficerList"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_RequestClanOfficerList_AsyncFunction* RequestClanOfficerList(const FSSK_SteamId& ClanId);

	UPROPERTY(BlueprintAssignable)
	FOnRequestClanOfficerList OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnRequestClanOfficerList OnFailure;
	
private:
	FSSK_SteamId m_ClanId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_RequestClanOfficerList_AsyncFunction, ClanOfficerListResponse_t> m_Callback;
	void OnRequestClanOfficerList(ClanOfficerListResponse_t* ClanOfficerListResponse, bool bIOFailure);
#endif
};
