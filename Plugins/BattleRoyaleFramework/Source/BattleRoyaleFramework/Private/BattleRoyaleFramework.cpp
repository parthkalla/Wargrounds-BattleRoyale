#include "BattleRoyaleFramework.h"
#include "UI/BR_LoadingScreen.h"

#define LOCTEXT_NAMESPACE "FBattleRoyaleFrameworkModule"

void FBattleRoyaleFrameworkModule::StartupModule()
{
	BRLoadingScreen::Startup();
}

void FBattleRoyaleFrameworkModule::ShutdownModule()
{
	BRLoadingScreen::Shutdown();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FBattleRoyaleFrameworkModule, BattleRoyaleFramework)
