#include "Components/World/BR_ZoneManagerComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/UObjectIterator.h"

static TAutoConsoleVariable<int32> CVarBRZoneWallOpaque(TEXT("BR.ZoneWallOpaque"), 0, TEXT("Testing: draw the zone wall with an opaque material."));
static TAutoConsoleVariable<float> CVarBRZoneWallDebugRadius(TEXT("BR.ZoneWallDebugRadius"), 0.0f, TEXT("Testing: draw the zone wall around the local pawn with this radius."));
static TAutoConsoleVariable<float> CVarBRZoneSpeed(TEXT("BR.ZoneSpeed"), 1.0f, TEXT("Testing: multiplies how fast zone timers run (server)."));

namespace BRZone
{
	static constexpr float WallBottom = -8000.0f;
	static constexpr float WallTop = 220000.0f;
	// Enough segments that the flat panels stay within a few metres of the true circle at full size.
	static constexpr int32 WallSegments = 256;

	static void LayoutWall(UInstancedStaticMeshComponent* Wall, float Radius)
	{
		// Engine plane: 100 x 100 in XY, facing +Z.
		const float Height = WallTop - WallBottom;
		const float Chord = 2.f * Radius * FMath::Sin(PI / WallSegments);
		TArray<FTransform> Transforms;
		Transforms.Reserve(WallSegments);
		for (int32 i = 0; i < WallSegments; ++i)
		{
			const float A = 2.f * PI * (i + 0.5f) / WallSegments;
			const FVector Radial(FMath::Cos(A), FMath::Sin(A), 0.f);
			const FVector Tangent(-Radial.Y, Radial.X, 0.f);
			const FQuat Rot = FRotationMatrix::MakeFromXY(Tangent, FVector::UpVector).ToQuat();
			Transforms.Add(FTransform(Rot, Radial * Radius, FVector(Chord / 100.f, Height / 100.f, 1.f)));
		}
		Wall->ClearInstances();
		Wall->AddInstances(Transforms, false, false, false);
	}
}

UBR_ZoneManagerComponent::UBR_ZoneManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

float UBR_ZoneManagerComponent::ServerNow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}
	const AGameStateBase* GS = World->GetGameState();
	return GS ? static_cast<float>(GS->GetServerWorldTimeSeconds()) : World->GetTimeSeconds();
}

void UBR_ZoneManagerComponent::StartZones(UDataTable* OuterPhases, const FVector& Origin)
{
	if (!IsServer())
	{
		return;
	}

	Phases.Reset();
	UDataTable* Table = OuterPhases ? OuterPhases : OuterZonePhases.Get();
	if (Table)
	{
		static const FString Context(TEXT("BR_OuterZones"));
		TArray<FBR_OuterZonePhaseRow*> Rows;
		Table->GetAllRows(Context, Rows);
		for (const FBR_OuterZonePhaseRow* Row : Rows)
		{
			if (Row)
			{
				Phases.Add({ Row->StartDelay, Row->ShrinkDuration, Row->TargetRadius, Row->DamagePerSecond });
			}
		}
	}
	if (Phases.Num() == 0)
	{
		// Wait, shrink, white circle radius, damage per second outside the blue zone.
		Phases = {
			{ 150.f, 120.f, 110000.f, 0.6f },
			{ 100.f, 90.f, 65000.f, 1.0f },
			{ 90.f, 75.f, 38000.f, 2.0f },
			{ 75.f, 60.f, 22000.f, 4.0f },
			{ 60.f, 45.f, 12000.f, 6.0f },
			{ 50.f, 40.f, 6000.f, 8.0f },
			{ 40.f, 30.f, 2500.f, 10.0f },
			{ 30.f, 25.f, 0.f, 14.0f },
		};
	}

	// Middle of the named areas on the island map.
	Origin2D = Origin.IsNearlyZero() ? FVector2D(-46000.0, -17000.0) : FVector2D(Origin);
	NumPhases = Phases.Num();
	bZoneActive = true;
	DamagePerSecond = 0.0f;
	SafeCenter = FVector(Origin2D, 0.0);
	TargetRadius = InitialBlueRadius;
	BlueStartCenter = FVector(Origin2D, 0.0);
	BlueStartRadius = InitialBlueRadius;
	BeginWait(0);
}

