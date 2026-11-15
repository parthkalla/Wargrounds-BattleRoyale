#include "Vehicles/BR_Aircraft.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Fx.h"
#include "NiagaraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystem.h"
#include "UObject/UnrealType.h"

static TAutoConsoleVariable<float> CVarBRJetNozzleX(TEXT("BR.JetNozzleX"), -900.f, TEXT("Jet exhaust offset in the body mesh frame"));
static TAutoConsoleVariable<float> CVarBRJetNozzleY(TEXT("BR.JetNozzleY"), 90.f, TEXT("Jet exhaust offset in the body mesh frame (mirrored)"));
static TAutoConsoleVariable<float> CVarBRJetNozzleZ(TEXT("BR.JetNozzleZ"), 200.f, TEXT("Jet exhaust offset in the body mesh frame"));
static TAutoConsoleVariable<float> CVarBRJetNozzleYaw(TEXT("BR.JetNozzleYaw"), 0.f, TEXT("Jet exhaust yaw in the body mesh frame"));
static TAutoConsoleVariable<float> CVarBRJetNozzlePitch(TEXT("BR.JetNozzlePitch"), 0.f, TEXT("Jet exhaust pitch in the body mesh frame"));
static TAutoConsoleVariable<float> CVarBRHeliDust(TEXT("BR.HeliDust"), 250.f, TEXT("Rotor speed fed to the helicopter ground-dust effect"));
static TAutoConsoleVariable<float> CVarBRRotorScale(TEXT("BR.RotorScale"), 720.f, TEXT("Helicopter main rotor speed in degrees per second at full throttle"));

FVector4 ABR_Aircraft::DebugInput(0.f, 0.f, 0.f, 0.f);
bool ABR_Aircraft::bDebugInput = false;

namespace BRAir
{
	const float WaterZ = -5508.87f;
	const TCHAR* Explosion = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Explosion/P_Explosion_Big_A.P_Explosion_Big_A");

	float Axis(const APlayerController* PC, const FKey& Plus, const FKey& Minus)
	{
		return (PC->IsInputKeyDown(Plus) ? 1.f : 0.f) - (PC->IsInputKeyDown(Minus) ? 1.f : 0.f);
	}

	float StepAngle(float Current, float Target, float MaxStep)
	{
		return Current + FMath::Clamp(FMath::FindDeltaAngleDegrees(Current, Target), -MaxStep, MaxStep);
	}
}

ABR_Aircraft::ABR_Aircraft()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	SetNetUpdateFrequency(30.f);
	MaxSeats = 1;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Box->SetBoxExtent(FVector(500.f, 150.f, 150.f));
	Box->SetCanEverAffectNavigation(false);
	RootComponent = Box;

	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Box);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(Box);
	Boom->TargetArmLength = 1600.f;
	Boom->SocketOffset = FVector(0.f, 0.f, 350.f);
	Boom->bUsePawnControlRotation = true;
	Boom->bInheritRoll = false;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 7.f;
	Boom->ProbeSize = 30.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
	Camera->FieldOfView = 90.f;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void ABR_Aircraft::Configure(bool bJet, const FString& Name, const TCHAR* MeshPath, const TCHAR* AnimPath, const FVector& BoxExtent)
{
	bIsJet = bJet;
	DisplayName = Name;
	Box->SetBoxExtent(BoxExtent);
	BoxHalfHeight = static_cast<float>(BoxExtent.Z);
	Body->SetRelativeLocation(FVector(0.f, 0.f, -BoxExtent.Z));
	if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, MeshPath))
	{
		Body->SetSkeletalMeshAsset(Mesh);
	}
	if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, AnimPath))
	{
		Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Body->SetAnimInstanceClass(AnimClass);
	}
}

void ABR_Aircraft::BeginPlay()
{
	Super::BeginPlay();
	FlightRotation = FRotator(0.f, GetActorRotation().Yaw, 0.f);
	SetActorRotation(FlightRotation);
	UpdateGround();
}

void ABR_Aircraft::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABR_Aircraft, Throttle, COND_SkipOwner);
}

