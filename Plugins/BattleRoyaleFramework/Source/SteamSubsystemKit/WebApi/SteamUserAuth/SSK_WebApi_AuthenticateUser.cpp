// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_WebApi_AuthenticateUser.h"

#include "Dom/JsonObject.h"

USSK_WebApi_AuthenticateUser* USSK_WebApi_AuthenticateUser::AuthenticateUser(const FString& SteamId, const FString& SessionKey, const FString& EncryptedLoginKey)
{
	USSK_WebApi_AuthenticateUser* Action = NewObject<USSK_WebApi_AuthenticateUser>();
	Action->Var_SteamId = SteamId;
	Action->Var_SessionKey = SessionKey;
	Action->Var_EncryptedLoginKey = EncryptedLoginKey;
	return Action;
}

void USSK_WebApi_AuthenticateUser::Activate()
{
	InterfaceName = "ISteamUserAuth";
	MethodName = "AuthenticateUser";
	RequestMethod = "POST";
	Super::Activate();
}

void USSK_WebApi_AuthenticateUser::AddFieldsToRequestContent(TSharedRef<FJsonObject> JsonObject)
{
	Super::AddFieldsToRequestContent(JsonObject);
	JsonObject->SetStringField("steamid", Var_SteamId);
	JsonObject->SetStringField("sessionkey", Var_SessionKey);
	JsonObject->SetStringField("encrypted_loginkey", Var_EncryptedLoginKey);
}
