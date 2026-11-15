// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#include "ExtremeMultiplayerLobby.h"

// Define log category for Extreme Multiplayer Lobby
DEFINE_LOG_CATEGORY(LogExtremeMultiplayer);

#define LOCTEXT_NAMESPACE "FExtremeMultiplayerLobbyModule"

void FExtremeMultiplayerLobbyModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FExtremeMultiplayerLobbyModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FExtremeMultiplayerLobbyModule, ExtremeMultiplayerLobby)
