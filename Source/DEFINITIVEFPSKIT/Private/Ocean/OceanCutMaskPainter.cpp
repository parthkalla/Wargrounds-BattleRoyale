#include "Ocean/OceanCutMaskPainter.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

AOceanCutMaskPainter::AOceanCutMaskPainter()
{
	PrimaryActorTick.bCanEverTick = false;

	CutVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("CutVolume"));
	SetRootComponent(CutVolume);
	CutVolume->SetBoxExtent(FVector(8000.f, 8000.f, 3000.f));
	CutVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CutVolume->SetHiddenInGame(true);
	CutVolume->ShapeColor = FColor(255, 255, 0);
	CutVolume->SetLineThickness(12.f);
	CutVolume->bDrawOnlyIfSelected = false;
}

void AOceanCutMaskPainter::LoadDefaultAssetsIfNeeded()
{
	if (!CutoutMaterial)
	{
		CutoutMaterial = LoadObject<UMaterialInterface>(
			nullptr, TEXT("/Game/OceanCutout/M_OceanCutoutBase.M_OceanCutoutBase"));
		if (!CutoutMaterial)
		{
			CutoutMaterial = LoadObject<UMaterialInterface>(
				nullptr, TEXT("/Game/OceanCutout/MI_OceanCutout.MI_OceanCutout"));
		}
	}
	if (!BrushMaterial)
	{
		BrushMaterial = LoadObject<UMaterialInterface>(
			nullptr, TEXT("/Game/OceanCutout/M_OceanCutBrush.M_OceanCutBrush"));
	}
	if (!MaskRenderTarget)
	{
		MaskRenderTarget = LoadObject<UTextureRenderTarget2D>(
			nullptr, TEXT("/Game/OceanCutout/RT_OceanCutMask.RT_OceanCutMask"));
	}
}

void AOceanCutMaskPainter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITOR
	// Soft preview only — full rebuild on BeginPlay / CallInEditor button.
#endif
}

void AOceanCutMaskPainter::BeginPlay()
{
	Super::BeginPlay();

	LoadDefaultAssetsIfNeeded();
	SyncCenterAndSizeFromOcean();
	EnsureRenderTarget();
	RebuildMask();

	if (bApplyMaterialOnBeginPlay)
	{
		ApplyToOceanMesh();
	}
}

void AOceanCutMaskPainter::EnsureRenderTarget()
{
	if (MaskRenderTarget)
	{
		return;
	}

	MaskRenderTarget = UKismetRenderingLibrary::CreateRenderTarget2D(
		this,
		MaskResolution,
		MaskResolution,
		RTF_RGBA8);
}

void AOceanCutMaskPainter::SyncCenterAndSizeFromOcean()
{
	AActor* Ocean = OceanPlaneActor.Get();
	if (!Ocean)
	{
		Ocean = OceanPlaneActor.LoadSynchronous();
	}

	if (!Ocean)
	{
		if (MaskCenter.IsNearlyZero())
		{
			const FVector Loc = GetActorLocation();
			MaskCenter = FVector2D(Loc.X, Loc.Y);
		}
		return;
	}

	if (bAutoCenterOnOceanPlane)
	{
		const FVector Loc = Ocean->GetActorLocation();
		MaskCenter = FVector2D(Loc.X, Loc.Y);
	}

	if (bAutoSizeFromOceanBounds)
	{
		FVector Origin;
		FVector BoxExtent;
		Ocean->GetActorBounds(false, Origin, BoxExtent);
		MaskWorldSize = FVector2D(
			FMath::Max(BoxExtent.X * 2.f, 1000.f),
			FMath::Max(BoxExtent.Y * 2.f, 1000.f));
		if (bAutoCenterOnOceanPlane)
		{
			MaskCenter = FVector2D(Origin.X, Origin.Y);
		}
	}
}

UStaticMeshComponent* AOceanCutMaskPainter::ResolveOceanMesh() const
{
	AActor* Ocean = OceanPlaneActor.Get();
	if (!Ocean)
	{
		Ocean = OceanPlaneActor.LoadSynchronous();
	}
	if (!Ocean)
	{
		return nullptr;
	}

	return Ocean->FindComponentByClass<UStaticMeshComponent>();
}

FVector2D AOceanCutMaskPainter::WorldToMaskUV(FVector WorldLocation) const
{
	const float SizeX = FMath::Max(MaskWorldSize.X, 1.f);
	const float SizeY = FMath::Max(MaskWorldSize.Y, 1.f);
	return FVector2D(
		(WorldLocation.X - MaskCenter.X) / SizeX + 0.5f,
		(WorldLocation.Y - MaskCenter.Y) / SizeY + 0.5f);
}

void AOceanCutMaskPainter::EditorNotify(const FString& Message) const
{
#if WITH_EDITOR
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 8.f, FColor::Orange, Message);
	}
#endif
	UE_LOG(LogTemp, Warning, TEXT("OceanCutMaskPainter: %s"), *Message);
}

bool AOceanCutMaskPainter::MaterialHasOceanCutMask(UMaterialInterface* Material) const
{
	if (!Material)
	{
		return false;
	}

	TArray<FMaterialParameterInfo> Infos;
	TArray<FGuid> Ids;
	Material->GetAllTextureParameterInfo(Infos, Ids);
	for (const FMaterialParameterInfo& Info : Infos)
	{
		if (Info.Name == TEXT("OceanCutMask"))
		{
			return true;
		}
	}
	return false;
}

