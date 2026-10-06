#include "BR_MapEditLibrary.h"

#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Landscape.h"
#include "LandscapeProxy.h"
#include "LandscapeInfo.h"
#include "LandscapeEdit.h"
#include "LandscapeEditLayer.h"
#include "LandscapeDataAccess.h"
#include "InstancedFoliageActor.h"
#include "InstancedFoliage.h"
#include "FoliageType_InstancedStaticMesh.h"
#include "LandscapeSplinesComponent.h"
#include "LandscapeSplineControlPoint.h"
#include "LandscapeSplineSegment.h"
#include "Materials/MaterialInterface.h"

namespace
{
	UWorld* ResolveWorld(UObject* WorldContext)
	{
		return GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	}

	ALandscape* FindLandscape(UWorld* World)
	{
		if (!World)
		{
			return nullptr;
		}
		for (TActorIterator<ALandscape> It(World); It; ++It)
		{
			return *It;
		}
		return nullptr;
	}

	FGuid BaseLayerGuid(ALandscape* Landscape)
	{
		const ULandscapeEditLayerBase* Layer = Landscape->GetEditLayerConst(0);
		return Layer ? Layer->GetGuid() : FGuid();
	}
}

FString UBR_MapEditLibrary::DescribeLandscape(UObject* WorldContext)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape)
	{
		return TEXT("no landscape");
	}
	ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
	int32 MinX = 0, MinY = 0, MaxX = 0, MaxY = 0;
	if (Info)
	{
		Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY);
	}
	const FTransform T = Landscape->GetActorTransform();
	return FString::Printf(TEXT("name=%s layers=%d extent=(%d,%d)-(%d,%d) loc=%s scale=%s rot=%s"),
		*Landscape->GetActorLabel(), Landscape->GetEditLayersConst().Num(), MinX, MinY, MaxX, MaxY,
		*T.GetLocation().ToString(), *T.GetScale3D().ToString(), *T.GetRotation().Rotator().ToString());
}

int32 UBR_MapEditLibrary::Sculpt(UObject* WorldContext, const FVector2D& Center, float Reach, TFunctionRef<float(const FVector2D&)> WeightAt, float TargetZ)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	ULandscapeInfo* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
	if (!Info)
	{
		return -1;
	}

	const FTransform T = Landscape->GetActorTransform();
	const FVector Scale = T.GetScale3D();
	const FVector LocalCenter = T.InverseTransformPosition(FVector(Center, 0.0));
	const double ReachX = Reach / FMath::Abs(Scale.X);
	const double ReachY = Reach / FMath::Abs(Scale.Y);

	int32 MinX = 0, MinY = 0, MaxX = 0, MaxY = 0;
	Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY);
	int32 X1 = FMath::Clamp(FMath::FloorToInt(LocalCenter.X - ReachX), MinX, MaxX);
	int32 Y1 = FMath::Clamp(FMath::FloorToInt(LocalCenter.Y - ReachY), MinY, MaxY);
	int32 X2 = FMath::Clamp(FMath::CeilToInt(LocalCenter.X + ReachX), MinX, MaxX);
	int32 Y2 = FMath::Clamp(FMath::CeilToInt(LocalCenter.Y + ReachY), MinY, MaxY);
	if (X2 <= X1 || Y2 <= Y1)
	{
		return 0;
	}

	const float TargetLocal = (TargetZ - T.GetLocation().Z) / Scale.Z;
	const float TargetTex = FMath::Clamp(TargetLocal * LANDSCAPE_INV_ZSCALE + LandscapeDataAccess::MidValue, 0.f, 65535.f);

	Landscape->Modify();
	FLandscapeEditDataInterface Edit(Info, BaseLayerGuid(Landscape));
	const int32 W = X2 - X1 + 1;
	const int32 H = Y2 - Y1 + 1;
	TArray<uint16> Data;
	Data.SetNumZeroed(W * H);
	Edit.GetHeightData(X1, Y1, X2, Y2, Data.GetData(), 0);

	int32 Changed = 0;
	for (int32 Y = 0; Y < H; ++Y)
	{
		for (int32 X = 0; X < W; ++X)
		{
			const FVector World = T.TransformPosition(FVector(X1 + X, Y1 + Y, 0.0));
			const float Wgt = WeightAt(FVector2D(World.X, World.Y));
			if (Wgt <= 0.f)
			{
				continue;
			}
			uint16& V = Data[Y * W + X];
			const float NewV = FMath::Lerp(static_cast<float>(V), TargetTex, FMath::Clamp(Wgt, 0.f, 1.f));
			const uint16 NewU = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(NewV), 0, 65535));
			if (NewU != V)
			{
				V = NewU;
				++Changed;
			}
		}
	}

	if (Changed > 0)
	{
		Edit.SetHeightData(X1, Y1, X2, Y2, Data.GetData(), 0, true);
		Edit.Flush();
	}
	return Changed;
}

int32 UBR_MapEditLibrary::SculptCircle(UObject* WorldContext, FVector2D Center, float InnerRadius, float OuterRadius, float TargetZ)
{
	const float Outer = FMath::Max(OuterRadius, InnerRadius + 1.f);
	return Sculpt(WorldContext, Center, Outer, [&](const FVector2D& P)
	{
		const float D = FVector2D::Distance(P, Center);
		if (D <= InnerRadius)
		{
			return 1.f;
		}
		const float A = 1.f - FMath::Clamp((D - InnerRadius) / (Outer - InnerRadius), 0.f, 1.f);
		return A * A * (3.f - 2.f * A);
	}, TargetZ);
}