void UBR_ZoneManagerComponent::DeactivateZones()
{
	if (!IsServer())
	{
		return;
	}
	bZoneActive = false;
	ZoneStage = 0;
}

FVector UBR_ZoneManagerComponent::PickSafeCenter(const FVector2D& Around, float MaxOffset) const
{
	UWorld* World = GetWorld();
	if (!World || MaxOffset <= 1.0f)
	{
		return FVector(Around, 0.0);
	}
	for (int32 Try = 0; Try < 40; ++Try)
	{
		const FVector2D P = Around + FMath::RandPointInCircle(MaxOffset);
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, FVector(P, 300000.0), FVector(P, -300000.0), ECC_Visibility) && Hit.ImpactPoint.Z > SeaLevel + 150.0f)
		{
			return FVector(P, Hit.ImpactPoint.Z);
		}
	}
	return FVector(Around, 0.0);
}

void UBR_ZoneManagerComponent::BeginWait(int32 PhaseIndex)
{
	if (!Phases.IsValidIndex(PhaseIndex))
	{
		return;
	}
	const FPhase& Phase = Phases[PhaseIndex];
	const float PrevRadius = PhaseIndex == 0 ? 0.0f : TargetRadius;
	const FVector2D PrevCenter = PhaseIndex == 0 ? Origin2D : FVector2D(SafeCenter);
	const float MaxOffset = PhaseIndex == 0 ? 70000.0f : FMath::Max(0.0f, PrevRadius - Phase.Radius);

	// The blue zone rests where the last shrink left it.
	if (PhaseIndex > 0)
	{
		BlueStartCenter = SafeCenter;
		BlueStartRadius = TargetRadius;
	}
	SafeCenter = PickSafeCenter(PrevCenter, MaxOffset);
	TargetRadius = Phase.Radius;
	CurrentPhaseIndex = PhaseIndex + 1;
	ZoneStage = 0;
	StageStartTime = ServerNow();
	StageEndTime = StageStartTime + Phase.Wait / FMath::Max(0.01f, CVarBRZoneSpeed.GetValueOnGameThread());
	ZoneCenter = BlueStartCenter;
	CurrentRadius = BlueStartRadius;
	UE_LOG(LogTemp, Display, TEXT("BRZone: phase %d, safe zone at (%.0f, %.0f) r=%.0f, closing in %.0fs"), CurrentPhaseIndex, SafeCenter.X, SafeCenter.Y, TargetRadius, Phase.Wait);
}

void UBR_ZoneManagerComponent::BeginShrink()
{
	const FPhase& Phase = Phases[FMath::Clamp(CurrentPhaseIndex - 1, 0, Phases.Num() - 1)];
	ZoneStage = 1;
	StageStartTime = ServerNow();
	StageEndTime = StageStartTime + FMath::Max(1.0f, Phase.Shrink) / FMath::Max(0.01f, CVarBRZoneSpeed.GetValueOnGameThread());
	DamagePerSecond = Phase.Dps;
}

void UBR_ZoneManagerComponent::GetBlueZone(FVector2D& OutCenter, float& OutRadius) const
{
	if (!bZoneActive)
	{
		OutCenter = FVector2D::ZeroVector;
		OutRadius = UE_BIG_NUMBER;
		return;
	}
	if (ZoneStage == 2)
	{
		OutCenter = FVector2D(SafeCenter);
		OutRadius = TargetRadius;
		return;
	}
	if (ZoneStage == 0)
	{
		OutCenter = FVector2D(BlueStartCenter);
		OutRadius = BlueStartRadius;
		return;
	}
	const float Duration = FMath::Max(0.01f, StageEndTime - StageStartTime);
	const float Alpha = FMath::Clamp((ServerNow() - StageStartTime) / Duration, 0.0f, 1.0f);
	OutCenter = FMath::Lerp(FVector2D(BlueStartCenter), FVector2D(SafeCenter), Alpha);
	OutRadius = FMath::Lerp(BlueStartRadius, TargetRadius, Alpha);
}