ABR_Aircraft* ABR_Aircraft::FindEnterable(const APawn* Pawn)
{
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	if (!World || Pawn->GetAttachParentActor())
	{
		return nullptr;
	}
	ABR_Aircraft* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<ABR_Aircraft> It(World); It; ++It)
	{
		ABR_Aircraft* A = *It;
		if (A->Health <= 0.f || A->Occupants.Num() >= A->MaxSeats)
		{
			continue;
		}
		const float Reach = A->EnterRange + static_cast<float>(A->Box->GetScaledBoxExtent().X) * 0.5f;
		const float Dist = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), A->GetActorLocation()));
		if (Dist < Reach && Dist < BestDist)
		{
			Best = A;
			BestDist = Dist;
		}
	}
	return Best;
}

void ABR_Aircraft::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	UpdatePassengers();
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsLocalController())
	{
		TickPilot(Dt, PC);
	}
	else if (HasAuthority() && !GetController())
	{
		TickUnpiloted(Dt);
	}
	UpdateAnimation(Dt);
	UpdateFx(Dt);
}

void ABR_Aircraft::UpdateFx(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!BRFx::ShouldRender(World))
	{
		return;
	}
	const bool bAlive = !bExploded && Health > 0.f;
	if (!bIsJet)
	{
		FxTraceTimer -= DeltaSeconds;
		if (FxTraceTimer <= 0.f)
		{
			FxTraceTimer = 0.1f;
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BRHeliDust), false, this);
			const FVector Start = GetActorLocation();
			bDustOn = bAlive && Throttle > 0.4f && World->LineTraceSingleByChannel(Hit, Start, Start - FVector(0.f, 0.f, 2500.f), ECC_Visibility, Params);
			if (bDustOn)
			{
				DustLocation = Hit.ImpactPoint;
			}
		}
		BRFx::SetAtLocation(DustFx, BRFx::HeliDust, World, bDustOn, DustLocation);
		BRFx::SetFloat(DustFx, TEXT("PropSpeed"), Throttle * CVarBRHeliDust.GetValueOnGameThread());
	}
	else
	{
		const bool bJetOn = bAlive && (Throttle > 0.02f || IsPiloted());
		const FVector Nozzle(CVarBRJetNozzleX.GetValueOnGameThread(), CVarBRJetNozzleY.GetValueOnGameThread(), CVarBRJetNozzleZ.GetValueOnGameThread());
		const FRotator NozzleRot(CVarBRJetNozzlePitch.GetValueOnGameThread(), CVarBRJetNozzleYaw.GetValueOnGameThread(), 0.f);
		BRFx::SetAttached(ExhaustFx, BRFx::JetExhaust, Body, bJetOn, Nozzle);
		BRFx::SetAttached(ExhaustFxR, BRFx::JetExhaust, Body, bJetOn, FVector(Nozzle.X, -Nozzle.Y, Nozzle.Z));
		if (ExhaustFx)
		{
			ExhaustFx->SetRelativeLocationAndRotation(Nozzle, NozzleRot);
		}
		if (ExhaustFxR)
		{
			ExhaustFxR->SetRelativeLocationAndRotation(FVector(Nozzle.X, -Nozzle.Y, Nozzle.Z), NozzleRot);
		}
		const float Power = FMath::Lerp(0.35f, 1.f, FMath::Clamp(Throttle, 0.f, 1.f));
		for (UNiagaraComponent* Jet : { ExhaustFx.Get(), ExhaustFxR.Get() })
		{
			BRFx::SetFloat(Jet, TEXT("JetScale"), Power);
			BRFx::SetFloat(Jet, TEXT("JetRingsScale"), Power);
			BRFx::SetFloat(Jet, TEXT("RingOpacity"), Power);
		}
	}
	BRFx::SetAttached(SmokeFx, BRFx::JetDamaged, Body, bAlive && Health < MaxHealth * 0.35f);
}

