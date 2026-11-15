#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_RoadSpline.generated.h"

class USplineComponent;
class USplineMeshComponent;
class UStaticMesh;
class UMaterialInterface;

/** Road ribbon: spline meshes built from a spline so the road can curve and follow terrain. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_RoadSpline : public AActor
{
	GENERATED_BODY()

public:
	ABR_RoadSpline();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Road")
	TObjectPtr<USplineComponent> Spline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road")
	TObjectPtr<UStaticMesh> RoadMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road")
	TObjectPtr<UMaterialInterface> RoadMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road")
	float Width = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road")
	float Thickness = 40.f;

	/** Sets world-space points (road surface height) and rebuilds the meshes. */
	UFUNCTION(BlueprintCallable, Category = "Road")
	void SetRoadPoints(const TArray<FVector>& WorldPoints, float InWidth);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Road")
	void Rebuild();

private:
	UPROPERTY()
	TArray<TObjectPtr<USplineMeshComponent>> Segments;
};