float UBR_ZoneManagerComponent::GetStageTimeRemaining() const
{
	return bZoneActive && ZoneStage < 2 ? FMath::Max(0.0f, StageEndTime - ServerNow()) : 0.0f;
}

bool UBR_ZoneManagerComponent::IsPointInsideSafeZone(const FVector& Location) const
{
	if (!bZoneActive)
	{
		return true;
	}
	FVector2D Center;
	float Radius = 0.0f;
	GetBlueZone(Center, Radius);
	return FVector2D::Distance(FVector2D(Location), Center) <= Radius;
}

bool UBR_ZoneManagerComponent::IsPointInsideNextZone(const FVector& Location) const
{
	return !bZoneActive || FVector2D::Distance(FVector2D(Location), FVector2D(SafeCenter)) <= TargetRadius;
}

void UBR_ZoneManagerComponent::ApplyOutsideDamage(float DeltaTime)
{
	if (DamagePerSecond <= 0.0f || !GetWorld())
	{
		return;
	}
	// Whole-second ticks, like PUBG, instead of a tiny hit every frame.
	DamageAccumulator += DeltaTime;
	if (DamageAccumulator < 1.0f)
	{
		return;
	}
	DamageAccumulator -= 1.0f;
	// Bots are driven by AAIController, not APlayerController. Iterating only
	// player controllers meant the blue-zone damage silently skipped every bot.
	for (FConstControllerIterator It = GetWorld()->GetControllerIterator(); It; ++It)
	{
		AController* Controller = It->Get();
		APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		if (!Pawn || Pawn->GetAttachParentActor() || IsPointInsideSafeZone(Pawn->GetActorLocation()))
		{
			continue;
		}
		if (UBR_DamageReceiverComponent* Damage = Pawn->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			Damage->ReceiveDamage(DamagePerSecond, (SafeCenter - Pawn->GetActorLocation()).GetSafeNormal2D(), false);
		}
	}
}