void ABR_Aircraft::TickPilot(float DeltaSeconds, APlayerController* PC)
{
	if (PC->WasInputKeyJustPressed(EKeys::F))
	{
		if (HasAuthority())
		{
			ServerExitPilot_Implementation();
		}
		else
		{
			ServerExitPilot();
		}
		return;
	}

	float DX = 0.f;
	float DY = 0.f;
	PC->GetInputMouseDelta(DX, DY);
	PC->AddYawInput(DX);
	PC->AddPitchInput(-DY);

	FVector4 In;
	In.X = BRAir::Axis(PC, EKeys::W, EKeys::S);
	In.Y = BRAir::Axis(PC, EKeys::D, EKeys::A);
	In.Z = (PC->IsInputKeyDown(EKeys::SpaceBar) ? 1.f : 0.f) - ((PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)) ? 1.f : 0.f);
	In.W = BRAir::Axis(PC, EKeys::E, EKeys::Q);
	const bool bBoost = PC->IsInputKeyDown(EKeys::LeftShift);
	if (bDebugInput)
	{
		In = DebugInput;
	}

	if (bIsJet)
	{
		TickJet(DeltaSeconds, In, bBoost);
	}
	else
	{
		TickHelicopter(DeltaSeconds, In, bBoost);
	}
	Move(DeltaSeconds);

	if (!HasAuthority())
	{
		SyncTimer -= DeltaSeconds;
		if (SyncTimer <= 0.f)
		{
			SyncTimer = 1.f / 30.f;
			ServerSync(GetActorLocation(), GetActorRotation(), Velocity, Throttle);
		}
	}
}

void ABR_Aircraft::TickHelicopter(float DeltaSeconds, const FVector4& In, bool bBoost)
{
	Throttle = FMath::FInterpConstantTo(Throttle, 1.f, DeltaSeconds, 0.35f);
	const float Lift = FMath::Clamp((Throttle - 0.6f) / 0.4f, 0.f, 1.f);

	const float YawRate = In.Y * 65.f * Lift;
	SmoothedYawRate = FMath::FInterpTo(SmoothedYawRate, YawRate, DeltaSeconds, 4.f);
	FlightRotation.Yaw = FRotator::NormalizeAxis(FlightRotation.Yaw + SmoothedYawRate * DeltaSeconds);
	const FRotator YawOnly(0.f, FlightRotation.Yaw, 0.f);
	const FVector Forward = YawOnly.Vector();
	const FVector Right = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y);

	const float Speed = MaxSpeed * (bBoost ? 1.5f : 1.f);
	FVector Desired = (Forward * In.X * Speed + Right * In.W * Speed * 0.5f) * Lift;
	Desired.Z = In.Z * ClimbSpeed * Lift;
	if (bGrounded && Lift < 0.95f)
	{
		Desired = FVector::ZeroVector;
	}
	else if (!bGrounded)
	{
		Desired.Z -= (1.f - Lift) * 1200.f;
	}
	const FVector Horizontal = FMath::VInterpTo(FVector(Velocity.X, Velocity.Y, 0.f), FVector(Desired.X, Desired.Y, 0.f), DeltaSeconds, 1.4f);
	const float Vertical = FMath::FInterpTo(static_cast<float>(Velocity.Z), static_cast<float>(Desired.Z), DeltaSeconds, 2.5f);
	Velocity = FVector(Horizontal.X, Horizontal.Y, Vertical);
	if (bGrounded && Velocity.Z < 0.f)
	{
		Velocity.Z = 0.f;
	}

	const float LocalX = static_cast<float>(FVector::DotProduct(Velocity, Forward)) / MaxSpeed;
	const float LocalY = static_cast<float>(FVector::DotProduct(Velocity, Right)) / MaxSpeed;
	TiltPitch = FMath::FInterpTo(TiltPitch, bGrounded ? 0.f : FMath::Clamp(-LocalX * 16.f, -24.f, 14.f), DeltaSeconds, 3.f);
	Bank = FMath::FInterpTo(Bank, bGrounded ? 0.f : FMath::Clamp(LocalY * 20.f + SmoothedYawRate * 0.18f, -30.f, 30.f), DeltaSeconds, 3.f);
	FlightRotation.Pitch = TiltPitch;
	FlightRotation.Roll = Bank;
	SetActorRotation(FlightRotation);
}