void AOceanCutMaskPainter::PaintCircleUV(FVector2D UVCenter, float RadiusWorld)
{
	if (!MaskRenderTarget)
	{
		return;
	}

	UCanvas* Canvas = nullptr;
	FVector2D CanvasSize;
	FDrawToRenderTargetContext Context;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, MaskRenderTarget, Canvas, CanvasSize, Context);
	if (!Canvas || CanvasSize.X < 1.f)
	{
		UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
		return;
	}

	// Use average axis so non-square masks still stamp correctly.
	const float SizeAvg = FMath::Max(0.5f * (MaskWorldSize.X + MaskWorldSize.Y), 1.f);
	float PixelRadius = (RadiusWorld / SizeAvg) * CanvasSize.X;
	PixelRadius = FMath::Max(PixelRadius, static_cast<float>(MinStampPixels));

	const FVector2D Screen(
		UVCenter.X * CanvasSize.X - PixelRadius,
		UVCenter.Y * CanvasSize.Y - PixelRadius);
	const FVector2D DrawSize(PixelRadius * 2.f, PixelRadius * 2.f);

	// Always opaque black stamp — translucent brush often fails to darken RTs (stays white).
	UTexture2D* WhiteTex = LoadObject<UTexture2D>(
		nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	if (WhiteTex)
	{
		Canvas->K2_DrawTexture(
			WhiteTex,
			Screen,
			DrawSize,
			FVector2D::ZeroVector,
			FVector2D::UnitVector,
			FLinearColor::Black,
			BLEND_Opaque);
	}

	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
}

void AOceanCutMaskPainter::RebuildMask()
{
	LoadDefaultAssetsIfNeeded();
	SyncCenterAndSizeFromOcean();
	EnsureRenderTarget();
	if (!MaskRenderTarget)
	{
		EditorNotify(TEXT("No MaskRenderTarget assigned."));
		return;
	}

	if (bClearToWaterOnRebuild)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, MaskRenderTarget, FLinearColor::White);
	}

	if (bPaintCutVolumeOnRebuild && CutVolume)
	{
		const FVector Loc = CutVolume->GetComponentLocation();
		const FVector Extent = CutVolume->GetScaledBoxExtent();
		const float Radius = FMath::Max(Extent.X, Extent.Y);
		const FVector2D UV = WorldToMaskUV(Loc);
		PaintCircleUV(UV, Radius);
		EditorNotify(FString::Printf(
			TEXT("Painted cut at UV(%.2f, %.2f) radius=%.0f MaskSize=%.0f"),
			UV.X, UV.Y, Radius, MaskWorldSize.X));
	}

	for (const FOceanCutStamp& Stamp : ExtraCutStamps)
	{
		PaintCircleUV(WorldToMaskUV(Stamp.WorldLocation), Stamp.Radius);
	}

	ApplyToOceanMesh();
}

void AOceanCutMaskPainter::PaintCutAtLocation(FVector WorldLocation, float Radius)
{
	EnsureRenderTarget();
	PaintCircleUV(WorldToMaskUV(WorldLocation), Radius);
	ApplyToOceanMesh();
}

void AOceanCutMaskPainter::ApplyToOceanMesh()
{
	UStaticMeshComponent* Mesh = ResolveOceanMesh();
	if (!Mesh || !MaskRenderTarget)
	{
		EditorNotify(TEXT("Ocean plane / mask missing — assign Ocean Plane Actor."));
		return;
	}

	LoadDefaultAssetsIfNeeded();

	UMaterialInterface* SourceMat = nullptr;
	bool bUsingFallback = false;

	if (bReplaceWithCutoutMaterial)
	{
		SourceMat = CutoutMaterial;
	}
	else
	{
		SourceMat = Mesh->GetMaterial(OceanMaterialSlot);
		if (!SourceMat)
		{
			SourceMat = Mesh->GetMaterial(0);
		}
		if (OceanMID && OceanMID == SourceMat)
		{
			SourceMat = OceanMID->Parent;
		}

		if (!MaterialHasOceanCutMask(SourceMat))
		{
			if (bFallbackToCutoutMaterialIfMissingParam && CutoutMaterial)
			{
				SourceMat = CutoutMaterial;
				bUsingFallback = true;
				EditorNotify(TEXT(
					"Ocean material has NO 'OceanCutMask' param — using CutoutMaterial so hole shows. "
					"Wire OceanCutMask into your ocean material Opacity Mask to keep your look."));
			}
			else
			{
				EditorNotify(TEXT(
					"Cut mask painted, but your ocean material does not sample OceanCutMask — no visible cut. "
					"Enable Replace With Cutout Material OR add Opacity Mask param."));
				return;
			}
		}
	}

	if (!SourceMat)
	{
		EditorNotify(TEXT("No CutoutMaterial assigned and ocean material unusable."));
		return;
	}

	if (!OceanMID || OceanMID->Parent != SourceMat)
	{
		OceanMID = UMaterialInstanceDynamic::Create(SourceMat, this);
		Mesh->SetMaterial(OceanMaterialSlot, OceanMID);
	}

	OceanMID->SetTextureParameterValue(TEXT("OceanCutMask"), MaskRenderTarget);
	OceanMID->SetVectorParameterValue(
		TEXT("MaskCenter"),
		FLinearColor(MaskCenter.X, MaskCenter.Y, 0.f, 0.f));
	OceanMID->SetVectorParameterValue(
		TEXT("MaskWorldSize"),
		FLinearColor(MaskWorldSize.X, MaskWorldSize.Y, 0.f, 0.f));

	if (bUsingFallback)
	{
		EditorNotify(TEXT("Hole applied with temporary cutout material. Re-assign your ocean MI after wiring OceanCutMask."));
	}
}
