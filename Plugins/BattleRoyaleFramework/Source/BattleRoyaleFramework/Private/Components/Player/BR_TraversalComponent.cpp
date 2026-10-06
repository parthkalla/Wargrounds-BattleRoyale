#include "Components/Player/BR_TraversalComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Game/BR_Character.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarBRTraversalDebug(TEXT("BR.TraversalDebug"), 0, TEXT("Log traversal obstacle measurements"));
static TAutoConsoleVariable<int32> CVarBRTraversalAuto(TEXT("BR.TraversalAuto"), 0, TEXT("Traverse automatically when running into an obstacle (testing)"));

namespace BRTraversal
{
	const TCHAR* Root = TEXT("/Game/Characters/UEFN_Mannequin/Animations/Traversal/");

	static AStaticMeshActor* SpawnBox(UWorld* World, const FVector& Center, const FVector& Size)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* Box = World->SpawnActor<AStaticMeshActor>(Center, FRotator::ZeroRotator);
		if (Box && Cube)
		{
			Box->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Box->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Box->SetActorScale3D(Size / 100.f);
			if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
			{
				Box->GetStaticMeshComponent()->SetMaterial(0, Mat);
			}
		}
		return Box;
	}

	// BR.TraversalTest <0 hurdle wall, 1 vault wall, 2 mantle box, 3 climb box>: a floating test platform in front of the player.
	static void Test(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		ACharacter* Character = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		if (!Character)
		{
			return;
		}
		const int32 Kind = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
		const FVector Base = Character->GetActorLocation() + FVector(0.f, 0.f, 4000.f);
		SpawnBox(World, Base + FVector(0.f, 0.f, -25.f), FVector(3000.f, 1200.f, 50.f));
		static const TCHAR* Props[] = {
			TEXT("/Game/MilitaryAirport/Meshes/Props/SM_Container.SM_Container"),
			TEXT("/Game/MilitaryAirport/Meshes/Props/SM_Crate_Stack_04.SM_Crate_Stack_04"),
			TEXT("/Game/MilitaryAirport/Meshes/Props/SM_Pallet_4_Stack.SM_Pallet_4_Stack") };
		if (Kind >= 4)
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Props[FMath::Clamp(Kind - 4, 0, 2)]);
			AStaticMeshActor* Prop = Mesh ? World->SpawnActor<AStaticMeshActor>(Base, FRotator(0.f, 90.f, 0.f)) : nullptr;
			if (Prop)
			{
				Prop->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Prop->GetStaticMeshComponent()->SetStaticMesh(Mesh);
				const FBox B = Prop->GetComponentsBoundingBox(true);
				Prop->AddActorWorldOffset(FVector(Base.X + 500.f - B.Min.X, Base.Y - B.GetCenter().Y, Base.Z - B.Min.Z));
			}
		}
		else
		{
			static const FVector Sizes[] = { FVector(20.f, 400.f, 90.f), FVector(35.f, 400.f, 120.f), FVector(400.f, 400.f, 130.f), FVector(400.f, 400.f, 240.f) };
			const FVector S = Sizes[FMath::Clamp(Kind, 0, 3)];
			SpawnBox(World, Base + FVector(500.f + S.X * 0.5f, 0.f, S.Z * 0.5f), S);
		}
		const float HH = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Character->TeleportTo(Base + FVector(-600.f, 0.f, HH + 5.f), FRotator::ZeroRotator);
		PC->SetControlRotation(FRotator(-12.f, 0.f, 0.f));
	}

	static FAutoConsoleCommandWithWorldAndArgs TestCmd(TEXT("BR.TraversalTest"), TEXT("BR.TraversalTest <0 hurdle, 1 vault, 2 mantle, 3 climb, 4 container, 5 crate stack, 6 pallet stack>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Test));
}

UBR_TraversalComponent::UBR_TraversalComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

bool UBR_TraversalComponent::Measure(ACharacter* Character, FObstacle& Out) const
{
	UWorld* World = GetWorld();
	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float R = Capsule->GetScaledCapsuleRadius();
	const float HH = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Loc = Character->GetActorLocation();
	const float Feet = static_cast<float>(Loc.Z) - HH;

	FVector Dir = Character->GetVelocity().GetSafeNormal2D();
	if (Dir.IsNearlyZero() || Character->GetVelocity().Size2D() < 60.f)
	{
		Dir = Character->GetActorForwardVector().GetSafeNormal2D();
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRTraversal), false, Character);
	// Visibility is the common channel used by level props, instanced meshes and
	// container kits. Using the pawn object channel here skipped meshes that did
	// not explicitly set a Pawn response, which made traversal fail on props.
	ECollisionChannel Channel = ECC_Visibility;
	const FCollisionShape Probe = FCollisionShape::MakeSphere(18.f);
	FHitResult Wall;
	bool bWall = false;
	for (const float Z : { 45.f, 85.f, 130.f })
	{
		const FVector From(Loc.X, Loc.Y, Feet + Z);
		if (World->SweepSingleByChannel(Wall, From, From + Dir * (ReachDistance + R), FQuat::Identity, Channel, Probe, Params)
			&& !Wall.bStartPenetrating && FMath::Abs(Wall.Normal.Z) < 0.6f)
		{
			bWall = true;
			break;
		}
	}
	// Some window frames are configured as WorldStatic but ignore Visibility.
	// Retry the same probe on the static-world channel before declaring that
	// there is no obstacle.
	if (!bWall)
	{
		Channel = ECC_WorldStatic;
		for (const float Z : { 45.f, 85.f, 130.f })
		{
			const FVector From(Loc.X, Loc.Y, Feet + Z);
			if (World->SweepSingleByChannel(Wall, From, From + Dir * (ReachDistance + R), FQuat::Identity, Channel, Probe, Params)
				&& !Wall.bStartPenetrating && FMath::Abs(Wall.Normal.Z) < 0.6f)
			{
				bWall = true;
				break;
			}
		}
	}
	if (!bWall)
	{
		return false;
	}
	// Ribbed or bevelled faces (containers, crates) tilt the hit normal; the swept normal plus a straight-in ray averages that out.
	FVector N = FVector(Wall.Normal.X, Wall.Normal.Y, 0.f).GetSafeNormal();
	FHitResult Ray;
	const FVector RayFrom(Loc.X, Loc.Y, Wall.ImpactPoint.Z);
	if (World->LineTraceSingleByChannel(Ray, RayFrom, RayFrom + Dir * (ReachDistance + R + 40.f), Channel, Params) && !Ray.bStartPenetrating)
	{
		N = (N + FVector(Ray.ImpactNormal.X, Ray.ImpactNormal.Y, 0.f).GetSafeNormal()).GetSafeNormal();
	}
	if (N.IsNearlyZero() || FVector::DotProduct(-N, Dir) < 0.35f)
	{
		return false;
	}
	Out.Normal = N;
	Out.WallPoint = FVector(Wall.ImpactPoint.X, Wall.ImpactPoint.Y, Feet);

	FHitResult Top;
	// A window has a frame/sill between the player and the actual landing
	// surface. Probe progressively farther through it instead of assuming the
	// landing plane is always 28 cm behind the first wall hit.
	bool bFoundTop = false;
	for (const float Back : { 28.f, 70.f, 115.f })
	{
		const FVector TopXY = Out.WallPoint - N * Back;
		const FVector TopFrom(TopXY.X, TopXY.Y, Feet + MaxClimbHeight + 40.f);
		if (World->SweepSingleByChannel(Top, TopFrom, FVector(TopXY.X, TopXY.Y, Feet - 10.f), FQuat::Identity, Channel, FCollisionShape::MakeSphere(10.f), Params)
			&& !Top.bStartPenetrating && Top.Normal.Z >= 0.6f)
		{
			bFoundTop = true;
			break;
		}
	}
	if (!bFoundTop)
	{
		return false;
	}
	Out.TopZ = static_cast<float>(Top.ImpactPoint.Z);
	Out.Height = Out.TopZ - Feet;

	Out.Depth = 200.f;
	for (float D = 35.f; D <= 320.f; D += 15.f)
	{
		const FVector P = Out.WallPoint - N * D;
		FHitResult H;
		if (!World->LineTraceSingleByChannel(H, FVector(P.X, P.Y, Out.TopZ + 40.f), FVector(P.X, P.Y, Out.TopZ - 60.f), Channel, Params)
			|| H.ImpactPoint.Z < Out.TopZ - 40.f)
		{
			Out.Depth = D - 15.f;
			break;
		}
	}

	const FCollisionShape Body = FCollisionShape::MakeCapsule(R, HH);
	const FVector OnTop = Out.WallPoint - N * (R + 25.f) + FVector(0.f, 0.f, Out.TopZ - Feet + HH + 4.f);
	Out.bRoomOnTop = !World->OverlapAnyTestByChannel(OnTop, FQuat::Identity, Channel, Body, Params);

	Out.bLanding = false;
	if (Out.Depth <= MaxVaultDepth)
	{
		const FVector P = Out.WallPoint - N * (Out.Depth + R + 60.f);
		FHitResult Floor;
		if (World->LineTraceSingleByChannel(Floor, FVector(P.X, P.Y, Out.TopZ + 20.f), FVector(P.X, P.Y, Feet - 300.f), Channel, Params)
			&& Floor.ImpactNormal.Z > 0.6f && Floor.ImpactPoint.Z < Out.TopZ - 40.f)
		{
			Out.LandZ = static_cast<float>(Floor.ImpactPoint.Z);
			Out.bLanding = !World->OverlapAnyTestByChannel(FVector(P.X, P.Y, Out.LandZ + HH + 4.f), FQuat::Identity, Channel, Body, Params);
		}
	}
	if (CVarBRTraversalDebug.GetValueOnGameThread())
	{
		UE_LOG(LogTemp, Display, TEXT("BR traversal: h=%.0f depth=%.0f roomTop=%d landing=%d landZ=%.0f"), Out.Height, Out.Depth, Out.bRoomOnTop, Out.bLanding, Out.LandZ - Feet);
	}
	return true;
}

