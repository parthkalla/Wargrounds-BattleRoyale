#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OceanCutMaskPainter.generated.h"

class UBoxComponent;
class UTextureRenderTarget2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct FOceanCutStamp
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	float Radius = 5000.f;
};

/**
 * Cuts holes in a flat ocean plane by painting a world-projected mask.
 * Place in level, assign Ocean Plane actor, set MaskWorldSize to plane extent.
 * Black = no water, White = water.
 */
UCLASS(Blueprintable, BlueprintType)
class DEFINITIVEFPSKIT_API AOceanCutMaskPainter : public AActor
{
	GENERATED_BODY()

public:
	AOceanCutMaskPainter();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Clears mask to full water (white), then paints all stamps + this actor's box. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "OceanCut")
	void RebuildMask();

	/** Paint an extra circular cut at a world location (black). */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "OceanCut")
	void PaintCutAtLocation(FVector WorldLocation, float Radius);

	/** Apply / refresh dynamic material on the ocean mesh. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "OceanCut")
	void ApplyToOceanMesh();

	UFUNCTION(BlueprintPure, Category = "OceanCut")
	FVector2D WorldToMaskUV(FVector WorldLocation) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OceanCut")
	TObjectPtr<UBoxComponent> CutVolume;

	/** The ocean plane actor in the level (Static Mesh Actor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	TSoftObjectPtr<AActor> OceanPlaneActor;

	/** Material that samples OceanCutMask with world XY (created by setup script). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	TObjectPtr<UMaterialInterface> CutoutMaterial;

	/** Optional brush material for soft circle stamps (M_OceanCutBrush). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	TObjectPtr<UMaterialInterface> BrushMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	TObjectPtr<UTextureRenderTarget2D> MaskRenderTarget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	int32 MaskResolution = 2048;

	/** World-space size of the mask (should match ocean plane coverage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	FVector2D MaskWorldSize = FVector2D(200000.f, 200000.f);

	/** World XY center of the mask. If Zero, uses this actor / ocean plane location. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	FVector2D MaskCenter = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bAutoCenterOnOceanPlane = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bAutoSizeFromOceanBounds = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bClearToWaterOnRebuild = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bPaintCutVolumeOnRebuild = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bApplyMaterialOnBeginPlay = true;

	/**
	 * If true, replaces ocean material with M_OceanCutoutBase (loses your look).
	 * Leave FALSE — keeps your ocean material and only drives OceanCutMask params.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bReplaceWithCutoutMaterial = false;

	/** If your ocean material has no OceanCutMask param, auto-use CutoutMaterial so the hole is visible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	bool bFallbackToCutoutMaterialIfMissingParam = true;

	/** Minimum stamp size in mask pixels (prevents invisible cuts when MaskWorldSize is huge). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut", meta = (ClampMin = "4"))
	int32 MinStampPixels = 96;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	int32 OceanMaterialSlot = 0;

	/** Extra cut circles (in addition to CutVolume). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OceanCut")
	TArray<FOceanCutStamp> ExtraCutStamps;

	UPROPERTY(BlueprintReadOnly, Category = "OceanCut")
	TObjectPtr<UMaterialInstanceDynamic> OceanMID;

protected:
	void EnsureRenderTarget();
	void SyncCenterAndSizeFromOcean();
	void LoadDefaultAssetsIfNeeded();
	bool MaterialHasOceanCutMask(UMaterialInterface* Material) const;
	UStaticMeshComponent* ResolveOceanMesh() const;
	void PaintCircleUV(FVector2D UVCenter, float RadiusWorld);
	void EditorNotify(const FString& Message) const;
};
