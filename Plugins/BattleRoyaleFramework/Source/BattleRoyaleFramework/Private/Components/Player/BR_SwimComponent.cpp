#include "Components/Player/BR_SwimComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Fx.h"
#include "Game/BR_Character.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

static TAutoConsoleVariable<int32> CVarBRUnderwaterPP(
	TEXT("BR.UnderwaterPP"), 1,
	TEXT("0 = ocean actor only, 1 = always add the character's own underwater post process, 2 = own post process only without an Oceanology ocean"));

UBR_SwimComponent::UBR_SwimComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	auto Anim = [](const TCHAR* Name)
	{
		return TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/BR_Anims/Swim/%s_UEFN.%s_UEFN"), Name, Name)));
	};
	SurfaceIdleAnim = Anim(TEXT("Swim_Surface_Idle"));
	SurfaceSlowAnim = Anim(TEXT("Swim_Surface_Slow_Forward"));
	SurfaceFastAnim = Anim(TEXT("Swim_Surface_Forward"));
	UnderwaterIdleAnim = Anim(TEXT("Swim_Surface_Idle"));
	UnderwaterMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/BR_FX/M_BR_Underwater.M_BR_Underwater")));
	UnderwaterForwardAnim = Anim(TEXT("Swim_Underwater_Forward"));
	UnderwaterUpAnim = Anim(TEXT("Swim_Underwater_Forward_Up"));
	UnderwaterDownAnim = Anim(TEXT("Swim_Underwater_Forward_Down"));
}

void UBR_SwimComponent::BeginPlay()
{
	Super::BeginPlay();
	Breath = BreathSeconds;
	ResolveWaterSurface();
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		// Vertical velocity is written here every frame, before the movement component integrates it.
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->AddTickPrerequisiteComponent(this);
		}
	}
}

void UBR_SwimComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_SwimComponent, bSwimming);
	DOREPLIFETIME(UBR_SwimComponent, bUnderwater);
}

void UBR_SwimComponent::ResolveWaterSurface()
{
	if (bSurfaceResolved || !GetWorld())
	{
		return;
	}
	bSurfaceResolved = true;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->GetClass()->GetName().Contains(TEXT("OceanologyInfiniteOcean")))
		{
			WaterSurfaceZ = static_cast<float>(It->GetActorLocation().Z);
			// The ocean's underwater post process only applies inside this box, which by default covers
			// 800 m around the actor; the island is 4 km wide, so stretch it over the whole map.
			TInlineComponentArray<UBoxComponent*> Boxes(*It);
			for (UBoxComponent* Box : Boxes)
			{
				if (Box->GetName().Contains(TEXT("UnderwaterBox")))
				{
					const FVector Extent = Box->GetUnscaledBoxExtent();
					Box->SetBoxExtent(FVector(FMath::Max(Extent.X, 600000.0), FMath::Max(Extent.Y, 600000.0), Extent.Z), false);
					bOceanUnderwaterBoxFound = true;
				}
			}
			break;
		}
	}
}

float UBR_SwimComponent::ReadVerticalInput() const
{
	if (DebugVerticalInput > -2.f)
	{
		return DebugVerticalInput;
	}
	const APawn* Pawn = GetOwningPawn();
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return 0.f;
	}
	float Value = 0.f;
	if (PC->IsInputKeyDown(EKeys::SpaceBar))
	{
		Value += 1.f;
	}
	if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C))
	{
		Value -= 1.f;
	}
	return Value;
}

void UBR_SwimComponent::ServerSetVerticalInput_Implementation(float Value)
{
	VerticalInput = FMath::Clamp(Value, -1.f, 1.f);
}

