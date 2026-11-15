#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_LootPickup.generated.h"

class UDA_BR_LootItem;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ALootPickup : public AActor
{
	GENERATED_BODY()

public:
	ALootPickup();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Loot")
	void InitializeLoot(UDA_BR_LootItem* InItem, int32 InQuantity = 1);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Loot")
	bool TryClaim(APawn* Claimant);

	UPROPERTY(ReplicatedUsing = OnRep_LootItem, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	TObjectPtr<UDA_BR_LootItem> LootItem;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	int32 Quantity = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Loot")
	bool bClaimed = false;

protected:
	UFUNCTION()
	void OnRep_LootItem();
};
