// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_CreateBeacon_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCreateBeaconDelegate, TEnumAsByte<ESSK_Result>, Result, FSSK_PartyBeaconID, BeaconID);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_CreateBeacon_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Create Beacon",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static USSK_CreateBeacon_AsyncFunction* CreateBeacon(int32 OpenSlots, const FSSK_SteamPartyBeaconLocation& Location, const FString& ConnectString, const FString& Metadata);
	
	UPROPERTY(BlueprintAssignable)
	FCreateBeaconDelegate OnSuccess;
	
	UPROPERTY(BlueprintAssignable)
	FCreateBeaconDelegate OnFailure;
private:
	int32 Var_nOpenSlots;
	FString Var_sConnectString;
	FString Var_sMetadata;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnCreateBeaconCallback(CreateBeaconCallback_t* CreateBeaconCallback, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_CreateBeacon_AsyncFunction, CreateBeaconCallback_t> OnCreateBeaconCallResult;
	SteamPartyBeaconLocation_t Var_Location;
#endif
};
