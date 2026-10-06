#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BR_PlayerController.generated.h"

class UUserWidget;

/**
 * BR PlayerController — combat/plane helpers remain BlueprintCallable.
 * Primary Enhanced Input locomotion lives on ABR_Character.
 */
UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ABR_PlayerController();

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|HUD")
	TSubclassOf<UUserWidget> HudWidgetClass;

protected:
	UPROPERTY()
	TObjectPtr<UUserWidget> ActiveHudWidget;
};
