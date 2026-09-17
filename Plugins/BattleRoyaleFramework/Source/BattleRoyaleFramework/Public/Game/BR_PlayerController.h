#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BR_PlayerController.generated.h"

class UBR_WeaponComponent;
class UBR_InventoryComponent;
class UBR_PowerComponent;
class ABR_Aeroplane;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ABR_PlayerController();

	virtual void SetupInputComponent() override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Input")
	void InputFirePressed();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Input")
	void InputFireReleased();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Input")
	void InputReload();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Input")
	void InputActivatePower();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Input")
	void InputJumpFromPlane();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Input")
	void InputInteract();
};
