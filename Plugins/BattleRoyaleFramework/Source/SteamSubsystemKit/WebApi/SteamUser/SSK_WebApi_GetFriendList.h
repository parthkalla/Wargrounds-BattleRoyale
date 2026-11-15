// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "SteamSubsystemKit/WebApi/SSK_WebApi_ActionBase.h"
#include "SSK_WebApi_GetFriendList.generated.h"

/**
 * 
 */
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_WebApi_GetFriendList : public USSK_WebApi_ActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | WebApi")
	static USSK_WebApi_GetFriendList* GetFriendList(const FString& Key, const FString& SteamId, const FString& Relationship = "");

private:
	FString Var_Key = "key";
	FString Var_SteamId = "steamid";
	FString Var_Relationship = "friend";
	virtual void Activate() override;
	virtual void AddFieldsToRequestContent(TSharedRef<FJsonObject> JsonObject) override;
};
