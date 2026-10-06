#include "Game/BR_PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Game/BR_Character.h"
#include "UI/BR_HUDWidget.h"

ABR_PlayerController::ABR_PlayerController()
{
	HudWidgetClass = UBR_HUDWidget::StaticClass();
}

void ABR_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController() && HudWidgetClass)
	{
		ActiveHudWidget = CreateWidget<UUserWidget>(this, HudWidgetClass);
		if (ActiveHudWidget)
		{
			ActiveHudWidget->AddToViewport(10);
		}
	}
}

void ABR_PlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
}

void ABR_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	// Enhanced Input is bound on ABR_Character::SetupPlayerInputComponent.
	// Keep legacy action binds as fallback for non-Enhanced setups / Blueprints.
	if (!InputComponent)
	{
		return;
	}
	InputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &ABR_PlayerController::InputFirePressed);
	InputComponent->BindAction(TEXT("Fire"), IE_Released, this, &ABR_PlayerController::InputFireReleased);
	InputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &ABR_PlayerController::InputReload);
	InputComponent->BindAction(TEXT("ActivatePower"), IE_Pressed, this, &ABR_PlayerController::InputActivatePower);
	InputComponent->BindAction(TEXT("JumpFromPlane"), IE_Pressed, this, &ABR_PlayerController::InputJumpFromPlane);
	InputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &ABR_PlayerController::InputInteract);
}

void ABR_PlayerController::InputFirePressed()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->RequestFirePressed();
	}
}

void ABR_PlayerController::InputFireReleased()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->RequestFireReleased();
	}
}

void ABR_PlayerController::InputReload()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->RequestReload();
	}
}

void ABR_PlayerController::InputActivatePower()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->RequestActivatePower();
	}
}

void ABR_PlayerController::InputJumpFromPlane()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->RequestJumpFromPlane();
	}
}

void ABR_PlayerController::InputInteract()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->RequestInteract();
	}
}
