#include "Actors/BR_IntroCinematic.h"
#include "Actors/BR_Aeroplane.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/BR_GameState.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace BRIntro
{
	// Timeline (seconds from the start of the intro).
	static constexpr float ShotB = 4.2f;
	static constexpr float Hit = 8.0f;
	static constexpr float Out = 8.7f;
	static constexpr float ShotD = 13.0f;

	static float Hash(float X)
	{
		return FMath::Frac(FMath::Sin(X * 12.9898f) * 43758.5453f);
	}

	static float Smooth(float A)
	{
		A = FMath::Clamp(A, 0.0f, 1.0f);
		return A * A * A * (A * (A * 6.0f - 15.0f) + 10.0f);
	}
}

ABR_IntroCinematic::ABR_IntroCinematic()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	bReplicates = false;
	SetActorEnableCollision(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->SetUsingAbsoluteLocation(true);
	Camera->SetUsingAbsoluteRotation(true);
	Camera->bConstrainAspectRatio = false;
	Camera->SetFieldOfView(60.f);

	Plane = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Plane"));
	Plane->SetupAttachment(Root);
	Plane->SetUsingAbsoluteLocation(true);
	Plane->SetUsingAbsoluteRotation(true);
	Plane->SetUsingAbsoluteScale(true);
	Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plane->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneShape(TEXT("/Engine/BasicShapes/Plane.Plane"));
	auto MakeSheet = [this](UStaticMeshComponent*& Out, const TCHAR* Name)
	{
		Out = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Out->SetupAttachment(Root);
		Out->SetUsingAbsoluteLocation(true);
		Out->SetUsingAbsoluteRotation(true);
		Out->SetUsingAbsoluteScale(true);
		Out->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Out->CastShadow = false;
		Out->SetVisibility(false);
	};
	UStaticMeshComponent* W = nullptr;
	UStaticMeshComponent* WB = nullptr;
	UStaticMeshComponent* R = nullptr;
	MakeSheet(W, TEXT("Wall"));
	MakeSheet(WB, TEXT("WallBack"));
	MakeSheet(R, TEXT("Rift"));
	Wall = W;
	WallBack = WB;
	Rift = R;
	if (PlaneShape.Succeeded())
	{
		Wall->SetStaticMesh(PlaneShape.Object);
		WallBack->SetStaticMesh(PlaneShape.Object);
		Rift->SetStaticMesh(PlaneShape.Object);
	}

	GlitchMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/BR_FX/M_BR_GlitchPP.M_BR_GlitchPP")));
	MatrixMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/BR_FX/M_BR_MatrixCode.M_BR_MatrixCode")));
}

