#include "BattleRoyaleFramework.h"
#include "UI/BR_LoadingScreen.h"
#include "Components/BR_ThirdPersonCameraComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"

#define LOCTEXT_NAMESPACE "FBattleRoyaleFrameworkModule"

void FBattleRoyaleFrameworkModule::StartupModule()
{
	BRLoadingScreen::Startup();
	WorldInitializedActorsHandle = FWorldDelegates::OnWorldInitializedActors.AddRaw(this, &FBattleRoyaleFrameworkModule::OnWorldInitializedActors);
	GameModePostLoginHandle = FGameModeEvents::OnGameModePostLoginEvent().AddRaw(this, &FBattleRoyaleFrameworkModule::OnGameModePostLogin);
	ThirdPersonTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FBattleRoyaleFrameworkModule::TickThirdPersonBridge), 0.25f);
}

void FBattleRoyaleFrameworkModule::ShutdownModule()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitializedActorsHandle);
	FGameModeEvents::OnGameModePostLoginEvent().Remove(GameModePostLoginHandle);
	FTSTicker::GetCoreTicker().RemoveTicker(ThirdPersonTickerHandle);
	BRLoadingScreen::Shutdown();
}

void FBattleRoyaleFrameworkModule::OnWorldInitializedActors(const FActorsInitializedParams& Params)
{
	UWorld* World = Params.World;
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	for (TActorIterator<ACharacter> It(World); It; ++It)
	{
		ACharacter* Character = *It;
		if (!Character || Character->FindComponentByClass<UBR_ThirdPersonCameraComponent>())
		{
			continue;
		}

		if (UBR_ThirdPersonCameraComponent* Bridge = NewObject<UBR_ThirdPersonCameraComponent>(Character, TEXT("ThirdPersonCameraBridge")))
		{
			Bridge->RegisterComponent();
		}
	}
}

void FBattleRoyaleFrameworkModule::OnGameModePostLogin(AGameModeBase* GameMode, APlayerController* NewPlayer)
{
	if (!GameMode || !NewPlayer)
	{
		return;
	}

	if (ACharacter* Character = Cast<ACharacter>(NewPlayer->GetPawn()))
	{
		if (!Character->FindComponentByClass<UBR_ThirdPersonCameraComponent>())
		{
			if (UBR_ThirdPersonCameraComponent* Bridge = NewObject<UBR_ThirdPersonCameraComponent>(Character, TEXT("ThirdPersonCameraBridge")))
			{
				Bridge->RegisterComponent();
			}
		}
	}
}

bool FBattleRoyaleFrameworkModule::TickThirdPersonBridge(float DeltaTime)
{
	if (!GEngine)
	{
		return true;
	}

	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* World = Context.World();
		if (!World || !World->IsGameWorld())
		{
			continue;
		}

		for (TActorIterator<APlayerController> It(World); It; ++It)
		{
			ACharacter* Character = Cast<ACharacter>(It->GetPawn());
			if (!Character || Character->FindComponentByClass<UBR_ThirdPersonCameraComponent>())
			{
				continue;
			}

			if (UBR_ThirdPersonCameraComponent* Bridge = NewObject<UBR_ThirdPersonCameraComponent>(Character, TEXT("ThirdPersonCameraBridge")))
			{
				Bridge->RegisterComponent();
			}
		}
	}

	return true;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FBattleRoyaleFrameworkModule, BattleRoyaleFramework)