void ABR_Aircraft::TickJet(float DeltaSeconds, const FVector4& In, bool bBoost)
{
	Throttle = FMath::Clamp(Throttle + In.X * 0.45f * DeltaSeconds, 0.f, 1.f);
	float Speed = GetSpeed();
	const float Target = Throttle * MaxSpeed * (bBoost ? 1.35f : 1.f);
	Speed = FMath::FInterpTo(Speed, Target, DeltaSeconds, Target > Speed ? 0.32f : (bGrounded ? 0.8f : 0.2f));

	const FRotator Ctrl = GetControlRotation();
	const float CtrlPitch = FRotator::NormalizeAxis(Ctrl.Pitch);
	const bool bCanFly = !bGrounded || Speed >= TakeoffSpeed;
	float YawStep = 0.f;
	if (!bCanFly)
	{
		YawStep = In.Y * 35.f * FMath::Clamp(Speed / 600.f, 0.25f, 1.f) * DeltaSeconds;
		FlightRotation.Yaw = FRotator::NormalizeAxis(FlightRotation.Yaw + YawStep);
		FlightRotation.Pitch = FMath::FInterpTo(FlightRotation.Pitch, 0.f, DeltaSeconds, 4.f);
		Bank = FMath::FInterpTo(Bank, 0.f, DeltaSeconds, 4.f);
	}
	else
	{
		const float Authority = FMath::Clamp(Speed / TakeoffSpeed, 0.3f, 1.f);
		float PitchTarget = FMath::Clamp(CtrlPitch, -70.f, 70.f);
		if (bGrounded)
		{
			PitchTarget = FMath::Max(PitchTarget, 0.f);
		}
		FlightRotation.Pitch = BRAir::StepAngle(FlightRotation.Pitch, PitchTarget, 45.f * Authority * DeltaSeconds);
		const float PrevYaw = FlightRotation.Yaw;
		FlightRotation.Yaw = FRotator::NormalizeAxis(BRAir::StepAngle(FlightRotation.Yaw, Ctrl.Yaw, 38.f * Authority * DeltaSeconds) + In.Y * 20.f * DeltaSeconds);
		YawStep = FMath::FindDeltaAngleDegrees(PrevYaw, FlightRotation.Yaw);
		const float YawDelta = FMath::FindDeltaAngleDegrees(FlightRotation.Yaw, Ctrl.Yaw);
		Bank = FMath::FInterpTo(Bank, bGrounded ? 0.f : FMath::Clamp(YawDelta * 1.6f + In.W * 45.f, -75.f, 75.f), DeltaSeconds, 2.5f);
	}
	SmoothedYawRate = FMath::FInterpTo(SmoothedYawRate, YawStep / FMath::Max(DeltaSeconds, 0.001f), DeltaSeconds, 5.f);
	FlightRotation.Roll = Bank;

	Velocity = FlightRotation.Vector() * Speed;
	if (!bGrounded && Speed < StallSpeed)
	{
		const float Stall = 1.f - Speed / StallSpeed;
		Velocity.Z -= Stall * 1800.f;
		FlightRotation.Pitch = FMath::FInterpTo(FlightRotation.Pitch, -35.f, DeltaSeconds, Stall);
	}
	if (bGrounded && !bCanFly)
	{
		Velocity.Z = 0.f;
	}
	SetActorRotation(FlightRotation);
}

void ABR_Aircraft::TickUnpiloted(float DeltaSeconds)
{
	Throttle = FMath::FInterpConstantTo(Throttle, 0.f, DeltaSeconds, 0.25f);
	if (bGrounded)
	{
		const FVector Horizontal = FMath::VInterpTo(FVector(Velocity.X, Velocity.Y, 0.f), FVector::ZeroVector, DeltaSeconds, 1.5f);
		Velocity = Horizontal;
		FlightRotation.Pitch = FMath::FInterpTo(FlightRotation.Pitch, 0.f, DeltaSeconds, 3.f);
		FlightRotation.Roll = FMath::FInterpTo(FlightRotation.Roll, 0.f, DeltaSeconds, 3.f);
	}
	else
	{
		Velocity.Z = FMath::Max(static_cast<float>(Velocity.Z) - 980.f * DeltaSeconds, -3500.f);
		Velocity.X *= 1.f - FMath::Min(DeltaSeconds * 0.3f, 1.f);
		Velocity.Y *= 1.f - FMath::Min(DeltaSeconds * 0.3f, 1.f);
	}
	Bank = FlightRotation.Roll;
	TiltPitch = FlightRotation.Pitch;
	SetActorRotation(FlightRotation);
	if (!Velocity.IsNearlyZero(1.f) || !bGrounded)
	{
		Move(DeltaSeconds);
	}
}

