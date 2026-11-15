// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

// Declare log category for Extreme Multiplayer Lobby
DECLARE_LOG_CATEGORY_EXTERN(LogExtremeMultiplayer, Log, All);

class FExtremeMultiplayerLobbyModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};

