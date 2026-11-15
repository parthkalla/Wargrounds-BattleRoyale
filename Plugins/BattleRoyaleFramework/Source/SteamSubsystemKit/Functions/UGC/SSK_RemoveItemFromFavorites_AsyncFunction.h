// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_RemoveItemFromFavorites_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRemoveItemFromFavoritesComplete, FSSK_PublishedFileId, PublishedFileId, TEnumAsByte<ESSK_Result>, Result, bool, bWasAddRequest);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RemoveItemFromFavorites_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_RemoveItemFromFavorites_AsyncFunction* RemoveItemFromFavorites(FSSK_AppId AppId, FSSK_PublishedFileId PublishedFileId);

    UPROPERTY(BlueprintAssignable)
    FOnRemoveItemFromFavoritesComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnRemoveItemFromFavoritesComplete OnFailure;

private:
    FSSK_AppId Var_AppId;
    FSSK_PublishedFileId Var_PublishedFileId;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(UserFavoriteItemsListChanged_t* pParam, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_RemoveItemFromFavorites_AsyncFunction, UserFavoriteItemsListChanged_t> CallResult;
#endif
};
        