void ABR_Aircraft::Move(float DeltaSeconds)
{
	FVector Delta = Velocity * DeltaSeconds;
	if (GetActorLocation().Z + Delta.Z > CeilingZ)
	{
		Delta.Z = FMath::Min(Delta.Z, 0.0);
		Velocity.Z = FMath::Min(Velocity.Z, 0.0);
	}
	FHitResult Hit;
	AddActorWorldOffset(Delta, true, &Hit);
	if (Hit.bBlockingHit)
	{
		const float ImpactSpeed = static_cast<float>(-FVector::DotProduct(Velocity, Hit.ImpactNormal));
		HandleImpact(ImpactSpeed);
		if (bExploded)
		{
			return;
		}
		Velocity = FVector::VectorPlaneProject(Velocity, Hit.ImpactNormal) * 0.8f;
		AddActorWorldOffset(FVector::VectorPlaneProject(Delta * (1.f - Hit.Time), Hit.ImpactNormal), true);
	}
	UpdateGround();
	const bool bOverWater = GroundZ <= BRAir::WaterZ + 1.f;
	if (bOverWater && AltitudeAboveGround < 12.f && (bIsJet || Velocity.Z < -700.f || Velocity.Size2D() > 1500.f))
	{
		HandleImpact(5000.f);
		if (bExploded)
		{
			return;
		}
	}
	if (AltitudeAboveGround < 12.f && Velocity.Z <= 1.f)
	{
		bGrounded = true;
		FVector L = GetActorLocation();
		L.Z = GroundZ + BoxHalfHeight + 2.f;
		SetActorLocation(L, false);
		Velocity.Z = 0.f;
		AltitudeAboveGround = 0.f;
	}
	else
	{
		bGrounded = false;
	}
}

void ABR_Aircraft::HandleImpact(float ImpactSpeed)
{
	const float Limit = bIsJet ? 1500.f : 1000.f;
	if (ImpactSpeed < Limit)
	{
		return;
	}
	if (HasAuthority())
	{
		ServerImpact_Implementation(ImpactSpeed);
	}
	else
	{
		ServerImpact(ImpactSpeed);
	}
}

void ABR_Aircraft::ServerImpact_Implementation(float ImpactSpeed)
{
	const float Limit = bIsJet ? 1500.f : 1000.f;
	const float Damage = (ImpactSpeed - Limit) * (bIsJet ? 1.2f : 1.5f) + 150.f;
	if (Health - Damage <= 0.f && !bExploded)
	{
		bExploded = true;
		MulticastExplode(GetActorLocation());
	}
	ApplyVehicleDamage(Damage);
}

void ABR_Aircraft::MulticastExplode_Implementation(FVector_NetQuantize Location)
{
	if (UParticleSystem* FX = LoadObject<UParticleSystem>(nullptr, BRAir::Explosion))
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, FX, Location, FRotator::ZeroRotator, FVector(4.f));
	}
}

void ABR_Aircraft::LaunchAirborne(float Speed)
{
	bGrounded = false;
	FlightRotation = FRotator(0.f, GetActorRotation().Yaw, 0.f);
	Velocity = FlightRotation.Vector() * Speed;
	Throttle = bIsJet ? FMath::Clamp(Speed / MaxSpeed, 0.f, 1.f) : 1.f;
	GearAlpha = 1.f;
}

void ABR_Aircraft::UpdateGround()
{
	UWorld* World = GetWorld();
	const FVector L = GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRAircraftGround), false, this);
	for (const APawn* P : Occupants)
	{
		Params.AddIgnoredActor(P);
	}
	FHitResult Hit;
	GroundZ = BRAir::WaterZ;
	if (World && World->LineTraceSingleByChannel(Hit, L, L - FVector(0.f, 0.f, 200000.f), ECC_Visibility, Params))
	{
		GroundZ = FMath::Max(static_cast<float>(Hit.ImpactPoint.Z), BRAir::WaterZ);
	}
	AltitudeAboveGround = static_cast<float>(L.Z) - BoxHalfHeight - GroundZ;
}

void ABR_Aircraft::ServerSync_Implementation(FVector_NetQuantize10 Location, FRotator Rotation, FVector_NetQuantize10 InVelocity, float InThrottle)
{
	SetActorLocationAndRotation(Location, Rotation);
	FlightRotation = Rotation;
	Velocity = InVelocity;
	Throttle = InThrottle;
	UpdateGround();
	bGrounded = AltitudeAboveGround < 15.f;
}

void ABR_Aircraft::ServerExitPilot_Implementation()
{
	if (Occupants.Num() > 0)
	{
		ExitSeat(Occupants[0]);
	}
}