void UBR_SwimComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Character || !Move)
	{
		return;
	}

	if (Character->IsLocallyControlled())
	{
		const float NewInput = ReadVerticalInput();
		if (!FMath::IsNearlyEqual(NewInput, VerticalInput))
		{
			VerticalInput = NewInput;
			if (!Character->HasAuthority())
			{
				ServerSetVerticalInput(NewInput);
			}
		}
	}

	const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Loc = Character->GetActorLocation();
	const float FeetDepth = WaterSurfaceZ - static_cast<float>(Loc.Z - HalfHeight);
	const bool bControlsMovement = Character->HasAuthority() || Character->IsLocallyControlled();

	UBR_SkydiveComponent* Skydive = Character->FindComponentByClass<UBR_SkydiveComponent>();
	const bool bSkydiving = Skydive && Skydive->bIsSkydiving;
	if (bSkydiving)
	{
		// Dropping into the sea ends the skydive at the surface instead of sinking to the seabed.
		if (FeetDepth > 20.f && Character->HasAuthority())
		{
			Skydive->EndSkydive();
		}
		else
		{
			UpdateCameraEffect();
			return;
		}
	}

	if (Character->GetAttachParentActor() != nullptr)
	{
		if (bSwimming && bControlsMovement)
		{
			StopSwimming();
		}
		UpdateCameraEffect();
		return;
	}

	if (bControlsMovement)
	{
		if (!bSwimming && FeetDepth > EnterDepth)
		{
			StartSwimming();
		}
		else if (bSwimming && FeetDepth < ExitDepth && HasGroundBelow(HalfHeight + 40.f))
		{
			StopSwimming();
		}
		if (bSwimming)
		{
			// Something else (landing, abilities) may have switched the mode; swimming owns it while in water.
			if (Move->MovementMode != MOVE_Flying)
			{
				Move->SetMovementMode(MOVE_Flying);
			}
			UpdateSwimMovement(DeltaTime);
		}
	}

	if (Character->HasAuthority())
	{
		const float HeadZ = static_cast<float>(Loc.Z) + HalfHeight * 0.8f;
		bUnderwater = bSwimming && HeadZ < WaterSurfaceZ - 5.f;
		UpdateBreath(DeltaTime);
	}
	UpdateAnimation();
	UpdateCameraEffect();
}

bool UBR_SwimComponent::HasGroundBelow(float Distance) const
{
	const AActor* Owner = GetOwner();
	const UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return false;
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRSwimGround), false, Owner);
	const FVector Start = Owner->GetActorLocation();
	return World->LineTraceSingleByChannel(Hit, Start, Start - FVector(0, 0, Distance), ECC_Visibility, Params) && Hit.ImpactNormal.Z > 0.6f;
}

void UBR_SwimComponent::StartSwimming()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move)
	{
		return;
	}
	bSwimming = true;
	if (Character->bIsCrouched)
	{
		Character->UnCrouch();
	}
	SavedMaxFlySpeed = Move->MaxFlySpeed;
	SavedBrakingFlying = Move->BrakingDecelerationFlying;
	bSavedOrientToMovement = Move->bOrientRotationToMovement;
	Move->SetMovementMode(MOVE_Flying);
	Move->bOrientRotationToMovement = true;
	Move->MaxFlySpeed = SwimSpeed;
	Move->BrakingDecelerationFlying = 700.f;
	// Hitting the water from a height carries the body under briefly, then it floats back up.
	Move->Velocity.Z = FMath::Max(Move->Velocity.Z * 0.35f, -650.f);
	Move->Velocity.X *= 0.5f;
	Move->Velocity.Y *= 0.5f;
	Breath = BreathSeconds;
	OnRep_Swimming();
}

void UBR_SwimComponent::StopSwimming()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	bSwimming = false;
	bUnderwater = false;
	if (Move)
	{
		Move->MaxFlySpeed = SavedMaxFlySpeed;
		Move->BrakingDecelerationFlying = SavedBrakingFlying;
		Move->bOrientRotationToMovement = bSavedOrientToMovement;
		if (Move->MovementMode == MOVE_Flying)
		{
			Move->SetMovementMode(HasGroundBelow(Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f) ? MOVE_Walking : MOVE_Falling);
		}
	}
	OnRep_Swimming();
}

