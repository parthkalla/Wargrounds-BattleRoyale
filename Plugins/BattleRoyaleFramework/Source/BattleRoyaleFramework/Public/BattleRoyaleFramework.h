#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Containers/Ticker.h"

class AGameModeBase;
class APlayerController;

class FBattleRoyaleFrameworkModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void OnWorldInitializedActors(const FActorsInitializedParams& Params);
	void OnGameModePostLogin(AGameModeBase* GameMode, APlayerController* NewPlayer);
	bool TickThirdPersonBridge(float DeltaTime);
	FDelegateHandle WorldInitializedActorsHandle;
	FDelegateHandle GameModePostLoginHandle;
	FTSTicker::FDelegateHandle ThirdPersonTickerHandle;
};