int32 UBR_MapEditLibrary::SculptBox(UObject* WorldContext, FVector2D Center, FVector2D HalfExtent, float YawDeg, float Falloff, float TargetZ)
{
	const float C = FMath::Cos(FMath::DegreesToRadians(YawDeg));
	const float S = FMath::Sin(FMath::DegreesToRadians(YawDeg));
	const float Fall = FMath::Max(Falloff, 1.f);
	return Sculpt(WorldContext, Center, HalfExtent.Size() + Fall, [&](const FVector2D& P)
	{
		const FVector2D R = P - Center;
		const float LX = FMath::Abs(R.X * C + R.Y * S) - HalfExtent.X;
		const float LY = FMath::Abs(-R.X * S + R.Y * C) - HalfExtent.Y;
		const float D = FVector2D(FMath::Max(LX, 0.f), FMath::Max(LY, 0.f)).Size();
		const float A = 1.f - FMath::Clamp(D / Fall, 0.f, 1.f);
		return A * A * (3.f - 2.f * A);
	}, TargetZ);
}

namespace
{
	struct FRegion
	{
		ALandscape* Landscape = nullptr;
		ULandscapeInfo* Info = nullptr;
		FTransform T;
		int32 X1 = 0, Y1 = 0, X2 = 0, Y2 = 0, W = 0, H = 0;
		TArray<uint16> Data;

		FVector2D VertexWorld(int32 X, int32 Y) const
		{
			const FVector P = T.TransformPosition(FVector(X1 + X, Y1 + Y, 0.0));
			return FVector2D(P.X, P.Y);
		}
		float ToTex(float WorldZ) const
		{
			const float Local = (WorldZ - T.GetLocation().Z) / T.GetScale3D().Z;
			return FMath::Clamp(Local * LANDSCAPE_INV_ZSCALE + LandscapeDataAccess::MidValue, 0.f, 65535.f);
		}
	};

	bool ReadRegion(UObject* WorldContext, const FBox2D& Box, FRegion& R)
	{
		R.Landscape = FindLandscape(ResolveWorld(WorldContext));
		R.Info = R.Landscape ? R.Landscape->GetLandscapeInfo() : nullptr;
		if (!R.Info)
		{
			return false;
		}
		R.T = R.Landscape->GetActorTransform();
		const FVector A = R.T.InverseTransformPosition(FVector(Box.Min, 0.0));
		const FVector B = R.T.InverseTransformPosition(FVector(Box.Max, 0.0));
		int32 MinX = 0, MinY = 0, MaxX = 0, MaxY = 0;
		R.Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY);
		R.X1 = FMath::Clamp(FMath::FloorToInt(FMath::Min(A.X, B.X)), MinX, MaxX);
		R.Y1 = FMath::Clamp(FMath::FloorToInt(FMath::Min(A.Y, B.Y)), MinY, MaxY);
		R.X2 = FMath::Clamp(FMath::CeilToInt(FMath::Max(A.X, B.X)), MinX, MaxX);
		R.Y2 = FMath::Clamp(FMath::CeilToInt(FMath::Max(A.Y, B.Y)), MinY, MaxY);
		if (R.X2 <= R.X1 || R.Y2 <= R.Y1)
		{
			return false;
		}
		R.W = R.X2 - R.X1 + 1;
		R.H = R.Y2 - R.Y1 + 1;
		R.Data.SetNumZeroed(R.W * R.H);
		FLandscapeEditDataInterface Edit(R.Info, BaseLayerGuid(R.Landscape));
		Edit.GetHeightData(R.X1, R.Y1, R.X2, R.Y2, R.Data.GetData(), 0);
		return true;
	}

	void WriteRegion(FRegion& R)
	{
		R.Landscape->Modify();
		FLandscapeEditDataInterface Edit(R.Info, BaseLayerGuid(R.Landscape));
		Edit.SetHeightData(R.X1, R.Y1, R.X2, R.Y2, R.Data.GetData(), 0, true);
		Edit.Flush();
	}

	float Smooth01(float A)
	{
		A = FMath::Clamp(A, 0.f, 1.f);
		return A * A * (3.f - 2.f * A);
	}
}

int32 UBR_MapEditLibrary::SculptSmooth(UObject* WorldContext, FVector2D Center, float Radius, float Falloff, float KernelRadius, float Strength)
{
	const float Reach = Radius + Falloff + KernelRadius;
	FRegion R;
	if (!ReadRegion(WorldContext, FBox2D(Center - FVector2D(Reach), Center + FVector2D(Reach)), R))
	{
		return -1;
	}
	const int32 K = FMath::Max(1, FMath::RoundToInt(KernelRadius / FMath::Abs(R.T.GetScale3D().X)));
	TArray<double> Sat;
	Sat.SetNumZeroed((R.W + 1) * (R.H + 1));
	for (int32 Y = 0; Y < R.H; ++Y)
	{
		double Row = 0.0;
		for (int32 X = 0; X < R.W; ++X)
		{
			Row += R.Data[Y * R.W + X];
			Sat[(Y + 1) * (R.W + 1) + X + 1] = Sat[Y * (R.W + 1) + X + 1] + Row;
		}
	}
	TArray<uint16> Out = R.Data;
	int32 Changed = 0;
	for (int32 Y = 0; Y < R.H; ++Y)
	{
		for (int32 X = 0; X < R.W; ++X)
		{
			const float D = FVector2D::Distance(R.VertexWorld(X, Y), Center);
			const float Wgt = (D <= Radius ? 1.f : Smooth01(1.f - (D - Radius) / FMath::Max(Falloff, 1.f))) * Strength;
			if (Wgt <= 0.f)
			{
				continue;
			}
			const int32 AX = FMath::Max(0, X - K), AY = FMath::Max(0, Y - K);
			const int32 BX = FMath::Min(R.W - 1, X + K), BY = FMath::Min(R.H - 1, Y + K);
			const double Sum = Sat[(BY + 1) * (R.W + 1) + BX + 1] - Sat[AY * (R.W + 1) + BX + 1] - Sat[(BY + 1) * (R.W + 1) + AX] + Sat[AY * (R.W + 1) + AX];
			const double Mean = Sum / ((BX - AX + 1) * (BY - AY + 1));
			const uint16 NewU = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<double>(R.Data[Y * R.W + X]), Mean, static_cast<double>(FMath::Min(Wgt, 1.f)))), 0, 65535));
			if (NewU != Out[Y * R.W + X])
			{
				Out[Y * R.W + X] = NewU;
				++Changed;
			}
		}
	}
	R.Data = MoveTemp(Out);
	if (Changed > 0)
	{
		WriteRegion(R);
	}
	return Changed;
}