bool UBR_TraversalComponent::TryTraversal()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Character || !Move || IsTraversing() || !Character->IsLocallyControlled())
	{
		return false;
	}
	const bool bAir = Move->IsFalling();
	if (!bAir && !Move->IsMovingOnGround())
	{
		return false;
	}
	FObstacle Obs;
	if (!Measure(Character, Obs))
	{
		return false;
	}
	EBR_TraversalType Want = EBR_TraversalType::None;
	const float Speed = Character->GetVelocity().Size2D();
	if (bAir)
	{
		if (Obs.Height >= 35.f && Obs.Height <= 250.f && Obs.bRoomOnTop)
		{
			Want = EBR_TraversalType::Mantle;
		}
	}
	else if (Obs.Height >= 35.f)
	{
		const bool bThin = Obs.Depth <= MaxVaultDepth && Obs.bLanding && Obs.Height <= MaxVaultHeight;
		if (bThin)
		{
			Want = Speed > 300.f && Obs.Height <= 100.f ? EBR_TraversalType::Hurdle : EBR_TraversalType::Vault;
		}
		else if (Obs.bRoomOnTop)
		{
			Want = Obs.Height <= 160.f ? EBR_TraversalType::Mantle : EBR_TraversalType::Climb;
		}
	}
	if (Want == EBR_TraversalType::None)
	{
		return false;
	}
	Begin(Character, Want, Obs);
	return IsTraversing();
}

