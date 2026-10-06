#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_ItemPickup.generated.h"

class UStaticMeshComponent;

/** An inventory item (ammo, meds) or a piece of equipment lying in the world. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_ItemPickup : public AActor
{
	GENERATED_BODY()

public:
	ABR_ItemPickup();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Server only. Durability < 0 means brand new. */
	void InitPickup(int32 InItem, int32 InCount, float InDurability = -1.f);

	/** Server only: removes up to Amount units; destroys the pickup when empty. Returns units taken. */
	int32 Take(APawn* Claimant, int32 Amount);

	int32 GetItem() const { return Item; }
	int32 GetCount() const { return Count; }
	float GetDurability() const { return Durability; }

	/** Server: spawns a pickup on the ground below Location. */
	static ABR_ItemPickup* SpawnDrop(UWorld* World, int32 Item, int32 Count, const FVector& Location, AActor* Ignore, float Durability = -1.f);

	static constexpr float PickupRange = 260.f;

protected:
	UFUNCTION()
	void OnRep_Item();

	void RefreshVisual();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(ReplicatedUsing = OnRep_Item)
	int32 Item = INDEX_NONE;

	UPROPERTY(Replicated)
	int32 Count = 0;

	UPROPERTY(Replicated)
	float Durability = -1.f;

	bool bEmpty = false;
};
