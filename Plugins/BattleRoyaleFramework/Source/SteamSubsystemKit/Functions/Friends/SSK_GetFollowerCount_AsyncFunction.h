// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "SSK_FriendsLibrary.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_GetFollowerCount_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGetFollowerCount, int32, FollowerCount, FSSK_SteamId, UserSteamId);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_GetFollowerCount_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Get Steam Follower Count",meta = (BlueprintInternalUseOnly = "true",Keywords="GetFollowerCount"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_GetFollowerCount_AsyncFunction* GetFollowerCount(const FSSK_SteamId& SteamId);
	
	UPROPERTY(BlueprintAssignable)
	FOnGetFollowerCount OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FOnGetFollowerCount OnFailure;

private:
	FSSK_SteamId m_SteamId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnGetFollowerCount(FriendsGetFollowerCount_t* FriendsGetFollowerCount, bool bIOFailure);
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_GetFollowerCount_AsyncFunction, FriendsGetFollowerCount_t> m_Callback;
#endif
};
