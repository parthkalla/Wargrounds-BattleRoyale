// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_JoinParty_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FSSK_JoinPartyResult, TEnumAsByte<ESSK_Result>, Result, FSSK_PartyBeaconID, PartyBeaconID, FSSK_SteamId, BeaconOwner, FString, ConnectString);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_JoinParty_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Join Party",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static USSK_JoinParty_AsyncFunction* JoinParty(FSSK_PartyBeaconID SteamId);
	
	UPROPERTY(BlueprintAssignable)
	FSSK_JoinPartyResult OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FSSK_JoinPartyResult OnFailure;

private:
	FSSK_PartyBeaconID Var_SteamId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnJoinPartyCallback(JoinPartyCallback_t* JoinPartyCallback, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_JoinParty_AsyncFunction, JoinPartyCallback_t> JoinPartyCallResult;
#endif
};
