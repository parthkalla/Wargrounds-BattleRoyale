#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BR_ItemTransforms.generated.h"

/**
 * Hand-tuned placement offsets for every gun and piece of gear (asset: /Game/BR_Tuning/DA_BR_ItemTransforms).
 * Each offset is applied on top of the automatic placement; edits show up live while playing in the editor.
 * Keys are the item / gun ids; a missing key means no offset.
 */
UCLASS(BlueprintType)
class BATTLEROYALEFRAMEWORK_API UBR_ItemTransforms : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Gun in the hands, in gun space: X along the barrel, Y to the gun's right, Z up through its top. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guns")
	TMap<FName, FTransform> GunInHand;

	/** Stowed gun (rifles across the back, pistol on the thigh), in the same gun space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guns")
	TMap<FName, FTransform> GunHolstered;

	/** Sights, muzzles and grips on the gun, in mount space (X along the barrel, Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachments")
	TMap<FName, FTransform> Attachments;

	/** Helmets, vests and backpacks while worn, in the item mesh's own space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	TMap<FName, FTransform> Worn;

	/** Grenades, smokes and molotovs held in the right hand, in the item mesh's own space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throwables")
	TMap<FName, FTransform> ThrowableInHand;

	/** Opened parachute canopy, in the canopy's own space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parachute")
	FTransform Parachute = FTransform::Identity;

	/** Adds an identity entry for every gun and item that has none yet. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Tools")
	void FillMissingEntries();

	static FTransform GunInHandFor(FName Id);
	static FTransform GunHolsteredFor(FName Id);
	static FTransform AttachmentFor(FName Id);
	static FTransform WornFor(FName Id);
	static FTransform ThrowableFor(FName Id);
	static FTransform ParachuteOffset();

	/** Changes on every edit of the asset, so cached placements know to rebuild. */
	static uint32 GetVersion();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

private:
	static const UBR_ItemTransforms* Get();
};
