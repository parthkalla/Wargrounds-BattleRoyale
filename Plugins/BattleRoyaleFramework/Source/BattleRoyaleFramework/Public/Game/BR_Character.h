#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BR_Character.generated.h"

class UBR_DamageReceiverComponent;
class UBR_WeaponComponent;
class UBR_AmmoComponent;
class UBR_FireComponent;
class UBR_InventoryComponent;
class UBR_SkydiveComponent;
class UBR_SpectatorComponent;
class UBR_PowerComponent;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_Character : public ACharacter
{
	GENERATED_BODY()

public:
	ABR_Character(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;

	UFUNCTION()
	void HandleEliminated(APlayerState* EliminatedPlayer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_DamageReceiverComponent> DamageReceiverComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_WeaponComponent> WeaponComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_AmmoComponent> AmmoComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_FireComponent> FireComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_InventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_SkydiveComponent> SkydiveComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_SpectatorComponent> SpectatorComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_PowerComponent> PowerComponent;
};