void UBR_SwimComponent::OnRep_Swimming()
{
	// Stroke clips carry root motion; montage root motion would override the swim velocity.
	if (const ACharacter* RMOwner = Cast<ACharacter>(GetOwner()))
	{
		if (UAnimInstance* AnimInstance = RMOwner->GetMesh() ? RMOwner->GetMesh()->GetAnimInstance() : nullptr)
		{
			if (bSwimming && AnimInstance->RootMotionMode != ERootMotionMode::IgnoreRootMotion)
			{
				SavedRootMotionMode = AnimInstance->RootMotionMode;
				AnimInstance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
			}
			else if (!bSwimming && AnimInstance->RootMotionMode == ERootMotionMode::IgnoreRootMotion)
			{
				AnimInstance->SetRootMotionMode(SavedRootMotionMode);
			}
		}
	}
	if (!bSwimming)
	{
		StopLoop();
	}
	else if (const AActor* SwimOwner = GetOwner())
	{
		// Bobbing on waves flips swim state often; one splash per real entry.
		const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		if (Now - LastSplashTime > 3.0)
		{
			LastSplashTime = Now;
			const FVector Loc = SwimOwner->GetActorLocation();
			BRFx::Burst(GetWorld(), BRFx::WaterSplash, FVector(Loc.X, Loc.Y, WaterSurfaceZ), 1.5f);
		}
	}
}

void UBR_SwimComponent::UpdateSwimMovement(float DeltaTime)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();

	const APawn* Pawn = Character;
	const bool bSprint = [Pawn]()
	{
		const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
		return PC && PC->IsLocalController() && PC->IsInputKeyDown(EKeys::LeftShift);
	}() || (Cast<ABR_Character>(Character) && Cast<ABR_Character>(Character)->IsSprinting());
	Move->MaxFlySpeed = FMath::FInterpTo(Move->MaxFlySpeed, bSprint ? SwimSprintSpeed : SwimSpeed, DeltaTime, 3.f);

	const float CenterZ = static_cast<float>(Character->GetActorLocation().Z);
	// Treading water keeps the head and shoulders out; a horizontal stroke lies lower in the water.
	const float Speed2D = static_cast<float>(Move->Velocity.Size2D());
	const float FloatZ = WaterSurfaceZ - FMath::GetMappedRangeValueClamped(FVector2f(60.f, 220.f), FVector2f(SurfaceOffset, SurfaceSwimOffset), Speed2D);
	const bool bSubmerged = CenterZ < FloatZ - 40.f;

	// Forward input underwater follows the camera pitch, so looking down and pressing W dives.
	// The follow camera normally looks down at the swimmer, so only a clear look up/down steers the dive.
	float Steer = 0.f;
	float ForwardInput = 0.f;
	const FVector Accel = Move->GetCurrentAcceleration();
	if (bSubmerged || VerticalInput < 0.f)
	{
		const FRotator Control = Character->GetControlRotation().GetNormalized();
		const FVector Forward = FRotator(0.f, Control.Yaw, 0.f).Vector();
		ForwardInput = static_cast<float>(FVector::DotProduct(Accel.GetSafeNormal2D(), Forward)) * FMath::Min(1.f, static_cast<float>(Accel.Size2D() / FMath::Max(1.f, Move->GetMaxAcceleration())));
		if (ForwardInput > 0.1f)
		{
			const float Excess = FMath::Max(FMath::Abs(Control.Pitch) - SteerPitchDeadzone, 0.f);
			Steer = FMath::Sign(Control.Pitch) * FMath::Clamp(Excess / 45.f, 0.f, 1.f) * ForwardInput;
		}
	}

	float TargetVz;
	const float Vertical = FMath::Clamp(VerticalInput + Steer, -1.f, 1.f);
	if (FMath::Abs(Vertical) > 0.05f)
	{
		TargetVz = Vertical * VerticalSpeed;
	}
	else if (bSubmerged)
	{
		TargetVz = ForwardInput > 0.1f ? SwimRiseSpeed : IdleRiseSpeed;
	}
	else
	{
		TargetVz = FMath::Clamp((FloatZ - CenterZ) * 3.f, -250.f, 250.f);
	}
	// The surface is a ceiling: swimming up just settles at the float height.
	if (CenterZ > FloatZ - 5.f && TargetVz > 0.f)
	{
		TargetVz = FMath::Min(TargetVz, (FloatZ - CenterZ) * 3.f);
	}
	Move->Velocity.Z = FMath::FInterpTo(static_cast<float>(Move->Velocity.Z), TargetVz, DeltaTime, 4.f);
}