void UBR_ZoneManagerComponent::UpdateWall(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!bZoneActive)
	{
		if (WallActor)
		{
			WallActor->Destroy();
			WallActor = nullptr;
		}
		return;
	}
	static int32 LastTestMat = 0;
	if (WallActor && LastTestMat != CVarBRZoneWallOpaque.GetValueOnGameThread())
	{
		WallActor->Destroy();
		WallActor = nullptr;
	}
	LastTestMat = CVarBRZoneWallOpaque.GetValueOnGameThread();
	if (!WallActor)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.ObjectFlags |= RF_Transient;
		WallActor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
		if (!WallActor)
		{
			return;
		}
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(WallActor, TEXT("ZoneWall"));
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->bNeverDistanceCull = true;
		Mesh->SetCanEverAffectNavigation(false);
		WallActor->SetRootComponent(Mesh);
		Mesh->RegisterComponent();
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Assets/Others/Materials/M_BRZone.M_BRZone"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mat)
		{
			Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Assets/Others/Materials/M_Zone_Inst.M_Zone_Inst"));
		}
		if (!Mat)
		{
			Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Assets/SafeZone/Materials/Mat_Emissive.Mat_Emissive"));
		}
		if (const int32 TestMat = CVarBRZoneWallOpaque.GetValueOnGameThread(); TestMat == 1)
		{
			Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		}
		else if (TestMat == 2)
		{
			Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/BR_FX/M_BR_ZoneWallSimple.M_BR_ZoneWallSimple"));
		}
		if (Mat)
		{
			Mesh->SetMaterial(0, Mat);
		}
		UE_LOG(LogTemp, Display, TEXT("BRZone: wall created (material %s)"), Mat ? *Mat->GetName() : TEXT("missing"));
		UPostProcessComponent* Post = NewObject<UPostProcessComponent>(WallActor, TEXT("ZoneOutsidePost"));
		Post->bUnbound = true;
		Post->BlendWeight = 0.0f;
		if (UMaterialInterface* Lens = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Assets/SafeZone/PostProcess/inst_post.inst_post")))
		{
			Post->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, Lens));
		}
		Post->Settings.bOverride_SceneColorTint = true;
		Post->Settings.SceneColorTint = FLinearColor(0.72f, 0.82f, 1.15f);
		Post->SetupAttachment(Mesh);
		Post->RegisterComponent();
		WallRadius = -1.0f;
		WallCenter = FVector2D(1.0e9, 1.0e9);
	}

	FVector2D Center;
	float Radius = 0.0f;
	GetBlueZone(Center, Radius);
	if (const float DebugR = CVarBRZoneWallDebugRadius.GetValueOnGameThread(); DebugR != 0.f)
	{
		if (const APlayerController* DPC = World->GetFirstPlayerController(); DPC && DPC->GetPawn())
		{
			// Negative: the pawn stands outside the ring, looking at it along +X.
			Radius = FMath::Abs(DebugR);
			Center = FVector2D(DPC->GetPawn()->GetActorLocation()) + FVector2D(DebugR > 0.f ? Radius * 0.5f : Radius * 1.5f, 0.f);
		}
	}
	UInstancedStaticMeshComponent* Mesh = Cast<UInstancedStaticMeshComponent>(WallActor->GetRootComponent());
	if (Mesh && FMath::Abs(Radius - WallRadius) > 1.0f)
	{
		WallRadius = Radius;
		BRZone::LayoutWall(Mesh, FMath::Max(Radius, 50.0f));
	}
	if (Mesh && !Center.Equals(WallCenter, 1.0))
	{
		WallCenter = Center;
		WallActor->SetActorLocation(FVector(Center, SeaLevel + (BRZone::WallBottom + BRZone::WallTop) * 0.5f));
	}

	// Screen effect while the local camera is outside the blue zone.
	bool bOutside = false;
	if (const APlayerController* PC = World->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
			bOutside = FVector2D::Distance(FVector2D(Cam), Center) > Radius;
		}
	}
	OutsideBlend = FMath::FInterpTo(OutsideBlend, bOutside ? 1.0f : 0.0f, DeltaTime, 3.0f);
	TInlineComponentArray<UPostProcessComponent*> Posts(WallActor);
	for (UPostProcessComponent* Post : Posts)
	{
		Post->BlendWeight = OutsideBlend;
	}
}

void UBR_ZoneManagerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (IsServer() && bZoneActive && Phases.Num() > 0)
	{
		const float Now = ServerNow();
		if (ZoneStage == 0 && Now >= StageEndTime)
		{
			BeginShrink();
		}
		else if (ZoneStage == 1)
		{
			FVector2D Center;
			float Radius = 0.0f;
			GetBlueZone(Center, Radius);
			ZoneCenter = FVector(Center, 0.0);
			CurrentRadius = Radius;
			if (Now >= StageEndTime)
			{
				if (CurrentPhaseIndex < Phases.Num())
				{
					BeginWait(CurrentPhaseIndex);
				}
				else
				{
					ZoneStage = 2;
					ZoneCenter = SafeCenter;
					CurrentRadius = TargetRadius;
				}
			}
		}
		ApplyOutsideDamage(DeltaTime);
	}
	UpdateWall(DeltaTime);
}