int32 UBR_MapEditLibrary::SculptPath(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth, float Falloff)
{
	if (Points.Num() < 2)
	{
		return 0;
	}
	FBox2D Box(ForceInit);
	for (const FVector& P : Points)
	{
		Box += FVector2D(P.X, P.Y);
	}
	const float Reach = HalfWidth + Falloff;
	Box = Box.ExpandBy(Reach);
	FRegion R;
	if (!ReadRegion(WorldContext, Box, R))
	{
		return -1;
	}
	int32 Changed = 0;
	for (int32 Y = 0; Y < R.H; ++Y)
	{
		for (int32 X = 0; X < R.W; ++X)
		{
			const FVector2D P = R.VertexWorld(X, Y);
			float Best = TNumericLimits<float>::Max();
			float BestZ = 0.f;
			for (int32 i = 0; i + 1 < Points.Num(); ++i)
			{
				const FVector2D A(Points[i].X, Points[i].Y), B(Points[i + 1].X, Points[i + 1].Y);
				const FVector2D AB = B - A;
				const float Len2 = AB.SizeSquared();
				const float Tp = Len2 > 1.f ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f) : 0.f;
				const float D = FVector2D::Distance(P, A + AB * Tp);
				if (D < Best)
				{
					Best = D;
					BestZ = FMath::Lerp(Points[i].Z, Points[i + 1].Z, Tp);
				}
			}
			if (Best > Reach)
			{
				continue;
			}
			const float Wgt = Best <= HalfWidth ? 1.f : Smooth01(1.f - (Best - HalfWidth) / FMath::Max(Falloff, 1.f));
			uint16& V = R.Data[Y * R.W + X];
			const uint16 NewU = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(static_cast<float>(V), R.ToTex(BestZ), Wgt)), 0, 65535));
			if (NewU != V)
			{
				V = NewU;
				++Changed;
			}
		}
	}
	if (Changed > 0)
	{
		WriteRegion(R);
	}
	return Changed;
}

TArray<FVector> UBR_MapEditLibrary::TraceGround(UObject* WorldContext, const TArray<FVector2D>& Points)
{
	TArray<FVector> Out;
	Out.Reserve(Points.Num());
	UWorld* World = ResolveWorld(WorldContext);
	if (!World)
	{
		return Out;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRTraceGround), true);
	for (const FVector2D& P : Points)
	{
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, FVector(P, 60000.0), FVector(P, -20000.0), ECC_Visibility, Params))
		{
			const AActor* A = Hit.GetActor();
			const bool bGround = A && (A->IsA<ALandscapeProxy>() || A->IsA<AInstancedFoliageActor>());
			Out.Add(FVector(Hit.ImpactPoint.Z, bGround ? 1.0 : 0.0, Hit.ImpactNormal.Z));
		}
		else
		{
			Out.Add(FVector(-1.0e9, 0.0, 0.0));
		}
	}
	return Out;
}

bool UBR_MapEditLibrary::FinishSculpt(UObject* WorldContext)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape)
	{
		return false;
	}
	Landscape->RequestLayersContentUpdateForceAll();
	Landscape->ForceUpdateLayersContent();
	Landscape->MarkPackageDirty();
	return true;
}

int32 UBR_MapEditLibrary::RemoveFoliageInRadius(UObject* WorldContext, FVector Center, float Radius)
{
	UWorld* World = ResolveWorld(WorldContext);
	if (!World)
	{
		return -1;
	}
	const double R2 = static_cast<double>(Radius) * Radius;
	int32 Removed = 0;
	for (TActorIterator<AInstancedFoliageActor> It(World); It; ++It)
	{
		AInstancedFoliageActor* IFA = *It;
		IFA->Modify();
		IFA->ForEachFoliageInfo([&](UFoliageType* Type, FFoliageInfo& Info)
		{
			TArray<int32> Remove;
			for (int32 i = 0; i < Info.Instances.Num(); ++i)
			{
				const FVector& L = Info.Instances[i].Location;
				if (FMath::Square(L.X - Center.X) + FMath::Square(L.Y - Center.Y) <= R2)
				{
					Remove.Add(i);
				}
			}
			if (Remove.Num() > 0)
			{
				Info.RemoveInstances(Remove, true);
				Removed += Remove.Num();
			}
			return true;
		});
	}
	return Removed;
}

