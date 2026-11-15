// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_SubmitItemUpdate_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSubmitItemUpdateComplete, TEnumAsByte<ESSK_Result>, Result, bool, bUserNeedsToAcceptWorkshopLegalAgreement);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SubmitItemUpdate_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_SubmitItemUpdate_AsyncFunction* SubmitItemUpdate(FSSK_UGCUpdateHandle UgcUpdateHandle, const FString& ChangeNote);

    UPROPERTY(BlueprintAssignable)
    FOnSubmitItemUpdateComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnSubmitItemUpdateComplete OnFailure;

private:
    FSSK_UGCUpdateHandle Var_UgcUpdateHandle;
    FString Var_ChangeNote;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(SubmitItemUpdateResult_t* pResult, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_SubmitItemUpdate_AsyncFunction, SubmitItemUpdateResult_t> CallResult;
#endif
};
        