FVector UBR_TraversalComponent::ClipRoot(float InTime) const
{
	FTransform Atom = FTransform::Identity;
	if (Seq)
	{
		Seq->GetBoneTransform(Atom, FSkeletonPoseBoneIndex(0), FAnimExtractContext(static_cast<double>(InTime)), false);
	}
	return Atom.GetLocation();
}

void UBR_TraversalComponent::Begin(ACharacter* Character, EBR_TraversalType InType, const FObstacle& Obs)
{
	const float Speed = Character->GetVelocity().Size2D();
	FClip Clip { TEXT(""), 0.f, 1.f, 1.f };
	switch (InType)
	{
	case EBR_TraversalType::Hurdle:
		Clip = { TEXT("Hurdle/M_Neutral_Traversal_Hurdle_1_0_run_F_Lfoot"), 0.08f, 0.45f, 1.1f };
		break;
	case EBR_TraversalType::Vault:
		Clip = Speed > 300.f ? FClip{ TEXT("Vault/M_Neutral_Traversal_Vault_1_0_run_F_Lfoot"), 0.12f, 0.45f, 1.1f }
			: FClip{ TEXT("Vault/M_Neutral_Traversal_Vault_1_0_stand_F_Lfoot"), 0.0f, 0.42f, 1.1f };
		break;
	case EBR_TraversalType::Mantle:
		if (Speed > 300.f)
		{
			Clip = { TEXT("Mantle/M_Neutral_Traversal_Mantle_1_0_run_F_Lfoot"), 0.1f, 0.5f, 1.1f };
		}
		else if (Speed > 120.f)
		{
			Clip = { TEXT("Mantle/M_Neutral_Traversal_Mantle_1_0_walk_F_Lfoot"), 0.1f, 0.5f, 1.15f };
		}
		else
		{
			Clip = { TEXT("Mantle/M_Neutral_Traversal_Mantle_1_0_stand_F_Lfoot"), 0.0f, 0.62f, 1.15f };
		}
		break;
	case EBR_TraversalType::Climb:
		Clip = { TEXT("Climb/M_Neutral_Traversal_Climb_Start_2_5_stand_F_Lfoot"), 0.0f, 0.7f, 1.2f };
		break;
	default:
		return;
	}
	const FString Name = FPaths::GetBaseFilename(Clip.Path);
	Seq = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s%s.%s"), BRTraversal::Root, Clip.Path, *Name));
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	if (!Seq || !Anim)
	{
		return;
	}

	const float Len = Seq->GetPlayLength();
	T0 = Clip.From * Len;
	T1 = Clip.To * Len;
	Time = T0;
	Rate = Clip.Rate;
	Root0 = ClipRoot(T0);
	const FVector R1 = ClipRoot(T1) - Root0;

	const float HH = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float R = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
	StartLoc = Character->GetActorLocation();
	const float Feet = static_cast<float>(StartLoc.Z) - HH;
	Fwd = -Obs.Normal;
	Character->SetActorRotation(FRotator(0.f, Fwd.Rotation().Yaw, 0.f));

	FVector Target;
	if (InType == EBR_TraversalType::Hurdle || InType == EBR_TraversalType::Vault)
	{
		Target = Obs.WallPoint + Fwd * (Obs.Depth + R + 60.f);
		Target.Z = Obs.LandZ + HH;
		float Peak = 30.f;
		for (int32 i = 0; i <= 20; ++i)
		{
			Peak = FMath::Max(Peak, static_cast<float>((ClipRoot(FMath::Lerp(T0, T1, i / 20.f)) - Root0).Z));
		}
		ScaleZ = FMath::Clamp((Obs.TopZ + 12.f - Feet) / Peak, 0.4f, 3.f);
		DropZ = static_cast<float>(Target.Z - StartLoc.Z);
	}
	else
	{
		Target = Obs.WallPoint + Fwd * (R + 25.f);
		Target.Z = Obs.TopZ + HH + 2.f;
		ScaleZ = FMath::Clamp(static_cast<float>((Target.Z - StartLoc.Z) / FMath::Max(10.0, R1.Z)), 0.2f, 3.5f);
		DropZ = 0.f;
	}
	const float Dist = static_cast<float>(FVector::DotProduct(Target - StartLoc, Fwd));
	ScaleF = FMath::Clamp(Dist / FMath::Max(10.f, static_cast<float>(R1.Y)), 0.25f, 2.5f);
	ExitSpeed = InType == EBR_TraversalType::Hurdle || InType == EBR_TraversalType::Vault ? FMath::Max(Speed, 250.f) : 0.f;

	SavedRootMode = static_cast<uint8>(Anim->RootMotionMode.GetValue());
	Anim->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	Montage = Anim->PlaySlotAnimationAsDynamicMontage(Seq, TEXT("DefaultSlot"), 0.12f, 0.25f, Rate, 1, -1.f, T0);

	Move->StopMovementImmediately();
	Move->SetMovementMode(MOVE_Flying);
	Type = InType;
	if (ABR_Character* BR = Cast<ABR_Character>(Character))
	{
		BR->SetTraversalActive(true);
	}
	if (CVarBRTraversalDebug.GetValueOnGameThread())
	{
		UE_LOG(LogTemp, Display, TEXT("BR traversal: %s type=%d T=%.2f..%.2f scaleF=%.2f scaleZ=%.2f dist=%.0f"), *Name, (int32)InType, T0, T1, ScaleF, ScaleZ, Dist);
	}
}