void ABR_Aircraft::UpdatePassengers()
{
	for (int32 i = SeatedLocally.Num() - 1; i >= 0; --i)
	{
		APawn* P = SeatedLocally[i].Get();
		if (!P || !Occupants.Contains(P))
		{
			if (P)
			{
				Box->IgnoreActorWhenMoving(P, false);
				P->SetActorEnableCollision(true);
			}
			SeatedLocally.RemoveAt(i);
		}
	}
	for (APawn* P : Occupants)
	{
		if (P && !SeatedLocally.Contains(P))
		{
			Box->IgnoreActorWhenMoving(P, true);
			P->SetActorEnableCollision(false);
			SeatedLocally.Add(P);
		}
	}
}

void ABR_Aircraft::OnPassengerEntered(APawn* Passenger)
{
	Passenger->SetActorHiddenInGame(true);
	Passenger->SetActorEnableCollision(false);
	if (ACharacter* C = Cast<ACharacter>(Passenger))
	{
		C->GetCharacterMovement()->DisableMovement();
	}
	if (AController* Ctrl = GetController())
	{
		Ctrl->SetControlRotation(FRotator(-10.f, GetActorRotation().Yaw, 0.f));
	}
	UpdatePassengers();
}

void ABR_Aircraft::OnPassengerExited(APawn* Passenger)
{
	Passenger->SetActorHiddenInGame(false);
	Passenger->SetActorEnableCollision(true);
	Box->IgnoreActorWhenMoving(Passenger, false);
	SeatedLocally.Remove(Passenger);
	if (AController* Ctrl = Passenger->GetController())
	{
		Ctrl->SetControlRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	}
	if (ACharacter* C = Cast<ACharacter>(Passenger))
	{
		C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		if (AltitudeAboveGround > 2000.f)
		{
			if (UBR_SkydiveComponent* Skydive = C->FindComponentByClass<UBR_SkydiveComponent>())
			{
				Skydive->BeginSkydive();
			}
		}
	}
}

FVector ABR_Aircraft::GetExitLocation(const APawn* Passenger) const
{
	const FVector Extent = Box->GetScaledBoxExtent();
	FVector L = GetActorLocation() + FRotator(0.f, GetActorRotation().Yaw, 0.f).RotateVector(FVector(0.f, -(Extent.Y + 140.f), 0.f));
	L.Z = bGrounded ? GroundZ + 110.f : GetActorLocation().Z - Extent.Z - 250.f;
	return L;
}

void ABR_Aircraft::SetAnimFloat(FName Name, float Value)
{
	UAnimInstance* Anim = Body ? Body->GetAnimInstance() : nullptr;
	if (!Anim)
	{
		return;
	}
	FProperty* Prop = Anim->GetClass()->FindPropertyByName(Name);
	if (FFloatProperty* F = CastField<FFloatProperty>(Prop))
	{
		F->SetPropertyValue_InContainer(Anim, Value);
	}
	else if (FDoubleProperty* D = CastField<FDoubleProperty>(Prop))
	{
		D->SetPropertyValue_InContainer(Anim, Value);
	}
}

void ABR_Aircraft::UpdateAnimation(float DeltaSeconds)
{
	if (!bIsJet)
	{
		const float Rotor = Throttle * CVarBRRotorScale.GetValueOnGameThread();
		SetAnimFloat(TEXT("MainRotorSpeed"), Rotor);
		SetAnimFloat(TEXT("TailRotorSpeed"), Rotor * 1.6f);
		return;
	}
	GearAlpha = FMath::FInterpConstantTo(GearAlpha, (!bGrounded && AltitudeAboveGround > 400.f) ? 1.f : 0.f, DeltaSeconds, 0.5f);
	SetAnimFloat(TEXT("FrontWheelRetract"), GearAlpha);
	SetAnimFloat(TEXT("RearWheelLRetract"), GearAlpha);
	SetAnimFloat(TEXT("RearWheelRRetract"), GearAlpha);
	const float Aileron = FMath::Clamp(Bank * 0.4f, -25.f, 25.f);
	SetAnimFloat(TEXT("AileronLAngle"), -Aileron);
	SetAnimFloat(TEXT("AileronRAngle"), Aileron);
	SetAnimFloat(TEXT("RudderAngle"), FMath::Clamp(SmoothedYawRate * 0.5f, -25.f, 25.f));
	SetAnimFloat(TEXT("FlapsLAngle"), bGrounded ? 20.f : 0.f);
	SetAnimFloat(TEXT("FlapsRAngle"), bGrounded ? 20.f : 0.f);
	SetAnimFloat(TEXT("ExhaustNozzles"), Throttle);
	SetAnimFloat(TEXT("Airbrake"), (Throttle < 0.05f && GetSpeed() > 800.f) ? 1.f : 0.f);
}