void ABR_IntroCinematic::Init(APlayerController* InPC, const FVector& InRouteStart, const FVector& InRouteEnd, float InDuration, TSubclassOf<ABR_Aeroplane> PlaneClass)
{
	PC = InPC;
	RouteStart = InRouteStart;
	RouteEnd = InRouteEnd;
	Duration = FMath::Max(InDuration, BRIntro::ShotD + 1.0f);
	Fwd = (RouteEnd - RouteStart).GetSafeNormal2D();
	if (Fwd.IsNearlyZero())
	{
		Fwd = FVector::ForwardVector;
	}
	Side = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal();

	const ABR_Aeroplane* PlaneCDO = PlaneClass ? PlaneClass->GetDefaultObject<ABR_Aeroplane>() : GetDefault<ABR_Aeroplane>();
	if (PlaneCDO)
	{
		Speed = PlaneCDO->FlightSpeed;
		if (PlaneCDO->PlaneMesh)
		{
			Plane->SetSkeletalMesh(PlaneCDO->PlaneMesh->GetSkeletalMeshAsset());
			if (UClass* AnimClass = PlaneCDO->PlaneMesh->GetAnimClass())
			{
				Plane->SetAnimInstanceClass(AnimClass);
			}
			Plane->SetWorldScale3D(PlaneCDO->PlaneMesh->GetRelativeScale3D());
		}
		if (PlaneCDO->CameraBoom)
		{
			BoomLength = PlaneCDO->CameraBoom->TargetArmLength;
			BoomHeight = PlaneCDO->CameraBoom->GetRelativeLocation().Z;
		}
		PlaneMeshRotation = PlaneCDO->PlaneMesh ? PlaneCDO->PlaneMesh->GetRelativeRotation() : FRotator::ZeroRotator;
	}

	WallCenter = RouteStart - Fwd * ElsewhereDistance + Fwd * Speed * BRIntro::Hit;
	RiftCenter = RouteStart - Fwd * Speed * (Duration - BRIntro::Out);
	ShotCCam = RiftCenter + Fwd * 15000.f + Side * 2600.f - FVector(0.f, 0.f, 700.f);
	HandoffRot = FRotator(HandoffRotationOffset.Pitch, Fwd.Rotation().Yaw + HandoffRotationOffset.Yaw, 0.f);

	const FRotator SheetRot = FRotationMatrix::MakeFromZX(Fwd, FVector::UpVector).Rotator();
	Wall->SetWorldLocationAndRotation(WallCenter, SheetRot);
	Wall->SetWorldScale3D(FVector(WallScale));
	WallBack->SetWorldLocationAndRotation(WallCenter + Fwd * 2500.f, SheetRot);
	WallBack->SetWorldScale3D(FVector(WallScale * 1.6f));
	Rift->SetWorldLocationAndRotation(RiftCenter, SheetRot);
	Rift->SetWorldScale3D(FVector(RiftScale));

	if (UMaterialInterface* Matrix = MatrixMaterial.LoadSynchronous())
	{
		WallMID = UMaterialInstanceDynamic::Create(Matrix, this);
		WallBackMID = UMaterialInstanceDynamic::Create(Matrix, this);
		RiftMID = UMaterialInstanceDynamic::Create(Matrix, this);
		WallBackMID->SetScalarParameterValue(TEXT("Glow"), 2.0f);
		WallBackMID->SetScalarParameterValue(TEXT("Density"), 320.0f);
		RiftMID->SetScalarParameterValue(TEXT("Density"), 90.0f);
		// Sheet V runs horizontally in world, so swap UVs to make the code rain vertical.
		for (UMaterialInstanceDynamic* MID : { WallMID.Get(), WallBackMID.Get(), RiftMID.Get() })
		{
			MID->SetScalarParameterValue(TEXT("Swap"), 1.0f);
			MID->SetScalarParameterValue(TEXT("Fall"), MatrixFallDirection);
		}
		Wall->SetMaterial(0, WallMID);
		WallBack->SetMaterial(0, WallBackMID);
		Rift->SetMaterial(0, RiftMID);
	}
	if (UMaterialInterface* Glitch = GlitchMaterial.LoadSynchronous())
	{
		GlitchMID = UMaterialInstanceDynamic::Create(Glitch, this);
		Camera->PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, GlitchMID));
	}
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = 0.35f;

	if (APlayerController* P = PC.Get())
	{
		P->SetIgnoreMoveInput(true);
		P->SetIgnoreLookInput(true);
		P->SetControlRotation(HandoffRot);
		P->SetViewTarget(this);

		SkipInput = NewObject<UInputComponent>(this, TEXT("BR_IntroSkip"));
		SkipInput->Priority = 50;
		SkipInput->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ABR_IntroCinematic::SkipPressed);
		SkipInput->BindKey(EKeys::Escape, IE_Pressed, this, &ABR_IntroCinematic::SkipPressed);
		P->PushInputComponent(SkipInput);
	}
	bInitialised = true;
}

FVector ABR_IntroCinematic::PlaneAt(float T) const
{
	if (T < BRIntro::Out)
	{
		return WallCenter - Fwd * Speed * (BRIntro::Hit - T);
	}
	return RouteStart - Fwd * Speed * (Duration - T);
}

