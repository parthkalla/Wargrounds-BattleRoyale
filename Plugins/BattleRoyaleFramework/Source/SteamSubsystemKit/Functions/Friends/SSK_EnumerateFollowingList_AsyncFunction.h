// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_FriendsLibrary.h"
#include "SSK_SharedFile.h"
#include "SSK_EnumerateFollowingList_AsyncFunction.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FEnumerateFollowingListDelegate, const TArray<FSSK_SteamId>&, FollowingList, int64, ResultsReturned, int64, TotalResults);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_EnumerateFollowingList_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Enumerate Steam Following List",meta = (BlueprintInternalUseOnly = "true",Keywords="EnumerateFollowingList"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_EnumerateFollowingList_AsyncFunction* EnumerateFollowingList(int32 StartIndex);

	UPROPERTY(BlueprintAssignable)
	FEnumerateFollowingListDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FEnumerateFollowingListDelegate OnFailure;

private:
	int32 m_StartIndex;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnEnumerateFollowingList(FriendsEnumerateFollowingList_t* FriendsEnumerateFollowings, bool bIOFailure);
	SteamAPICall_t m_CallbackHandle;
	CCallResult<USSK_EnumerateFollowingList_AsyncFunction, FriendsEnumerateFollowingList_t> m_Callback;
#endif
};
