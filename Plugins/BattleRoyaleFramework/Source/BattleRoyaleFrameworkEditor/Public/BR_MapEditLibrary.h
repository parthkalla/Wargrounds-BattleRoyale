#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BR_MapEditLibrary.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** Editor-only helpers used by the map build scripts: landscape sculpting and foliage editing. */
UCLASS()
class BATTLEROYALEFRAMEWORKEDITOR_API UBR_MapEditLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static FString DescribeLandscape(UObject* WorldContext);

	/** Blends heights toward TargetZ: full inside InnerRadius, smooth falloff to OuterRadius. Returns vertices changed. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 SculptCircle(UObject* WorldContext, FVector2D Center, float InnerRadius, float OuterRadius, float TargetZ);

	/** Same as SculptCircle for a rotated rectangle (HalfExtent in local X/Y, Falloff outside it). */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 SculptBox(UObject* WorldContext, FVector2D Center, FVector2D HalfExtent, float YawDeg, float Falloff, float TargetZ);

	/** Blurs heights (box kernel of KernelRadius) blended by Strength inside Radius, fading over Falloff. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 SculptSmooth(UObject* WorldContext, FVector2D Center, float Radius, float Falloff, float KernelRadius, float Strength);

	/** Road bed: sets terrain to the polyline heights (Points Z = ground target) within HalfWidth, fading over Falloff. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 SculptPath(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth, float Falloff);

	/** Vertical traces; returns (GroundZ, 1 if landscape/foliage else 0, NormalZ) per point, Z = -1e9 when nothing hit. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static TArray<FVector> TraceGround(UObject* WorldContext, const TArray<FVector2D>& Points);

	/** Pushes the edited edit-layer data into the final heightmaps and collision. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static bool FinishSculpt(UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 RemoveFoliageInRadius(UObject* WorldContext, FVector Center, float Radius);

	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 AddFoliageInstances(UObject* WorldContext, UStaticMesh* Mesh, const TArray<FTransform>& Transforms, bool bCollision, float CullDistance);

	/** Applies per-size cull distances, shadow and collision settings to every foliage type in the level (trees / bushes / grass by mesh height). Returns the number of types changed. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 OptimizeFoliage(UObject* WorldContext, float TreeCull, float BushCull, float GrassCull);

	/** Vertical offset applied by the Lift* functions to something at WorldZ: 0 below OldWater-Blend, eased up to Delta at OldWater, tapered near the landscape height limit. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static float LiftAmount(UObject* WorldContext, float WorldZ, float OldWater, float Delta, float Blend);

	/** Raises the whole landscape by LiftAmount (seabed stays, land rises). Returns "min max changed". */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static FString LiftTerrain(UObject* WorldContext, float OldWater, float Delta, float Blend);

	/** Moves every foliage instance up by LiftAmount of its current height. Returns instances moved. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 LiftFoliage(UObject* WorldContext, float OldWater, float Delta, float Blend);

	/** Landscape surface height at each XY, ignoring every other actor. -1e9 where there is no landscape. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static TArray<float> LandscapeHeights(UObject* WorldContext, const TArray<FVector2D>& Points);

	/** Adds a landscape spline road through Points (world space, Z = road centre). Mesh is stretched to 2*HalfWidth and MeshThickness tall.
	 *  bDeformTerrain raises/lowers the landscape to the road with SideFalloff. End points within SnapRadius of an existing road control point made by this function reuse it. Returns segments created. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 AddLandscapeRoad(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth, float SideFalloff, bool bDeformTerrain,
		UStaticMesh* Mesh, UMaterialInterface* Material, float MeshThickness, float MeshOffset, float SnapRadius);

	/** Deletes landscape spline segments whose mesh material path starts with MaterialPrefix (and control points left unconnected). Returns segments removed. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 ClearLandscapeRoads(UObject* WorldContext, const FString& MaterialPrefix);

	/** Summary of all landscape spline segments: count, bounds and mesh/material names. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static FString DescribeLandscapeSplines(UObject* WorldContext);

	/** Makes sure a splines edit layer exists, rasterises every landscape spline into it and updates heightmaps and collision. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static bool ApplyLandscapeSplines(UObject* WorldContext);

	/** Removes foliage within HalfWidth of the XY polyline. Returns instances removed. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 RemoveFoliageAlongPath(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth);

	/** Sets foliage instances within HalfWidth of the XY polyline to the landscape height + ZOffset. Returns instances moved. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 SnapFoliageAlongPath(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth, float ZOffset);

	/** World locations of landscape spline control points not connected to a road made with MaterialPrefix materials. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static TArray<FVector> GetLandscapeSplinePoints(UObject* WorldContext, const FString& ExcludePrefix);

	/** Raises those control points by LiftAmount of their height (same curve as LiftTerrain). Returns points moved. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 LiftLandscapeSplinePoints(UObject* WorldContext, const FString& ExcludePrefix, float OldWater, float Delta, float Blend);

	/** Deletes the cached landscape grass maps (which keep their own copy of the heights) and rebuilds them from the current terrain. Returns outdated maps left. */
	UFUNCTION(BlueprintCallable, Category = "BR|MapEdit", meta = (WorldContext = "WorldContext"))
	static int32 RebuildLandscapeGrass(UObject* WorldContext);

private:
	static int32 Sculpt(UObject* WorldContext, const FVector2D& Center, float Reach, TFunctionRef<float(const FVector2D&)> WeightAt, float TargetZ);
};