int32 UBR_MapEditLibrary::AddFoliageInstances(UObject* WorldContext, UStaticMesh* Mesh, const TArray<FTransform>& Transforms, bool bCollision, float CullDistance)
{
	UWorld* World = ResolveWorld(WorldContext);
	if (!World || !Mesh || Transforms.Num() == 0)
	{
		return 0;
	}
	AInstancedFoliageActor* IFA = AInstancedFoliageActor::GetInstancedFoliageActorForCurrentLevel(World, true);
	if (!IFA)
	{
		return 0;
	}
	IFA->Modify();

	UFoliageType* Type = nullptr;
	FFoliageInfo* Info = nullptr;
	IFA->ForEachFoliageInfo([&](UFoliageType* T, FFoliageInfo& I)
	{
		const UFoliageType_InstancedStaticMesh* ISM = Cast<UFoliageType_InstancedStaticMesh>(T);
		if (ISM && ISM->GetStaticMesh() == Mesh)
		{
			Type = T;
			Info = &I;
			return false;
		}
		return true;
	});

	if (!Info)
	{
		UFoliageType_InstancedStaticMesh* Defaults = NewObject<UFoliageType_InstancedStaticMesh>(GetTransientPackage());
		Defaults->SetStaticMesh(Mesh);
		Defaults->CullDistance.Min = 0;
		Defaults->CullDistance.Max = FMath::RoundToInt(CullDistance);
		Defaults->BodyInstance.SetCollisionProfileName(bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Defaults->CastShadow = true;
		Info = IFA->AddMesh(Mesh, &Type, Defaults);
	}
	if (!Info || !Type)
	{
		return 0;
	}

	TArray<FFoliageInstance> Instances;
	Instances.Reserve(Transforms.Num());
	for (const FTransform& Xf : Transforms)
	{
		FFoliageInstance& Inst = Instances.AddDefaulted_GetRef();
		Inst.Location = Xf.GetLocation();
		Inst.Rotation = Xf.Rotator();
		Inst.DrawScale3D = FVector3f(Xf.GetScale3D());
		Inst.ZOffset = 0.f;
	}
	TArray<const FFoliageInstance*> Ptrs;
	Ptrs.Reserve(Instances.Num());
	for (const FFoliageInstance& Inst : Instances)
	{
		Ptrs.Add(&Inst);
	}
	Info->AddInstances(Type, Ptrs);
	Info->Refresh(false, true);
	return Instances.Num();
}

int32 UBR_MapEditLibrary::OptimizeFoliage(UObject* WorldContext, float TreeCull, float BushCull, float GrassCull)
{
	UWorld* World = ResolveWorld(WorldContext);
	if (!World)
	{
		return -1;
	}
	int32 Changed = 0;
	for (TActorIterator<AInstancedFoliageActor> It(World); It; ++It)
	{
		AInstancedFoliageActor* IFA = *It;
		IFA->Modify();
		TArray<UFoliageType*> Types;
		IFA->ForEachFoliageInfo([&](UFoliageType* Type, FFoliageInfo& Info)
		{
			Types.Add(Type);
			return true;
		});
		for (UFoliageType* Type : Types)
		{
			UFoliageType_InstancedStaticMesh* ISM = Cast<UFoliageType_InstancedStaticMesh>(Type);
			UStaticMesh* Mesh = ISM ? ISM->GetStaticMesh() : nullptr;
			if (!Mesh)
			{
				continue;
			}
			const float Height = Mesh->GetBounds().BoxExtent.Z * 2.f;
			const bool bTree = Height > 600.f;
			const bool bBush = !bTree && Height > 140.f;
			const float Cull = bTree ? TreeCull : (bBush ? BushCull : GrassCull);

			Type->Modify();
			Type->CullDistance.Min = FMath::RoundToInt(Cull * 0.8f);
			Type->CullDistance.Max = FMath::RoundToInt(Cull);
			Type->CastShadow = bTree;
			Type->bCastDynamicShadow = bTree;
			Type->bAffectDistanceFieldLighting = false;
			Type->bAffectDynamicIndirectLighting = false;
			Type->bVisibleInRayTracing = false;
			Type->bEnableDensityScaling = !bTree;
			Type->bEnableCullDistanceScaling = true;
			Type->WorldPositionOffsetDisableDistance = FMath::RoundToInt(bTree ? 6000.f : 2500.f);
			if (!bTree)
			{
				Type->BodyInstance.SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			}
			IFA->NotifyFoliageTypeChanged(Type, false);
			++Changed;
		}
	}
	return Changed;
}

namespace
{
	double LandscapeMaxZ(ALandscape* Landscape)
	{
		const FTransform T = Landscape->GetActorTransform();
		return T.GetLocation().Z + (65535.0 - LandscapeDataAccess::MidValue) * LANDSCAPE_ZSCALE * T.GetScale3D().Z;
	}

	double Lift(double Z, double OldWater, double Delta, double Blend, double MaxZ)
	{
		if (Z <= OldWater - Blend)
		{
			return 0.0;
		}
		if (Z < OldWater)
		{
			const double A = (Z - (OldWater - Blend)) / Blend;
			return Delta * A * A * (3.0 - 2.0 * A);
		}
		const double Top = MaxZ - 2.0 * Delta;
		if (Z > Top)
		{
			return FMath::Max(0.0, Delta * (MaxZ - Z) / (2.0 * Delta));
		}
		return Delta;
	}
}

float UBR_MapEditLibrary::LiftAmount(UObject* WorldContext, float WorldZ, float OldWater, float Delta, float Blend)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape)
	{
		return 0.f;
	}
	return static_cast<float>(Lift(WorldZ, OldWater, Delta, FMath::Max(Blend, 1.f), LandscapeMaxZ(Landscape)));
}

