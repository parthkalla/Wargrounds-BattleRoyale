#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_InventoryComponent.generated.h"

class ALootPickup;
class UDA_BR_LootItem;

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_InventoryComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_InventoryComponent(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Inventory")
	void TryPickup(ALootPickup* Pickup);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerRequestPickup(ALootPickup* Pickup);

	UFUNCTION(Client, Reliable)
	void ClientNotifyPickup(UDA_BR_LootItem* Item);
};