void UBR_ZoneManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (WallActor)
	{
		WallActor->Destroy();
		WallActor = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

static FAutoConsoleCommandWithWorld CmdBRZoneStart(TEXT("BR.ZoneStart"), TEXT("Testing: start the play area zones now (server)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
		if (UBR_ZoneManagerComponent* Zone = GS ? GS->FindComponentByClass<UBR_ZoneManagerComponent>() : nullptr)
		{
			Zone->StartZones(nullptr, FVector::ZeroVector);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs CmdBRZoneEdge(TEXT("BR.ZoneEdge"), TEXT("Testing: BR.ZoneEdge [MetersInside] moves the local pawn just inside the blue zone edge, facing out."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
		const UBR_ZoneManagerComponent* Zone = GS ? GS->FindComponentByClass<UBR_ZoneManagerComponent>() : nullptr;
		APlayerController* PC = World->GetFirstPlayerController();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Zone || !Pawn)
		{
			return;
		}
		FVector2D Center;
		float Radius = 0.f;
		Zone->GetBlueZone(Center, Radius);
		const FVector2D Dir = (FVector2D(Pawn->GetActorLocation()) - Center).GetSafeNormal();
		const FVector2D P = Center + Dir * FMath::Max(0.f, Radius - (Args.Num() > 0 ? FCString::Atof(*Args[0]) : 60.f) * 100.f);
		FHitResult Hit;
		float Z = 20000.f;
		if (World->LineTraceSingleByChannel(Hit, FVector(P, 300000.0), FVector(P, -300000.0), ECC_Visibility))
		{
			Z = FMath::Max(Hit.ImpactPoint.Z, -5400.f) + 120.f;
		}
		const float Up = Args.Num() > 1 ? FCString::Atof(*Args[1]) * 100.f : 0.f;
		Pawn->TeleportTo(FVector(P, Z + Up), Pawn->GetActorRotation());
		PC->SetControlRotation(FRotator(Up > 0.f ? -12.f : 5.f, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 0.f));
	}));

static FAutoConsoleCommandWithWorld CmdBRZoneWallInfo(TEXT("BR.ZoneWallInfo"), TEXT("Testing: log the zone wall render state."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* C = *It;
			if (C->GetWorld() != World || C->GetFName() != TEXT("ZoneWall"))
			{
				continue;
			}
			UE_LOG(LogTemp, Display, TEXT("BRZoneWall: loc=%s scale=%s bounds=%s r=%.0f visible=%d hidden=%d render=%d recent=%d mesh=%s mat=%s owner=%s ownerHidden=%d"),
				*C->GetComponentLocation().ToString(), *C->GetComponentScale().ToString(), *C->Bounds.BoxExtent.ToString(), C->Bounds.SphereRadius,
				C->IsVisible(), C->bHiddenInGame, C->IsRenderStateCreated(), C->WasRecentlyRendered(0.5f),
				C->GetStaticMesh() ? *C->GetStaticMesh()->GetName() : TEXT("none"), C->GetMaterial(0) ? *C->GetMaterial(0)->GetName() : TEXT("none"),
				*GetNameSafe(C->GetOwner()), C->GetOwner() ? C->GetOwner()->IsHidden() : -1);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs CmdBRLook(TEXT("BR.Look"), TEXT("Testing: BR.Look Yaw [Pitch] sets the local view rotation."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr)
		{
			PC->SetControlRotation(FRotator(Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f, 0.f));
		}
	}));

void UBR_ZoneManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_ZoneManagerComponent, bZoneActive);
	DOREPLIFETIME(UBR_ZoneManagerComponent, ZoneCenter);
	DOREPLIFETIME(UBR_ZoneManagerComponent, CurrentRadius);
	DOREPLIFETIME(UBR_ZoneManagerComponent, SafeCenter);
	DOREPLIFETIME(UBR_ZoneManagerComponent, TargetRadius);
	DOREPLIFETIME(UBR_ZoneManagerComponent, DamagePerSecond);
	DOREPLIFETIME(UBR_ZoneManagerComponent, CurrentPhaseIndex);
	DOREPLIFETIME(UBR_ZoneManagerComponent, ZoneStage);
	DOREPLIFETIME(UBR_ZoneManagerComponent, NumPhases);
	DOREPLIFETIME(UBR_ZoneManagerComponent, StageStartTime);
	DOREPLIFETIME(UBR_ZoneManagerComponent, StageEndTime);
	DOREPLIFETIME(UBR_ZoneManagerComponent, BlueStartCenter);
	DOREPLIFETIME(UBR_ZoneManagerComponent, BlueStartRadius);
}
