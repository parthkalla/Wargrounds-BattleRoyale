// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HostMigrationSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHostMigration, FSSK_SteamId, LobbyId, bool, bLocalPlayerHost);

UCLASS()
class STEAMSUBSYSTEMKIT_API UHostMigrationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Steam Subsystem Kit | Matchmaking")
	void StartHostMigration(FSSK_SteamId LobbyId);

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | Matchmaking | Callbacks")
	FOnHostMigration OnHostMigration;
	
	UHostMigrationSubsystem();
	~UHostMigrationSubsystem();
private:
	FSSK_SteamId CurrentLobbyId;
	FSSK_SteamId CurrentOwner;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	STEAM_CALLBACK_MANUAL(UHostMigrationSubsystem, OnLobbyDataUpdateCallback, LobbyDataUpdate_t, m_CallbackLobbyDataUpdate);
#endif
	
};
