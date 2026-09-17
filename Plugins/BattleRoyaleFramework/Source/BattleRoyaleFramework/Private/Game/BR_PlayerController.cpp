#include "Game/BR_PlayerController.h"
#include "Actors/BR_Aeroplane.h"
#include "Actors/BR_LootPickup.h"
#include "Components/Combat/BR_WeaponComponent.h"
#include "Components/Player/BR_InventoryComponent.h"
#include "Components/Player/BR_PowerComponent.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"

ABR_PlayerController::ABR_PlayerController()
{
}

void ABR_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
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
		Char->WeaponComponent->StartFire();
	}
}

void ABR_PlayerController::InputFireReleased()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->WeaponComponent->StopFire();
	}
}

void ABR_PlayerController::InputReload()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->WeaponComponent->StartReload();
	}
}

void ABR_PlayerController::InputActivatePower()
{
	if (ABR_Character* Char = Cast<ABR_Character>(GetPawn()))
	{
		Char->PowerComponent->ActivatePower();
	}
}

void ABR_PlayerController::InputJumpFromPlane()
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || !GetWorld())
	{
		return;
	}

	for (TActorIterator<ABR_Aeroplane> It(GetWorld()); It; ++It)
	{
		It->RequestJump(ControlledPawn);
		break;
	}
}

void ABR_PlayerController::InputInteract()
{
	ABR_Character* Char = Cast<ABR_Character>(GetPawn());
	if (!Char || !GetWorld())
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRInteract), false, Char);
	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		Char->GetActorLocation(),
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(250.f),
		Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (ALootPickup* Pickup = Cast<ALootPickup>(Overlap.GetActor()))
		{
			Char->InventoryComponent->TryPickup(Pickup);
			return;
		}
	}
}
