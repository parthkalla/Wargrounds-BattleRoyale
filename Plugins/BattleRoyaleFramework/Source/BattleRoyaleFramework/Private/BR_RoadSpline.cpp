#include "BR_RoadSpline.h"

#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

ABR_RoadSpline::ABR_RoadSpline()
{
	PrimaryActorTick.bCanEverTick = false;
	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	Spline->SetMobility(EComponentMobility::Static);
	RootComponent = Spline;
}

void ABR_RoadSpline::SetRoadPoints(const TArray<FVector>& WorldPoints, float InWidth)
{
	Width = InWidth;
	Spline->ClearSplinePoints(false);
	for (const FVector& P : WorldPoints)
	{
		Spline->AddSplinePoint(P - FVector(0.f, 0.f, Thickness * 0.5f), ESplineCoordinateSpace::World, false);
	}
	Spline->UpdateSpline();
	Rebuild();
}

void ABR_RoadSpline::Rebuild()
{
	for (USplineMeshComponent* Seg : Segments)
	{
		if (Seg)
		{
			RemoveInstanceComponent(Seg);
			Seg->DestroyComponent();
		}
	}
	Segments.Reset();
	if (!RoadMesh)
	{
		return;
	}

	const int32 N = Spline->GetNumberOfSplinePoints();
	const FVector2D Scale(Width / FMath::Max(RoadMesh->GetBounds().BoxExtent.Y * 2.f, 1.f),
		Thickness / FMath::Max(RoadMesh->GetBounds().BoxExtent.Z * 2.f, 1.f));
	for (int32 i = 0; i + 1 < N; ++i)
	{
		FVector P0, T0, P1, T1;
		Spline->GetLocationAndTangentAtSplinePoint(i, P0, T0, ESplineCoordinateSpace::Local);
		Spline->GetLocationAndTangentAtSplinePoint(i + 1, P1, T1, ESplineCoordinateSpace::Local);

		USplineMeshComponent* Seg = NewObject<USplineMeshComponent>(this, NAME_None, RF_Transactional);
		Seg->CreationMethod = EComponentCreationMethod::Instance;
		Seg->SetMobility(EComponentMobility::Static);
		Seg->SetStaticMesh(RoadMesh);
		if (RoadMaterial)
		{
			Seg->SetMaterial(0, RoadMaterial);
		}
		Seg->SetForwardAxis(ESplineMeshAxis::X, false);
		Seg->SetStartAndEnd(P0, T0, P1, T1, false);
		Seg->SetStartScale(Scale, false);
		Seg->SetEndScale(Scale, false);
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetupAttachment(Spline);
		Seg->RegisterComponent();
		Seg->UpdateMesh();
		AddInstanceComponent(Seg);
		Segments.Add(Seg);
	}
}