FString UBR_MapEditLibrary::LiftTerrain(UObject* WorldContext, float OldWater, float Delta, float Blend)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	ULandscapeInfo* Info = Landscape ? Landscape->GetLandscapeInfo() : nullptr;
	if (!Info)
	{
		return TEXT("no landscape");
	}
	const FTransform T = Landscape->GetActorTransform();
	const double ZScale = LANDSCAPE_ZSCALE * T.GetScale3D().Z;
	const double Z0 = T.GetLocation().Z;
	const double MaxZ = LandscapeMaxZ(Landscape);
	const double Bl = FMath::Max<double>(Blend, 1.0);

	int32 MinX = 0, MinY = 0, MaxX = 0, MaxY = 0;
	Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY);
	Landscape->Modify();
	FLandscapeEditDataInterface Edit(Info, BaseLayerGuid(Landscape));

	double Lo = 1e9, Hi = -1e9;
	int64 Changed = 0;
	const int32 W = MaxX - MinX + 1;
	for (int32 Y1 = MinY; Y1 <= MaxY; Y1 += 256)
	{
		const int32 Y2 = FMath::Min(Y1 + 255, MaxY);
		const int32 H = Y2 - Y1 + 1;
		TArray<uint16> Data;
		Data.SetNumZeroed(W * H);
		int32 RX1 = MinX, RY1 = Y1, RX2 = MaxX, RY2 = Y2;
		Edit.GetHeightData(RX1, RY1, RX2, RY2, Data.GetData(), 0);
		bool bAny = false;
		for (uint16& V : Data)
		{
			const double Z = Z0 + (static_cast<double>(V) - LandscapeDataAccess::MidValue) * ZScale;
			Lo = FMath::Min(Lo, Z);
			Hi = FMath::Max(Hi, Z);
			const double L = Lift(Z, OldWater, Delta, Bl, MaxZ);
			if (L <= 0.0)
			{
				continue;
			}
			const uint16 NewU = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt((Z + L - Z0) / ZScale + LandscapeDataAccess::MidValue), 0, 65535));
			if (NewU != V)
			{
				V = NewU;
				bAny = true;
				++Changed;
			}
		}
		if (bAny)
		{
			Edit.SetHeightData(MinX, Y1, MaxX, Y2, Data.GetData(), 0, true);
		}
	}
	Edit.Flush();
	return FString::Printf(TEXT("%.0f %.0f %lld maxz=%.0f"), Lo, Hi, Changed, MaxZ);
}

int32 UBR_MapEditLibrary::LiftFoliage(UObject* WorldContext, float OldWater, float Delta, float Blend)
{
	UWorld* World = ResolveWorld(WorldContext);
	ALandscape* Landscape = FindLandscape(World);
	if (!Landscape)
	{
		return -1;
	}
	const double MaxZ = LandscapeMaxZ(Landscape);
	const double Bl = FMath::Max<double>(Blend, 1.0);
	int32 Moved = 0;
	for (TActorIterator<AInstancedFoliageActor> It(World); It; ++It)
	{
		AInstancedFoliageActor* IFA = *It;
		IFA->Modify();
		IFA->ForEachFoliageInfo([&](UFoliageType* Type, FFoliageInfo& Info)
		{
			TArray<int32> Idx;
			TArray<double> Offs;
			for (int32 i = 0; i < Info.Instances.Num(); ++i)
			{
				const double L = Lift(Info.Instances[i].Location.Z, OldWater, Delta, Bl, MaxZ);
				if (L > 0.0)
				{
					Idx.Add(i);
					Offs.Add(L);
				}
			}
			if (Idx.Num() > 0)
			{
				Info.PreMoveInstances(Idx);
				for (int32 k = 0; k < Idx.Num(); ++k)
				{
					Info.Instances[Idx[k]].Location.Z += Offs[k];
				}
				Info.PostMoveInstances(Idx, true);
				Moved += Idx.Num();
			}
			return true;
		});
	}
	return Moved;
}

TArray<float> UBR_MapEditLibrary::LandscapeHeights(UObject* WorldContext, const TArray<FVector2D>& Points)
{
	TArray<float> Out;
	Out.Init(-1.0e9f, Points.Num());
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape)
	{
		return Out;
	}
	for (int32 i = 0; i < Points.Num(); ++i)
	{
		const TOptional<float> Z = Landscape->GetHeightAtLocation(FVector(Points[i], 0.0), EHeightfieldSource::Complex);
		if (Z.IsSet())
		{
			Out[i] = Z.GetValue();
		}
	}
	return Out;
}

namespace
{
	bool IsRoadSegment(const ULandscapeSplineSegment* Seg, const FString& Prefix)
	{
		for (const FLandscapeSplineMeshEntry& E : Seg->SplineMeshes)
		{
			for (const TObjectPtr<UMaterialInterface>& M : E.MaterialOverrides)
			{
				if (M && M->GetPathName().StartsWith(Prefix))
				{
					return true;
				}
			}
		}
		return false;
	}

	const TCHAR* GBRRoadPrefix = TEXT("/Game/BR_Buildings/");

	ULandscapeSplinesComponent* GetOrCreateSplines(ALandscape* Landscape)
	{
		ULandscapeSplinesComponent* Splines = Landscape->GetSplinesComponent();
		if (!Splines)
		{
			Landscape->Modify();
			Landscape->CreateSplineComponent();
			Splines = Landscape->GetSplinesComponent();
		}
		return Splines;
	}

	void EnsureSplinesLayer(ALandscape* Landscape)
	{
		if (!Landscape->FindEditLayerOfTypeConst(ULandscapeEditLayerSplines::StaticClass()))
		{
			Landscape->CreateLayer(FName(TEXT("Splines")), ULandscapeEditLayerSplines::StaticClass());
		}
	}
}

