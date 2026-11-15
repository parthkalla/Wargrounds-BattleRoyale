// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_FriendsLibrary.h"
#include "SSK_SharedFile.h"
#include "SSK_RequestEquippedProfileItems.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FSSK_OnRequestEquippedProfileItems, const TEnumAsByte<ESSK_Result>&, Result, const FSSK_SteamId&, bHasAnimatedAvatar, bool, bHasAvatarFrame, bool, bHasProfileModifier, bool, bHasProfileBackground, bool, bHasMiniProfileBackground);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestEquippedProfileItems : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, DisplayName="Request Equipped Profile Items",meta = (BlueprintInternalUseOnly = "true",Keywords="RequestEquippedProfileItems"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_RequestEquippedProfileItems* RequestEquippedProfileItems(const FSSK_SteamId& SteamId);

	UPROPERTY(BlueprintAssignable)
	FSSK_OnRequestEquippedProfileItems OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FSSK_OnRequestEquippedProfileItems OnFailure;
	
private:
	FSSK_SteamId m_SteamId;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	SteamAPICall_t m_CallbackHandle;
#if !WITH_ENGINE_STEAM
	CCallResult<USSK_RequestEquippedProfileItems, EquippedProfileItems_t> m_Callback;
	void OnRequestEquippedProfileItems(EquippedProfileItems_t* EquippedProfileItemsResponse, bool bIOFailure);
#endif
#endif
};