void ABR_IntroCinematic::Evaluate(float T, FVector& OutCamLoc, FRotator& OutCamRot, float& OutFov, bool& bOutCut)
{
	using namespace BRIntro;
	const FVector Up = FVector::UpVector;
	const FVector P = PlaneAt(T);
	int32 Shot = 0;
	if (T < ShotB)
	{
		// Wide tracking shot beside the plane, it slowly overtakes the camera.
		Shot = 0;
		const FVector P0 = PlaneAt(0.f);
		OutCamLoc = P0 + Fwd * (Speed * 0.9f * T - 1800.f) + Side * 5200.f + Up * 500.f;
		OutCamRot = (P + Fwd * 900.f - OutCamLoc).Rotation();
		OutFov = 50.f;
	}
	else if (T < Out)
	{
		// Chase from behind: the matrix wall fills the sky ahead.
		Shot = 1;
		const float A = (T - ShotB) / (Hit - ShotB);
		OutCamLoc = P - Fwd * FMath::Lerp(8000.f, 6500.f, A) + Up * FMath::Lerp(1900.f, 900.f, A) + Side * 1400.f;
		OutCamRot = (P + Fwd * 16000.f - OutCamLoc).Rotation();
		OutFov = FMath::Lerp(65.f, 80.f, Smooth(A));
	}
	else if (T < ShotD)
	{
		// Out of the rift over the island: fixed camera ahead, the plane roars past.
		Shot = 2;
		OutCamLoc = ShotCCam;
		OutCamRot = (P - OutCamLoc).Rotation();
		OutFov = 62.f;
	}
	else
	{
		// Glide into the plane's orbit camera.
		Shot = 3;
		const float A = Smooth((T - ShotD) / FMath::Max(0.1f, Duration - ShotD));
		const FVector Pivot = P + Up * BoomHeight;
		const FVector OrbitLoc = Pivot - HandoffRot.Vector() * BoomLength;
		const FRotator LookRot = (P - ShotCCam).Rotation();
		OutCamLoc = FMath::Lerp(ShotCCam, OrbitLoc, A);
		OutCamRot = FQuat::Slerp(LookRot.Quaternion(), HandoffRot.Quaternion(), A).Rotator();
		OutFov = FMath::Lerp(62.f, 90.f, A);
	}
	bOutCut = Shot != LastShot && Shot != 3;
	LastShot = Shot;
}

void ABR_IntroCinematic::UpdateEffects(float T, float DeltaSeconds)
{
	using namespace BRIntro;
	float G = 0.0f;
	float Flash = 0.0f;
	const float Spike = Hash(FMath::FloorToFloat(T * 11.0f));
	if (T >= 5.4f && T < Hit - 0.7f)
	{
		G = Spike > 0.72f ? 0.25f + 0.2f * Spike : 0.0f;
	}
	else if (T >= Hit - 0.7f && T < Hit)
	{
		G = FMath::Lerp(0.35f, 1.0f, (T - (Hit - 0.7f)) / 0.7f);
	}
	else if (T >= Hit && T < Out)
	{
		G = 1.0f;
		Flash = FMath::Clamp((T - Hit) / 0.2f, 0.0f, 1.0f);
	}
	else if (T >= Out && T < Out + 2.4f)
	{
		const float A = (T - Out) / 2.4f;
		G = FMath::Max(1.0f - A, Spike > 0.8f ? 0.5f : 0.0f) * (1.0f - A * 0.6f);
		Flash = FMath::Clamp(1.0f - (T - Out) / 0.5f, 0.0f, 1.0f);
	}
	else if (T >= 12.2f && T < 12.35f)
	{
		G = 0.3f;
	}
	GlitchAlpha = G;
	if (GlitchMID)
	{
		GlitchMID->SetScalarParameterValue(TEXT("Intensity"), G);
		GlitchMID->SetScalarParameterValue(TEXT("Flash"), Flash);
	}

	// Plane flickers like a corrupted signal while crossing.
	const bool bCrossing = (T > Hit - 0.35f && T < Out) || (T >= Out && T < Out + 0.9f);
	const bool bShow = !bCrossing || Hash(FMath::FloorToFloat(T * 24.0f) + 3.1f) > 0.45f;
	Plane->SetVisibility(T < Hit + 0.3f ? bShow : (T >= Out ? bShow : false));

	const bool bRegion1 = T < Out;
	Wall->SetVisibility(bRegion1);
	WallBack->SetVisibility(bRegion1);
	const float RiftA = T < Out ? 0.0f : 1.0f - Smooth((T - (Out + 1.6f)) / 1.8f);
	Rift->SetVisibility(!bRegion1 && RiftA > 0.01f);
	Rift->SetWorldScale3D(FVector(RiftScale * FMath::Max(0.01f, RiftA)));
	if (WallMID)
	{
		WallMID->SetScalarParameterValue(TEXT("Glow"), 4.0f + 6.0f * FMath::Clamp((T - 6.0f) / 2.0f, 0.0f, 1.0f));
		WallMID->SetScalarParameterValue(TEXT("Impact"), T < Hit ? 0.0f : FMath::Clamp((T - Hit) / 0.7f, 0.0f, 1.0f));
	}
	if (RiftMID)
	{
		RiftMID->SetScalarParameterValue(TEXT("Glow"), 12.0f * RiftA);
		RiftMID->SetScalarParameterValue(TEXT("Impact"), FMath::Clamp((T - Out) / 0.8f, 0.0f, 1.0f));
	}
}

