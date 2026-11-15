// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SharedFile.h"
#include "SSK_AddItemToFavorites_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAddItemToFavoritesComplete, TEnumAsByte<ESSK_Result>, Result, FSSK_PublishedFileId, PublishedFileId, bool, bWasAddRequest);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_AddItemToFavorites_AsyncFunction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Steam Subsystem Kit || SDK Functions || UGC")
    static USSK_AddItemToFavorites_AsyncFunction* AddItemToFavorites(FSSK_AppId AppId, FSSK_PublishedFileId PublishedFileId);

    UPROPERTY(BlueprintAssignable)
    FOnAddItemToFavoritesComplete OnSuccess;

    UPROPERTY(BlueprintAssignable)
    FOnAddItemToFavoritesComplete OnFailure;

private:
    FSSK_AppId Var_AppId;
    FSSK_PublishedFileId Var_PublishedFileId;
    virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
    void OnComplete(UserFavoriteItemsListChanged_t* pParam, bool bIOFailure);
    SteamAPICall_t CallbackHandle;
    CCallResult<USSK_AddItemToFavorites_AsyncFunction, UserFavoriteItemsListChanged_t> CallResult;
#endif
};
        