void UBR_TraversalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}
	if (!IsTraversing())
	{
		if (CVarBRTraversalAuto.GetValueOnGameThread() && Character->GetVelocity().Size2D() > 100.f)
		{
			TryTraversal();
		}
		return;
	}
	Time = FMath::Min(Time + DeltaTime * Rate, T1);
	const FVector C = ClipRoot(Time) - Root0;
	const float Alpha = FMath::Clamp((Time - T0) / FMath::Max(0.01f, T1 - T0), 0.f, 1.f);
	float Z = static_cast<float>(C.Z) * ScaleZ;
	if (Type == EBR_TraversalType::Hurdle || Type == EBR_TraversalType::Vault)
	{
		Z = FMath::Max(0.f, Z) + DropZ * FMath::SmoothStep(0.5f, 1.f, Alpha);
	}
	const FVector Loc = StartLoc + Fwd * (C.Y * ScaleF) + FVector(0.f, 0.f, Z);
	Character->SetActorLocation(Loc, false, nullptr, ETeleportType::None);
	Character->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	if (Time >= T1)
	{
		Finish(Character, false);
	}
}

void UBR_TraversalComponent::Finish(ACharacter* Character, bool bInterrupted)
{
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	if (UAnimInstance* Anim = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
	{
		if (Montage)
		{
			Anim->Montage_Stop(0.3f, Montage);
		}
		Anim->SetRootMotionMode(static_cast<ERootMotionMode::Type>(SavedRootMode));
	}
	Montage = nullptr;
	Type = EBR_TraversalType::None;
	Move->SetMovementMode(MOVE_Falling);
	Move->Velocity = Fwd * ExitSpeed;
	if (ABR_Character* BR = Cast<ABR_Character>(Character))
	{
		BR->SetTraversalActive(false);
	}
}
