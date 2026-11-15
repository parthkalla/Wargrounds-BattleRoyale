// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SteamCreateLobby_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCreateLobbyDelegate, TEnumAsByte<ESSK_Result>, Result, FSSK_SteamId, LobbyID);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SteamCreateLobby_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Create Lobby",meta = (BlueprintInternalUseOnly = "true"), Category= "Steam Subsystem Kit || SDK Functions || Matchmaking")
	static USSK_SteamCreateLobby_AsyncFunction* CreateLobby(int32 MaxMembers, TEnumAsByte<ESSK_LobbyType> LobbyType);

	UPROPERTY(BlueprintAssignable)
	FCreateLobbyDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FCreateLobbyDelegate OnFailure;

private:
	int32 Var_nMaxMembers;
	TEnumAsByte<ESSK_LobbyType> Var_LobbyType;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	void OnCreateLobbyCallback(LobbyCreated_t* LobbyCreated, bool bIOFailure);
	SteamAPICall_t CallbackHandle;
	CCallResult<USSK_SteamCreateLobby_AsyncFunction, LobbyCreated_t> OnCreateLobbyCallResult;
#endif
};
