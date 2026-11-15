// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "SteamSubsystemKit/WebApi/SSK_WebApi_ActionBase.h"
#include "SSK_WebApi_AuthenticateUser.generated.h"

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_WebApi_AuthenticateUser : public USSK_WebApi_ActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | WebApi")
	static USSK_WebApi_AuthenticateUser* AuthenticateUser(const FString& SteamId, const FString& SessionKey, const FString& EncryptedLoginKey);

protected:
	virtual void AddFieldsToRequestContent(TSharedRef<FJsonObject> JsonObject) override;

private:
	FString Var_SteamId;
	FString Var_SessionKey;
	FString Var_EncryptedLoginKey;
	virtual void Activate() override;
};