int32 UBR_MapEditLibrary::AddLandscapeRoad(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth, float SideFalloff, bool bDeformTerrain,
	UStaticMesh* Mesh, UMaterialInterface* Material, float MeshThickness, float MeshOffset, float SnapRadius)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape || Points.Num() < 2 || !Mesh)
	{
		return -1;
	}
	EnsureSplinesLayer(Landscape);
	ULandscapeSplinesComponent* Splines = GetOrCreateSplines(Landscape);
	if (!Splines)
	{
		return -1;
	}
	Splines->Modify();
	const FTransform SplineToWorld = Splines->GetComponentTransform();

	auto FindSnap = [&](const FVector& Local) -> ULandscapeSplineControlPoint*
	{
		if (SnapRadius <= 0.f)
		{
			return nullptr;
		}
		ULandscapeSplineControlPoint* Best = nullptr;
		double BestD = FMath::Square(static_cast<double>(SnapRadius));
		for (ULandscapeSplineControlPoint* CP : Splines->GetControlPoints())
		{
			if (!CP || CP->ConnectedSegments.Num() == 0 || !CP->ConnectedSegments[0].Segment || !IsRoadSegment(CP->ConnectedSegments[0].Segment, GBRRoadPrefix))
			{
				continue;
			}
			const double D = FVector::DistSquared2D(CP->Location, Local);
			if (D < BestD)
			{
				BestD = D;
				Best = CP;
			}
		}
		return Best;
	};

	TArray<ULandscapeSplineControlPoint*> CPs;
	for (int32 i = 0; i < Points.Num(); ++i)
	{
		const FVector Local = SplineToWorld.InverseTransformPosition(Points[i]);
		ULandscapeSplineControlPoint* CP = (i == 0 || i == Points.Num() - 1) ? FindSnap(Local) : nullptr;
		if (!CP)
		{
			CP = NewObject<ULandscapeSplineControlPoint>(Splines, NAME_None, RF_Transactional);
			CP->Location = Local;
			CP->Width = HalfWidth;
			CP->LayerWidthRatio = 1.f;
			CP->SideFalloff = SideFalloff;
			CP->EndFalloff = SideFalloff;
			CP->SegmentMeshOffset = MeshOffset;
			CP->bRaiseTerrain = bDeformTerrain;
			CP->bLowerTerrain = bDeformTerrain;
			Splines->GetControlPoints().Add(CP);
		}
		else
		{
			CP->Modify();
		}
		CPs.Add(CP);
	}

	FLandscapeSplineMeshEntry Entry;
	Entry.Mesh = Mesh;
	if (Material)
	{
		Entry.MaterialOverrides.Add(Material);
	}
	Entry.bCenterH = true;
	Entry.bScaleToWidth = true;
	Entry.bNoZScaling = true;
	Entry.Scale = FVector(1.0, 1.0, MeshThickness / FMath::Max(1.0, Mesh->GetBounds().BoxExtent.Z * 2.0));
	Entry.ForwardAxis = ESplineMeshAxis::X;
	Entry.UpAxis = ESplineMeshAxis::Z;

	TArray<ULandscapeSplineSegment*> Segs;
	for (int32 i = 0; i + 1 < CPs.Num(); ++i)
	{
		ULandscapeSplineControlPoint* A = CPs[i];
		ULandscapeSplineControlPoint* B = CPs[i + 1];
		if (A == B)
		{
			continue;
		}
		ULandscapeSplineSegment* Seg = NewObject<ULandscapeSplineSegment>(Splines, NAME_None, RF_Transactional);
		Seg->Connections[0].ControlPoint = A;
		Seg->Connections[1].ControlPoint = B;
		const float Len = static_cast<float>(FVector::Dist(A->Location, B->Location));
		Seg->Connections[0].TangentLen = Len;
		Seg->Connections[1].TangentLen = Len;
		Seg->bRaiseTerrain = bDeformTerrain;
		Seg->bLowerTerrain = bDeformTerrain;
		Seg->bCastShadow = false;
		Seg->bPlaceSplineMeshesInStreamingLevels = false;
		Seg->SplineMeshes.Add(Entry);
		A->ConnectedSegments.Add(FLandscapeSplineConnection(Seg, 0));
		B->ConnectedSegments.Add(FLandscapeSplineConnection(Seg, 1));
		Splines->GetSegments().Add(Seg);
		Segs.Add(Seg);
	}

	for (ULandscapeSplineControlPoint* CP : CPs)
	{
		CP->AutoCalcRotation(true);
	}
	for (ULandscapeSplineSegment* Seg : Segs)
	{
		Seg->AutoFlipTangents();
	}
	for (ULandscapeSplineControlPoint* CP : CPs)
	{
		CP->UpdateSplinePoints(true, true);
	}
	Splines->MarkRenderStateDirty();
	Landscape->MarkPackageDirty();
	return Segs.Num();
}

int32 UBR_MapEditLibrary::ClearLandscapeRoads(UObject* WorldContext, const FString& MaterialPrefix)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	ULandscapeSplinesComponent* Splines = Landscape ? Landscape->GetSplinesComponent() : nullptr;
	if (!Splines)
	{
		return 0;
	}
	Splines->Modify();
	TArray<ULandscapeSplineSegment*> ToDelete;
	for (ULandscapeSplineSegment* Seg : Splines->GetSegments())
	{
		if (Seg && IsRoadSegment(Seg, MaterialPrefix))
		{
			ToDelete.Add(Seg);
		}
	}
	TSet<ULandscapeSplineControlPoint*> Touched;
	for (ULandscapeSplineSegment* Seg : ToDelete)
	{
		Seg->Modify();
		Seg->DeleteSplinePoints();
		for (int32 End = 0; End < 2; ++End)
		{
			if (ULandscapeSplineControlPoint* CP = Seg->Connections[End].ControlPoint)
			{
				CP->Modify();
				CP->ConnectedSegments.Remove(FLandscapeSplineConnection(Seg, End));
				Touched.Add(CP);
			}
		}
		Splines->GetSegments().Remove(Seg);
	}
	for (ULandscapeSplineControlPoint* CP : Touched)
	{
		if (CP->ConnectedSegments.Num() == 0)
		{
			CP->DeleteSplinePoints();
			Splines->GetControlPoints().Remove(CP);
		}
		else
		{
			CP->UpdateSplinePoints(true, true);
		}
	}
	Splines->MarkRenderStateDirty();
	Landscape->MarkPackageDirty();
	return ToDelete.Num();
}