void ABR_IntroCinematic::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bInitialised || bFinished)
	{
		return;
	}

	// Follow the replicated PreMatch countdown so every client sees the same moment.
	const UWorld* World = GetWorld();
	const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
	const UBR_MatchFlowComponent* Flow = GS ? GS->MatchFlowComponent.Get() : nullptr;
	float Target = Time + DeltaSeconds;
	if (Flow)
	{
		if (Flow->GetMatchPhase() != EBR_MatchPhase::PreMatch)
		{
			Finish();
			return;
		}
		const float Remaining = Flow->GetPhaseTimeRemaining();
		if (Remaining >= 0.0f)
		{
			const float Synced = Duration - Remaining;
			if (FMath::Abs(Synced - Target) > 0.25f)
			{
				Target = Synced;
			}
		}
	}
	Time = FMath::Clamp(Target, 0.0f, Duration);

	const FVector P = PlaneAt(Time);
	const float Wobble = Time < BRIntro::Hit ? 0.0f : FMath::Clamp(1.0f - (Time - BRIntro::Out) / 2.0f, 0.0f, 1.0f);
	const FRotator PlaneRot(1.5f * FMath::Sin(Time * 0.9f) + Wobble * 4.0f * FMath::Sin(Time * 17.0f),
		Fwd.Rotation().Yaw,
		2.5f * FMath::Sin(Time * 0.6f) + Wobble * 9.0f * FMath::Sin(Time * 11.0f));
	Plane->SetWorldLocationAndRotation(P, (PlaneRot.Quaternion() * PlaneMeshRotation.Quaternion()).Rotator());
	ABR_Aeroplane::ApplyFlightPose(Plane);

	FVector CamLoc;
	FRotator CamRot;
	float Fov = 60.f;
	bool bCut = false;
	Evaluate(Time, CamLoc, CamRot, Fov, bCut);
	if (bCut || LastShot == 3)
	{
		SmoothedRot = CamRot;
	}
	else
	{
		SmoothedRot = FMath::RInterpTo(SmoothedRot, CamRot, DeltaSeconds, 5.0f);
	}
	const float Shake = GlitchAlpha * 60.0f;
	CamLoc += FVector(FMath::PerlinNoise1D(Time * 7.0f), FMath::PerlinNoise1D(Time * 7.0f + 10.f), FMath::PerlinNoise1D(Time * 7.0f + 20.f)) * Shake;
	Camera->SetWorldLocationAndRotation(CamLoc, SmoothedRot);
	Camera->SetFieldOfView(Fov);
	UpdateEffects(Time, DeltaSeconds);

	if (APlayerController* P2 = PC.Get())
	{
		if (P2->GetViewTarget() != this)
		{
			P2->SetViewTarget(this);
		}
	}
	if (Time >= Duration)
	{
		Finish();
	}
}

void ABR_IntroCinematic::SkipPressed()
{
	Finish();
}

void ABR_IntroCinematic::Finish()
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	if (APlayerController* P = PC.Get())
	{
		P->SetIgnoreMoveInput(false);
		P->SetIgnoreLookInput(false);
		if (SkipInput)
		{
			P->PopInputComponent(SkipInput);
		}
		if (P->GetViewTarget() == this)
		{
			APawn* Pawn = P->GetPawn();
			AActor* Back = Pawn && Pawn->GetAttachParentActor() ? Pawn->GetAttachParentActor() : Pawn;
			P->SetControlRotation(HandoffRot);
			P->SetViewTarget(Back ? Back : static_cast<AActor*>(P));
		}
	}
	SetLifeSpan(0.1f);
}

void ABR_IntroCinematic::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (!bFinished)
	{
		Finish();
	}
	Super::EndPlay(EndPlayReason);
}