void UBR_SwimComponent::UpdateBreath(float DeltaTime)
{
	if (!bUnderwater)
	{
		Breath = FMath::Min(BreathSeconds, Breath + DeltaTime * BreathSeconds / 4.f);
		DrownAccum = 0.f;
		return;
	}
	Breath = FMath::Max(0.f, Breath - DeltaTime);
	if (Breath > 0.f)
	{
		return;
	}
	DrownAccum += DrownDamagePerSecond * DeltaTime;
	if (DrownAccum >= 1.f)
	{
		if (UBR_DamageReceiverComponent* Damage = GetOwner()->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			Damage->ReceiveDamage(FMath::FloorToFloat(DrownAccum), FVector::UpVector, false);
		}
		DrownAccum -= FMath::FloorToFloat(DrownAccum);
	}
}

void UBR_SwimComponent::UpdateAnimation()
{
	if (!bSwimming)
	{
		StopLoop();
		return;
	}
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const FVector Vel = Character->GetVelocity();
	const float Speed2D = static_cast<float>(Vel.Size2D());
	const float CenterZ = static_cast<float>(Character->GetActorLocation().Z);
	const bool bDeep = bUnderwater || CenterZ < WaterSurfaceZ - SurfaceSwimOffset - 60.f;

	TSoftObjectPtr<UAnimSequenceBase> Want;
	float Rate = 1.f;
	if (bDeep)
	{
		const float Speed3D = static_cast<float>(Vel.Size());
		if (Speed3D < 60.f)
		{
			Want = UnderwaterIdleAnim;
		}
		else
		{
			Want = Vel.Z > 120.f ? UnderwaterUpAnim : (Vel.Z < -120.f ? UnderwaterDownAnim : UnderwaterForwardAnim);
			Rate = FMath::Clamp(Speed3D / SwimSpeed, 0.8f, 1.4f);
		}
	}
	else if (Speed2D < 60.f)
	{
		Want = SurfaceIdleAnim;
	}
	else if (Speed2D > (SwimSpeed + SwimSprintSpeed) * 0.5f)
	{
		Want = SurfaceFastAnim;
		Rate = FMath::Clamp(Speed2D / SwimSprintSpeed, 0.8f, 1.3f);
	}
	else
	{
		Want = SurfaceSlowAnim;
		Rate = FMath::Clamp(Speed2D / SwimSpeed, 0.8f, 1.3f);
	}
	UAnimSequenceBase* Seq = Want.LoadSynchronous();
	if (Seq && Seq != ActiveAnim)
	{
		PlayLoop(Seq, Rate);
	}
	else if (ActiveMontage)
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->Montage_SetPlayRate(ActiveMontage, Rate);
		}
	}
}

void UBR_SwimComponent::PlayLoop(UAnimSequenceBase* Seq, float PlayRate)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UAnimInstance* AnimInstance = Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance || !Seq)
	{
		return;
	}
	ActiveMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(Seq, AnimSlotName, 0.3f, 0.3f, PlayRate, 100000);
	ActiveAnim = Seq;
}

