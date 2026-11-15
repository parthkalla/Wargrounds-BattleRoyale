// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_AssociateWithClan_AsyncFunction.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAssociateWithClanDelegate, const TEnumAsByte<ESSK_Result>&, Result);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_AssociateWithClan_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Associate With Clan",meta = (BlueprintInternalUseOnly = "true"), Category= "Steam Subsystem Kit || SDK Functions || Game Server")
	static USSK_AssociateWithClan_AsyncFunction* AssociateWithClan(const FSSK_SteamId& SteamIdClan);

	UPROPERTY(BlueprintAssignable)
	FAssociateWithClanDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FAssociateWithClanDelegate OnFailure;

private:
	FSSK_SteamId SteamIdClan;
	virtual void Activate() override;

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnAssociateWithClanCallBack(AssociateWithClanResult_t* AssociateWithClanResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_AssociateWithClan_AsyncFunction, AssociateWithClanResult_t> OnAssociateWithClanCallResult;
#endif
};
