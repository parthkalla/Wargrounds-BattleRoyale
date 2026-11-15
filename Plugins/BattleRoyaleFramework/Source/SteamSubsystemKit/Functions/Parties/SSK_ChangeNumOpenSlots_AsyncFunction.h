// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_ChangeNumOpenSlots_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChangeNumOpenSlotsDelegate, const TEnumAsByte<ESSK_Result>, Result);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_ChangeNumOpenSlots_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Change Num Open Slots",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || Parties")
	static USSK_ChangeNumOpenSlots_AsyncFunction* ChangeNumOpenSlots(const FSSK_PartyBeaconID& PartyBeaconID, int32 OpenSlots);
	
	UPROPERTY(BlueprintAssignable)
	FChangeNumOpenSlotsDelegate OnSuccess;
	
	UPROPERTY(BlueprintAssignable)
	FChangeNumOpenSlotsDelegate OnFailure;
	
private:
	int32 Var_nOpenSlots;
	FSSK_PartyBeaconID PartyBeaconID;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnChangeNumOpenSlots(ChangeNumOpenSlotsCallback_t* ChangeNumOpenSlotsCallback, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_ChangeNumOpenSlots_AsyncFunction, ChangeNumOpenSlotsCallback_t> OnChangeNumOpenSlotsCallResult;
#endif
};