void UBR_SwimComponent::StopLoop()
{
	if (!ActiveMontage)
	{
		return;
	}
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (UAnimInstance* AnimInstance = Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
	{
		if (AnimInstance->Montage_IsPlaying(ActiveMontage))
		{
			AnimInstance->Montage_Stop(0.3f, ActiveMontage);
		}
	}
	ActiveMontage = nullptr;
	ActiveAnim = nullptr;
}

void UBR_SwimComponent::UpdateCameraEffect()
{
	const APawn* Pawn = GetOwningPawn();
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController() || !PC->PlayerCameraManager)
	{
		return;
	}
	const float CameraZ = static_cast<float>(PC->PlayerCameraManager->GetCameraLocation().Z);
	bCameraUnderwater = CameraZ < WaterSurfaceZ - 2.f;

	// Swimming at the surface keeps the follow camera above the water line.
	if (const ABR_Character* BRChar = Cast<ABR_Character>(Pawn))
	{
		if (USpringArmComponent* Boom = BRChar->CameraBoom)
		{
			float Lift = 0.f;
			if (bSwimming && !bUnderwater && PC->GetViewTarget() == Pawn)
			{
				Lift = FMath::Max(0.f, static_cast<float>(Boom->TargetOffset.Z) + (WaterSurfaceZ + CameraWaveClearance - CameraZ));
				Lift = FMath::Min(Lift, 250.f);
			}
			const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
			Boom->TargetOffset.Z = FMath::FInterpTo(static_cast<float>(Boom->TargetOffset.Z), Lift, Dt, 6.f);
		}
	}

	const int32 Mode = CVarBRUnderwaterPP.GetValueOnGameThread();
	const bool bWant = bCameraUnderwater && (Mode == 1 || (Mode == 2 && !bOceanUnderwaterBoxFound));
	if (bWant && !UnderwaterPP)
	{
		UnderwaterPP = NewObject<UPostProcessComponent>(GetOwner(), TEXT("BR_UnderwaterPP"));
		UnderwaterPP->bUnbound = true;
		UnderwaterPP->Priority = 200.f;
		UnderwaterPP->RegisterComponent();
		FPostProcessSettings& S = UnderwaterPP->Settings;
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(0.85f, 0.9f, 0.95f, 1.f);
		S.bOverride_ColorGain = true;
		S.ColorGain = FVector4(0.85f, 0.97f, 1.f, 1.f);
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(0.92f, 0.92f, 0.92f, 1.f);
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.75f;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 1.4f;
		S.bOverride_DepthOfFieldFocalDistance = true;
		S.DepthOfFieldFocalDistance = 600.f;
		S.bOverride_DepthOfFieldFstop = true;
		S.DepthOfFieldFstop = 2.8f;
		S.bOverride_DepthOfFieldSensorWidth = true;
		S.DepthOfFieldSensorWidth = 60.f;
		if (UMaterialInterface* Mat = UnderwaterMaterial.LoadSynchronous())
		{
			S.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mat));
		}
	}
	if (UnderwaterPP)
	{
		UnderwaterPP->bEnabled = bWant;
	}
}

namespace BRSwimDebug
{
	static void SetVertical(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (UBR_SwimComponent* Swim = Pawn ? Pawn->FindComponentByClass<UBR_SwimComponent>() : nullptr)
		{
			Swim->DebugVerticalInput = Args.Num() > 0 && Args[0] != TEXT("x") ? FCString::Atof(*Args[0]) : TNumericLimits<float>::Lowest();
		}
	}