FString UBR_MapEditLibrary::DescribeLandscapeSplines(UObject* WorldContext)
{
	UWorld* World = ResolveWorld(WorldContext);
	if (!World)
	{
		return TEXT("no world");
	}
	FString Out;
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
	{
		ULandscapeSplinesComponent* Splines = It->GetSplinesComponent();
		if (!Splines)
		{
			continue;
		}
		FBox Box(ForceInit);
		for (ULandscapeSplineControlPoint* CP : Splines->GetControlPoints())
		{
			if (CP)
			{
				Box += Splines->GetComponentTransform().TransformPosition(CP->Location);
			}
		}
		TMap<FString, int32> Kinds;
		for (ULandscapeSplineSegment* Seg : Splines->GetSegments())
		{
			FString K = TEXT("none");
			if (Seg && Seg->SplineMeshes.Num() > 0 && Seg->SplineMeshes[0].Mesh)
			{
				K = Seg->SplineMeshes[0].Mesh->GetName();
				if (Seg->SplineMeshes[0].MaterialOverrides.Num() > 0 && Seg->SplineMeshes[0].MaterialOverrides[0])
				{
					K += TEXT("|") + Seg->SplineMeshes[0].MaterialOverrides[0]->GetPathName();
				}
			}
			Kinds.FindOrAdd(K)++;
		}
		Out += FString::Printf(TEXT("%s cps=%d segs=%d box=%s ;"), *It->GetActorLabel(), Splines->GetControlPoints().Num(), Splines->GetSegments().Num(), *Box.ToString());
		for (const TPair<FString, int32>& P : Kinds)
		{
			Out += FString::Printf(TEXT(" [%s x%d]"), *P.Key, P.Value);
		}
		Out += TEXT("\n");
	}
	ALandscape* Landscape = FindLandscape(World);
	if (Landscape)
	{
		Out += FString::Printf(TEXT("splinesLayer=%d layers=%d"), Landscape->FindEditLayerOfTypeConst(ULandscapeEditLayerSplines::StaticClass()) ? 1 : 0, Landscape->GetEditLayersConst().Num());
	}
	return Out;
}

bool UBR_MapEditLibrary::ApplyLandscapeSplines(UObject* WorldContext)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape)
	{
		return false;
	}
	EnsureSplinesLayer(Landscape);
	Landscape->UpdateAllLandscapeSplines(FGuid(), true);
	Landscape->RequestLayersContentUpdateForceAll();
	Landscape->ForceUpdateLayersContent();
	Landscape->MarkPackageDirty();
	return true;
}

namespace
{
	struct FPathGrid
	{
		const TArray<FVector>& Points;
		double HW2;
		double Cell = 2000.0;
		TMultiMap<FIntPoint, int32> Grid;
		FBox2D Bounds;
		mutable TArray<int32> Candidates;

		FPathGrid(const TArray<FVector>& InPoints, float HalfWidth)
			: Points(InPoints), HW2(static_cast<double>(HalfWidth) * HalfWidth), Bounds(ForceInit)
		{
			for (int32 i = 0; i + 1 < Points.Num(); ++i)
			{
				FBox2D SB(ForceInit);
				SB += FVector2D(Points[i]);
				SB += FVector2D(Points[i + 1]);
				SB = SB.ExpandBy(HalfWidth);
				Bounds += SB;
				for (int32 gx = FMath::FloorToInt(SB.Min.X / Cell); gx <= FMath::FloorToInt(SB.Max.X / Cell); ++gx)
				{
					for (int32 gy = FMath::FloorToInt(SB.Min.Y / Cell); gy <= FMath::FloorToInt(SB.Max.Y / Cell); ++gy)
					{
						Grid.Add(FIntPoint(gx, gy), i);
					}
				}
			}
		}

		bool Near(const FVector2D& L) const
		{
			if (!Bounds.IsInside(L))
			{
				return false;
			}
			Candidates.Reset();
			Grid.MultiFind(FIntPoint(FMath::FloorToInt(L.X / Cell), FMath::FloorToInt(L.Y / Cell)), Candidates);
			for (int32 s : Candidates)
			{
				const FVector2D Closest = FMath::ClosestPointOnSegment2D(L, FVector2D(Points[s]), FVector2D(Points[s + 1]));
				if (FVector2D::DistSquared(Closest, L) <= HW2)
				{
					return true;
				}
			}
			return false;
		}
	};
}

int32 UBR_MapEditLibrary::RemoveFoliageAlongPath(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth)
{
	UWorld* World = ResolveWorld(WorldContext);
	if (!World || Points.Num() < 2)
	{
		return -1;
	}
	const FPathGrid Path(Points, HalfWidth);
	int32 Removed = 0;
	for (TActorIterator<AInstancedFoliageActor> It(World); It; ++It)
	{
		AInstancedFoliageActor* IFA = *It;
		IFA->Modify();
		IFA->ForEachFoliageInfo([&](UFoliageType* Type, FFoliageInfo& Info)
		{
			TArray<int32> Remove;
			for (int32 i = 0; i < Info.Instances.Num(); ++i)
			{
				if (Path.Near(FVector2D(Info.Instances[i].Location)))
				{
					Remove.Add(i);
				}
			}
			if (Remove.Num() > 0)
			{
				Info.RemoveInstances(Remove, true);
				Removed += Remove.Num();
			}
			return true;
		});
	}
	return Removed;
}

