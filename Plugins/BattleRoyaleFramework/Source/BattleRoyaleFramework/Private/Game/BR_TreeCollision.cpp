#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"
#if WITH_EDITORONLY_DATA
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#endif

static TAutoConsoleVariable<int32> CVarBRTreeCollision(TEXT("BR.TreeCollision"), 1, TEXT("Replace tree collision with a trunk capsule at runtime (0 = keep the assets' own)."));

namespace BRTrees
{
	/** Trees shorter than this with collision off are bushes you walk through. */
	constexpr float MinSolidHeight = 350.f;
	constexpr float DefaultRadius = 22.f;

	bool IsTree(const UStaticMesh* Mesh)
	{
		const FString Name = Mesh->GetName();
		static const TCHAR* Skip[] = { TEXT("Stump"), TEXT("Lamp"), TEXT("Pole"), TEXT("House"), TEXT("Warehouse"), TEXT("Shop"), TEXT("Street") };
		for (const TCHAR* S : Skip)
		{
			if (Name.Contains(S))
			{
				return false;
			}
		}
		static const TCHAR* Match[] = { TEXT("Tree"), TEXT("Pine"), TEXT("Palm"), TEXT("Spruce"), TEXT("Oak") };
		for (const TCHAR* M : Match)
		{
			if (Name.Contains(M))
			{
				return true;
			}
		}
		return false;
	}

	/** Collects mesh-space vertex positions in the given height band, from CPU render data or the source mesh. */
	void BandVertices(const UStaticMesh* Mesh, float MinZ, float MaxZ, TArray<FVector2f>& Out)
	{
		const FStaticMeshRenderData* RD = Mesh->GetRenderData();
		if (RD && RD->LODResources.Num() > 0)
		{
			const FPositionVertexBuffer& Pos = RD->LODResources[0].VertexBuffers.PositionVertexBuffer;
			if (Pos.GetVertexData() && Pos.GetNumVertices() > 0)
			{
				for (uint32 i = 0; i < Pos.GetNumVertices(); ++i)
				{
					const FVector3f P = Pos.VertexPosition(i);
					if (P.Z >= MinZ && P.Z <= MaxZ)
					{
						Out.Add(FVector2f(P.X, P.Y));
					}
				}
				return;
			}
		}
#if WITH_EDITORONLY_DATA
		if (const FMeshDescription* MD = const_cast<UStaticMesh*>(Mesh)->GetMeshDescription(0))
		{
			const FStaticMeshConstAttributes Attr(*MD);
			const TVertexAttributesConstRef<FVector3f> Positions = Attr.GetVertexPositions();
			for (const FVertexID V : MD->Vertices().GetElementIDs())
			{
				const FVector3f P = Positions[V];
				if (P.Z >= MinZ && P.Z <= MaxZ)
				{
					Out.Add(FVector2f(P.X, P.Y));
				}
			}
		}
#endif
	}

	/** Trunk centre and radius from the vertices just above the base; falls back to a generic trunk. */
	float TrunkRadius(const UStaticMesh* Mesh, float BaseZ, FVector2f& OutCentre)
	{
		TArray<FVector2f> Band;
		BandVertices(Mesh, BaseZ + 30.f, BaseZ + 120.f, Band);
		const FBoxSphereBounds B = Mesh->GetBounds();
		OutCentre = FVector2f(B.Origin.X, B.Origin.Y);
		if (Band.Num() < 8)
		{
			return DefaultRadius;
		}
		// Median resists low branches and grass cards skewing the centre.
		TArray<float> Xs, Ys;
		for (const FVector2f& P : Band)
		{
			Xs.Add(P.X);
			Ys.Add(P.Y);
		}
		Xs.Sort();
		Ys.Sort();
		OutCentre = FVector2f(Xs[Xs.Num() / 2], Ys[Ys.Num() / 2]);
		TArray<float> Dist;
		for (const FVector2f& P : Band)
		{
			Dist.Add(FVector2f::Distance(P, OutCentre));
		}
		Dist.Sort();
		// Low branches and ground cards sit outside the trunk; the median vertex is on the bark.
		return FMath::Clamp(Dist[Dist.Num() / 2] * 1.2f, 10.f, 45.f);
	}

	void ReplaceCollision(UStaticMesh* Mesh)
	{
		const FBoxSphereBounds B = Mesh->GetBounds();
		const float BaseZ = static_cast<float>(B.Origin.Z - B.BoxExtent.Z);
		const float Height = static_cast<float>(B.BoxExtent.Z) * 2.f;
		FVector2f Centre;
		const float Radius = TrunkRadius(Mesh, BaseZ, Centre);
		const float TrunkTop = BaseZ + FMath::Clamp(Height * 0.55f, 200.f, 650.f);
		const float TrunkBottom = BaseZ - 60.f;

		if (!Mesh->GetBodySetup())
		{
			Mesh->CreateBodySetup();
		}
		UBodySetup* BS = Mesh->GetBodySetup();
		if (!BS)
		{
			return;
		}
		const int32 Old = BS->AggGeom.GetElementCount();
		const ECollisionTraceFlag OldFlag = BS->CollisionTraceFlag;
		BS->RemoveSimpleCollision();
		FKSphylElem Trunk(Radius, FMath::Max(0.f, TrunkTop - TrunkBottom - 2.f * Radius));
		Trunk.Center = FVector(Centre.X, Centre.Y, (TrunkTop + TrunkBottom) * 0.5f);
		BS->AggGeom.SphylElems.Add(Trunk);
		BS->CollisionTraceFlag = CTF_UseSimpleAsComplex;
		BS->bNeverNeedsCookedCollisionData = true;
		BS->InvalidatePhysicsData();
		BS->CreatePhysicsMeshes();
		UE_LOG(LogTemp, Display, TEXT("BRTrees: %s old=%d flag=%d -> trunk r=%.0f h=%.0f at (%.0f,%.0f)"),
			*Mesh->GetName(), Old, static_cast<int32>(OldFlag), Radius, TrunkTop - TrunkBottom, Centre.X, Centre.Y);
	}

	void FixWorld(UWorld* World)
	{
		if (!World || CVarBRTreeCollision.GetValueOnGameThread() == 0)
		{
			return;
		}
		const double Start = FPlatformTime::Seconds();
		TMap<UStaticMesh*, TArray<UStaticMeshComponent*>> ByMesh;
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* Comp = *It;
			UStaticMesh* Mesh = Comp->GetStaticMesh();
			if (Comp->GetWorld() != World || !Mesh || Comp->IsTemplate() || !IsTree(Mesh))
			{
				continue;
			}
			ByMesh.FindOrAdd(Mesh).Add(Comp);
		}
		int32 Instances = 0;
		for (TPair<UStaticMesh*, TArray<UStaticMeshComponent*>>& Pair : ByMesh)
		{
			UStaticMesh* Mesh = Pair.Key;
			const bool bTall = Mesh->GetBounds().BoxExtent.Z * 2.0 >= MinSolidHeight;
			if (!bTall)
			{
				continue;
			}
			ReplaceCollision(Mesh);
			for (UStaticMeshComponent* Comp : Pair.Value)
			{
				if (Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
				{
					Comp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
					Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				}
				Comp->RecreatePhysicsState();
				const UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp);
				Instances += ISM ? ISM->GetInstanceCount() : 1;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("BRTrees: %d tree meshes, %d instances re-collided in %.2fs"), ByMesh.Num(), Instances, FPlatformTime::Seconds() - Start);
	}
}