namespace BRAircraftDebug
{
	APawn* LocalPawn(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? PC->GetPawn() : nullptr;
	}

	void Spawn(const TArray<FString>& Args, UWorld* World)
	{
		APawn* Pawn = LocalPawn(World);
		if (!Pawn)
		{
			return;
		}
		const bool bJet = Args.Num() > 0 && Args[0].Equals(TEXT("jet"), ESearchCase::IgnoreCase);
		const float Dist = Args.Num() > 1 ? FCString::Atof(*Args[1]) : (bJet ? 2200.f : 1500.f);
		const FRotator Yaw(0.f, Pawn->GetActorRotation().Yaw, 0.f);
		const FVector Top = Pawn->GetActorLocation() + Yaw.Vector() * Dist + FVector(0.f, 0.f, 3000.f);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRAirSpawn), false, Pawn);
		const FVector Ground = World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.f, 0.f, 20000.f), ECC_Visibility, Params) ? Hit.ImpactPoint : Top;
		UClass* Class = LoadClass<ABR_Aircraft>(nullptr, bJet ? TEXT("/Script/BattleRoyaleFramework.BR_Vehicle_FighterJet") : TEXT("/Script/BattleRoyaleFramework.BR_Vehicle_Helicopter"));
		if (!Class)
		{
			return;
		}
		const ABR_Aircraft* CDO = Class->GetDefaultObject<ABR_Aircraft>();
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const float Height = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.f;
		const FRotator Facing = Height > 0.f ? Yaw : Yaw + FRotator(0.f, 90.f, 0.f);
		if (ABR_Aircraft* A = World->SpawnActor<ABR_Aircraft>(Class, FTransform(Facing, Ground + FVector(0.f, 0.f, CDO->Box->GetUnscaledBoxExtent().Z + 5.f + Height)), SP))
		{
			if (Height > 0.f)
			{
				A->LaunchAirborne(bJet ? 4000.f : 0.f);
			}
		}
	}

	void Enter(const TArray<FString>& Args, UWorld* World)
	{
		APawn* Pawn = LocalPawn(World);
		ABR_Aircraft* Best = nullptr;
		double BestDist = 20000.0;
		for (TActorIterator<ABR_Aircraft> It(World); Pawn && It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation());
			if (D < BestDist && It->Occupants.Num() == 0)
			{
				Best = *It;
				BestDist = D;
			}
		}
		if (Best)
		{
			Best->TryEnter(Pawn);
		}
	}

	void Exit(const TArray<FString>& Args, UWorld* World)
	{
		APawn* Pawn = LocalPawn(World);
		if (ABR_Aircraft* A = Cast<ABR_Aircraft>(Pawn))
		{
			if (A->Occupants.Num() > 0)
			{
				A->ExitSeat(A->Occupants[0]);
			}
		}
	}

	void Fly(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0 || Args[0] == TEXT("off"))
		{
			ABR_Aircraft::bDebugInput = false;
			return;
		}
		ABR_Aircraft::bDebugInput = true;
		ABR_Aircraft::DebugInput = FVector4(
			FCString::Atof(*Args[0]),
			Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f,
			Args.Num() > 2 ? FCString::Atof(*Args[2]) : 0.f,
			Args.Num() > 3 ? FCString::Atof(*Args[3]) : 0.f);
	}

	static FAutoConsoleCommandWithWorldAndArgs SpawnCmd(TEXT("BR.SpawnAir"), TEXT("BR.SpawnAir heli|jet [distance]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Spawn));
	static FAutoConsoleCommandWithWorldAndArgs EnterCmd(TEXT("BR.EnterAir"), TEXT("Board the nearest aircraft"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Enter));
	static FAutoConsoleCommandWithWorldAndArgs ExitCmd(TEXT("BR.ExitAir"), TEXT("Leave the piloted aircraft"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Exit));
	static FAutoConsoleCommandWithWorldAndArgs FlyCmd(TEXT("BR.DebugFly"), TEXT("BR.DebugFly fwd turn climb strafe | off"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Fly));
}