int32 UBR_MapEditLibrary::SnapFoliageAlongPath(UObject* WorldContext, const TArray<FVector>& Points, float HalfWidth, float ZOffset)
{
	UWorld* World = ResolveWorld(WorldContext);
	ALandscape* Landscape = FindLandscape(World);
	if (!Landscape || Points.Num() < 2)
	{
		return -1;
	}
	const FPathGrid Path(Points, HalfWidth);
	int32 Moved = 0;
	for (TActorIterator<AInstancedFoliageActor> It(World); It; ++It)
	{
		AInstancedFoliageActor* IFA = *It;
		IFA->Modify();
		IFA->ForEachFoliageInfo([&](UFoliageType* Type, FFoliageInfo& Info)
		{
			TArray<int32> Idx;
			TArray<double> NewZ;
			for (int32 i = 0; i < Info.Instances.Num(); ++i)
			{
				const FVector& L = Info.Instances[i].Location;
				if (!Path.Near(FVector2D(L)))
				{
					continue;
				}
				const TOptional<float> Z = Landscape->GetHeightAtLocation(FVector(L.X, L.Y, 0.0), EHeightfieldSource::Complex);
				if (Z.IsSet() && FMath::Abs(Z.GetValue() + ZOffset - L.Z) > 5.0)
				{
					Idx.Add(i);
					NewZ.Add(Z.GetValue() + ZOffset);
				}
			}
			if (Idx.Num() > 0)
			{
				Info.PreMoveInstances(Idx);
				for (int32 k = 0; k < Idx.Num(); ++k)
				{
					Info.Instances[Idx[k]].Location.Z = NewZ[k];
				}
				Info.PostMoveInstances(Idx, true);
				Moved += Idx.Num();
			}
			return true;
		});
	}
	return Moved;
}

namespace
{
	template <typename FuncType>
	void ForEachForeignControlPoint(ALandscape* Landscape, const FString& ExcludePrefix, FuncType&& Func)
	{
		ULandscapeSplinesComponent* Splines = Landscape ? Landscape->GetSplinesComponent() : nullptr;
		if (!Splines)
		{
			return;
		}
		for (ULandscapeSplineControlPoint* CP : Splines->GetControlPoints())
		{
			if (!CP)
			{
				continue;
			}
			bool bMine = false;
			for (const FLandscapeSplineConnection& Conn : CP->ConnectedSegments)
			{
				bMine |= Conn.Segment && IsRoadSegment(Conn.Segment, ExcludePrefix);
			}
			if (!bMine)
			{
				Func(Splines, CP);
			}
		}
	}
}

TArray<FVector> UBR_MapEditLibrary::GetLandscapeSplinePoints(UObject* WorldContext, const FString& ExcludePrefix)
{
	TArray<FVector> Out;
	ForEachForeignControlPoint(FindLandscape(ResolveWorld(WorldContext)), ExcludePrefix, [&](ULandscapeSplinesComponent* Splines, ULandscapeSplineControlPoint* CP)
	{
		Out.Add(Splines->GetComponentTransform().TransformPosition(CP->Location));
	});
	return Out;
}

int32 UBR_MapEditLibrary::LiftLandscapeSplinePoints(UObject* WorldContext, const FString& ExcludePrefix, float OldWater, float Delta, float Blend)
{
	ALandscape* Landscape = FindLandscape(ResolveWorld(WorldContext));
	if (!Landscape)
	{
		return -1;
	}
	const double MaxZ = LandscapeMaxZ(Landscape);
	const double Bl = FMath::Max<double>(Blend, 1.0);
	TArray<ULandscapeSplineControlPoint*> Moved;
	ForEachForeignControlPoint(Landscape, ExcludePrefix, [&](ULandscapeSplinesComponent* Splines, ULandscapeSplineControlPoint* CP)
	{
		const FTransform T = Splines->GetComponentTransform();
		FVector W = T.TransformPosition(CP->Location);
		const double L = Lift(W.Z, OldWater, Delta, Bl, MaxZ);
		if (L > 0.0)
		{
			Splines->Modify();
			CP->Modify();
			W.Z += L;
			CP->Location = T.InverseTransformPosition(W);
			Moved.Add(CP);
		}
	});
	for (ULandscapeSplineControlPoint* CP : Moved)
	{
		CP->UpdateSplinePoints(true, true);
	}
	if (Moved.Num() > 0)
	{
		Landscape->MarkPackageDirty();
	}
	return Moved.Num();
}

int32 UBR_MapEditLibrary::RebuildLandscapeGrass(UObject* WorldContext)
{
	UWorld* World = ResolveWorld(WorldContext);
	if (!World)
	{
		return -1;
	}
	TArray<ALandscapeProxy*> Proxies;
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
	{
		Proxies.Add(*It);
		(*It)->FlushGrassComponents(nullptr, true);
	}
	int32 Outdated = 0;
	for (int32 Pass = 0; Pass < 8; ++Pass)
	{
		Outdated = 0;
		for (ALandscapeProxy* Proxy : Proxies)
		{
			if (Proxy->GetOutdatedGrassMapCount() > 0)
			{
				Proxy->BuildGrassMaps();
			}
			Outdated += Proxy->GetOutdatedGrassMapCount();
		}
		if (Outdated == 0)
		{
			break;
		}
	}
	for (ALandscapeProxy* Proxy : Proxies)
	{
		Proxy->MarkPackageDirty();
	}
	return Outdated;
}