	static void Teleport(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || Args.Num() < 3)
		{
			return;
		}
		Pawn->TeleportTo(FVector(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2])), Pawn->GetActorRotation());
	}

	static void ToShore(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UBR_SwimComponent* Swim = Pawn ? Pawn->FindComponentByClass<UBR_SwimComponent>() : nullptr;
		if (!Swim || Args.Num() < 1)
		{
			return;
		}
		const float Yaw = FCString::Atof(*Args[0]);
		const float Back = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 600.f;
		const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
		FVector P = Pawn->GetActorLocation();
		FVector LastLand = P;
		for (int32 i = 0; i < 3000; ++i, P += Dir * 100.f)
		{
			FHitResult Hit;
			const FVector Top(P.X, P.Y, 200000.0);
			if (!World->LineTraceSingleByChannel(Hit, Top, FVector(P.X, P.Y, -200000.0), ECC_Visibility))
			{
				continue;
			}
			if (Hit.ImpactPoint.Z > Swim->WaterSurfaceZ + 20.f)
			{
				LastLand = Hit.ImpactPoint;
			}
			else if (Hit.ImpactPoint.Z < Swim->WaterSurfaceZ - 200.f)
			{
				FVector Spot = LastLand - Dir * Back;
				FHitResult SpotHit;
				if (World->LineTraceSingleByChannel(SpotHit, FVector(Spot.X, Spot.Y, 200000.0), FVector(Spot.X, Spot.Y, -200000.0), ECC_Visibility))
				{
					Spot.Z = SpotHit.ImpactPoint.Z;
				}
				Spot.Z += 120.0;
				UE_LOG(LogTemp, Display, TEXT("[SwimDbg] shore at %s, teleport %s"), *LastLand.ToString(), *Spot.ToString());
				Pawn->TeleportTo(Spot, FRotator(0.f, Yaw, 0.f));
				PC->SetControlRotation(FRotator(0.f, Yaw, 0.f));
				return;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("[SwimDbg] no shore found"));
	}

	static FAutoConsoleCommandWithWorldAndArgs ToShoreCmd(TEXT("BR.DebugToShore"), TEXT("BR.DebugToShore Yaw [BackDistance]: teleport onto the nearest beach in that direction"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ToShore));

	static FAutoConsoleCommandWithWorldAndArgs VerticalCmd(TEXT("BR.DebugSwimVertical"), TEXT("BR.DebugSwimVertical -1|0|1|x"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetVertical));
	static FAutoConsoleCommandWithWorldAndArgs TeleportCmd(TEXT("BR.DebugTeleport"), TEXT("BR.DebugTeleport X Y Z"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Teleport));

	static void OceanDiag(const TArray<FString>& Args, UWorld* World)
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (!It->GetClass()->GetName().Contains(TEXT("Ocean")))
			{
				continue;
			}
			UE_LOG(LogTemp, Display, TEXT("[OceanDiag] actor %s class %s loc %s"), *It->GetName(), *It->GetClass()->GetName(), *It->GetActorLocation().ToString());
			TInlineComponentArray<UActorComponent*> Comps(*It);
			for (UActorComponent* C : Comps)
			{
				if (const UPostProcessComponent* PP = Cast<UPostProcessComponent>(C))
				{
					const USceneComponent* Parent = PP->GetAttachParent();
					UE_LOG(LogTemp, Display, TEXT("[OceanDiag]  PP %s enabled %d unbound %d weight %.2f prio %.1f parent %s bounds %s blendables %d"),
						*PP->GetName(), PP->bEnabled ? 1 : 0, PP->bUnbound ? 1 : 0, PP->BlendWeight, PP->Priority,
						Parent ? *Parent->GetName() : TEXT("none"), Parent ? *Parent->Bounds.GetBox().ToString() : TEXT(""),
						PP->Settings.WeightedBlendables.Array.Num());
					for (const FWeightedBlendable& B : PP->Settings.WeightedBlendables.Array)
					{
						UE_LOG(LogTemp, Display, TEXT("[OceanDiag]    blendable %s w %.2f"), B.Object ? *B.Object->GetPathName() : TEXT("null"), B.Weight);
					}
				}
				else if (C->GetClass()->GetName().Contains(TEXT("Underwater")))
				{
					FString Mode;
					if (const FProperty* Prop = C->GetClass()->FindPropertyByName(TEXT("UnderwaterMode")))
					{
						Prop->ExportTextItem_Direct(Mode, Prop->ContainerPtrToValuePtr<void>(C), nullptr, nullptr, PPF_None);
					}
					UE_LOG(LogTemp, Display, TEXT("[OceanDiag]  %s %s mode %s"), *C->GetClass()->GetName(), *C->GetName(), *Mode);
				}
			}
		}
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (PC->PlayerCameraManager)
			{
				UE_LOG(LogTemp, Display, TEXT("[OceanDiag] camera %s"), *PC->PlayerCameraManager->GetCameraLocation().ToString());
			}
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs OceanDiagCmd(TEXT("BR.OceanDiag"), TEXT("Logs the ocean underwater post process state"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&OceanDiag));
}
