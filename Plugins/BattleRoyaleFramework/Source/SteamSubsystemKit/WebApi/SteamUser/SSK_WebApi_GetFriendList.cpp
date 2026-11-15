// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_WebApi_GetFriendList.h"

#include "Dom/JsonObject.h"

USSK_WebApi_GetFriendList* USSK_WebApi_GetFriendList::GetFriendList(const FString& Key, const FString& SteamId,
	const FString& Relationship)
{
	USSK_WebApi_GetFriendList* Action = NewObject<USSK_WebApi_GetFriendList>();
	Action->Var_Key = Key;
	Action->Var_SteamId = SteamId;
	Action->Var_Relationship = Relationship;
	return Action;
}

void USSK_WebApi_GetFriendList::Activate()
{
	InterfaceName = "ISteamUser";
	MethodName = "GetFriendList";
	RequestMethod = "GET";
	Super::Activate();
}

void USSK_WebApi_GetFriendList::AddFieldsToRequestContent(TSharedRef<FJsonObject> JsonObject)
{
	Super::AddFieldsToRequestContent(JsonObject);
	JsonObject->SetStringField("key", Var_Key);
	JsonObject->SetStringField("steamid", Var_SteamId);
	if(Var_Relationship.Len() > 0)
	{
		JsonObject->SetStringField("relationship", Var_Relationship);
	}
	FString UrlParameters = "?key=" + Var_Key + "&steamid=" + Var_SteamId + "&relationship=" + Var_Relationship;
	SteamUrl += UrlParameters;
}
