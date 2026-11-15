// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_ComputeNewPlayerCompatibility_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FComputeNewPlayerCompatibilityDelegate, const TEnumAsByte<ESSK_Result>&, Result, int32, PlayersThatDontLikeCandidate, int32, PlayersThatCandidateDoesntLike, int32, ClanPlayersThatDontLikeCandidate);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_ComputeNewPlayerCompatibility_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Compute New Player Compatibility",meta = (BlueprintInternalUseOnly = "true"), Category= "Steam Subsystem Kit || SDK Functions || Game Server")
	static USSK_ComputeNewPlayerCompatibility_AsyncFunction* ComputeNewPlayerCompatibility(const FSSK_SteamId& PlayerSteamId);

	UPROPERTY(BlueprintAssignable)
	FComputeNewPlayerCompatibilityDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FComputeNewPlayerCompatibilityDelegate OnFailure;
private:
	FSSK_SteamId Var_PlayerSteamId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnComputeNewPlayerCompatibilityCallback(ComputeNewPlayerCompatibilityResult_t* ComputeNewPlayerCompatibilityResult, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_ComputeNewPlayerCompatibility_AsyncFunction, ComputeNewPlayerCompatibilityResult_t> OnComputeNewPlayerCompatibilityCallResult;
#endif
};
