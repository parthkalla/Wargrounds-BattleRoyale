#include "Vehicles/BR_Car.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

FVector2D ABR_Car::DebugInput = FVector2D::ZeroVector;
bool ABR_Car::bDebugInput = false;

namespace BRCarWater
{
	constexpr float DefaultWaterZ = -5508.87f;
	constexpr float SinkBlendTime = 3.f;
	/** Buoyancy left once flooded: below 1 g, so the car settles to the sea floor slowly. */
	constexpr float FloodedBuoyancy = 0.72f;

	TWeakObjectPtr<UWorld> CachedWorld;
	float CachedZ = DefaultWaterZ;

	float WaterZ(UWorld* World)
	{
		if (World && CachedWorld.Get() != World)
		{
			CachedWorld = World;
			CachedZ = DefaultWaterZ;
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				if (It->GetClass()->GetName().Contains(TEXT("OceanologyInfiniteOcean")))
				{
					CachedZ = static_cast<float>(It->GetActorLocation().Z);
					break;
				}
			}
		}
		return CachedZ;
	}
}

ABR_Car::ABR_Car(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> CarMesh(TEXT("/Game/ModularNeighborhood/Vehicles/Car/SKM_Car.SKM_Car"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> CarAnim(TEXT("/Game/ModularNeighborhood/Vehicles/Car/BP_Car_Anim.BP_Car_Anim_C"));
	static ConstructorHelpers::FClassFinder<UChaosVehicleWheel> FrontWheel(TEXT("/Game/ModularNeighborhood/Vehicles/Car/Blueprints/Car/Car_WheelsFront.Car_WheelsFront_C"));
	static ConstructorHelpers::FClassFinder<UChaosVehicleWheel> RearWheel(TEXT("/Game/ModularNeighborhood/Vehicles/Car/Blueprints/Car/Car_WheelsRear.Car_WheelsRear_C"));
	static ConstructorHelpers::FObjectFinder<USoundBase> EngineCue(TEXT("/Game/ModularNeighborhood/Audio/Cues/SC_Engine_01_Cue.SC_Engine_01_Cue"));

	USkeletalMeshComponent* Body = GetMesh();
	Body->BodyInstance.bSimulatePhysics = true;
	if (CarMesh.Succeeded())
	{
		Body->SetSkeletalMesh(CarMesh.Object);
	}
	if (CarAnim.Succeeded())
	{
		Body->SetAnimInstanceClass(CarAnim.Class);
	}

	UChaosWheeledVehicleMovementComponent* Move = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovement());
	Move->ChassisHeight = 144.f;
	Move->DragCoefficient = 0.31f;
	Move->Mass = 1500.f;
	Move->bEnableCenterOfMassOverride = true;
	Move->CenterOfMassOverride = FVector(0.f, 0.f, 40.f);
	Move->SetRequiresControllerForInputs(false);
	Move->WheelSetups.SetNum(4);
	const FName Bones[4] = { TEXT("Phys_Wheel_FL"), TEXT("Phys_Wheel_FR"), TEXT("Phys_Wheel_BL"), TEXT("Phys_Wheel_BR") };
	for (int32 i = 0; i < 4; ++i)
	{
		Move->WheelSetups[i].WheelClass = i < 2 ? FrontWheel.Class : RearWheel.Class;
		Move->WheelSetups[i].BoneName = Bones[i];
		Move->WheelSetups[i].AdditionalOffset = FVector::ZeroVector;
	}
	Move->EngineSetup.MaxTorque = 750.f;
	Move->EngineSetup.MaxRPM = 7000.f;
	Move->EngineSetup.EngineIdleRPM = 900.f;
	Move->EngineSetup.EngineBrakeEffect = 0.2f;
	FRichCurve* Torque = Move->EngineSetup.TorqueCurve.GetRichCurve();
	Torque->Reset();
	Torque->AddKey(0.f, 400.f);
	Torque->AddKey(1890.f, 500.f);
	Torque->AddKey(5730.f, 400.f);
	Torque->AddKey(7000.f, 300.f);
	Move->DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;
	Move->TransmissionSetup.bUseAutomaticGears = true;
	Move->TransmissionSetup.bUseAutoReverse = true;
	Move->bReverseAsBrake = true;

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(Body);
	Boom->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	Boom->TargetArmLength = 620.f;
	Boom->SocketOffset = FVector(0.f, 0.f, 90.f);
	Boom->bUsePawnControlRotation = true;
	Boom->bInheritRoll = false;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 12.f;
	Boom->bDoCollisionTest = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(92.f);

	EngineSound = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineSound"));
	EngineSound->SetupAttachment(Body);
	EngineSound->bAutoActivate = false;
	if (EngineCue.Succeeded())
	{
		EngineSound->SetSound(EngineCue.Object);
	}
}

void ABR_Car::BeginPlay()
{
	Super::BeginPlay();
	GetVehicleMovement()->SetHandbrakeInput(true);
}

void ABR_Car::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_Car, Driver);
	DOREPLIFETIME(ABR_Car, bInWater);
	DOREPLIFETIME(ABR_Car, bEngineDead);
	DOREPLIFETIME(ABR_Car, WaterEnterTime);
}

float ABR_Car::GetWaterZ() const
{
	return BRCarWater::WaterZ(GetWorld());
}

float ABR_Car::GetFloatTimeLeft() const
{
	const UWorld* World = GetWorld();
	if (!bInWater || !World)
	{
		return 0.f;
	}
	return FMath::Max(0.f, FloatTime - (World->GetTimeSeconds() - WaterEnterTime));
}

bool ABR_Car::IsViewUnderwater(const APlayerController* PC)
{
	const ABR_Car* Car = PC ? Cast<ABR_Car>(PC->GetPawn()) : nullptr;
	return Car && Car->bCameraUnderwater;
}

ABR_Car* ABR_Car::FindEnterable(const APawn* Pawn)
{
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	if (!World || Pawn->GetAttachParentActor())
	{
		return nullptr;
	}
	ABR_Car* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<ABR_Car> It(World); It; ++It)
	{
		ABR_Car* Car = *It;
		if (Car->Driver || Car->bInWater || World->GetTimeSeconds() - Car->LastSeatChangeTime < 0.5)
		{
			continue;
		}
		const float Dist = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Car->GetActorLocation()));
		if (Dist < Car->EnterRange && Dist < BestDist)
		{
			Best = Car;
			BestDist = Dist;
		}
	}
	return Best;
}

float ABR_Car::GetSpeedKmh() const
{
	return FMath::Abs(GetVehicleMovement()->GetForwardSpeed()) * 0.036f;
}

int32 ABR_Car::GetGear() const
{
	return GetVehicleMovement()->GetCurrentGear();
}

void ABR_Car::Enter(APawn* Pawn)
{
	AController* C = Pawn ? Pawn->GetController() : nullptr;
	if (!HasAuthority() || !C || Driver || Pawn->GetAttachParentActor())
	{
		return;
	}
	Driver = Pawn;
	LastSeatChangeTime = GetWorld()->GetTimeSeconds();
	Pawn->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Pawn->SetActorRelativeLocation(FVector(-20.f, -40.f, 60.f));
	UpdateDriverState();
	C->Possess(this);
	C->SetControlRotation(FRotator(-12.f, GetActorRotation().Yaw, 0.f));
	UChaosVehicleMovementComponent* Move = GetVehicleMovement();
	Move->SetParked(false);
	Move->SetHandbrakeInput(false);
	Move->SetSleeping(false);
	LookIdleTime = 10.f;
	FlippedTime = 0.f;
}

void ABR_Car::Exit()
{
	APawn* P = Driver;
	if (!HasAuthority() || !P)
	{
		return;
	}
	AController* C = GetController();
	const FVector Spot = FindExitLocation();
	const float Yaw = GetActorRotation().Yaw;
	Driver = nullptr;
	LastSeatChangeTime = GetWorld()->GetTimeSeconds();
	P->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	UpdateDriverState();
	P->TeleportTo(Spot, FRotator(0.f, Yaw, 0.f));
	if (C)
	{
		C->Possess(P);
		C->SetControlRotation(FRotator(0.f, Yaw, 0.f));
	}
	UChaosVehicleMovementComponent* Move = GetVehicleMovement();
	Move->SetThrottleInput(0.f);
	Move->SetBrakeInput(0.f);
	Move->SetSteeringInput(0.f);
	Move->SetHandbrakeInput(true);
}

void ABR_Car::ServerExit_Implementation()
{
	Exit();
}

FVector ABR_Car::FindExitLocation() const
{
	UWorld* World = GetWorld();
	const FRotator Yaw(0.f, GetActorRotation().Yaw, 0.f);
	const FVector Offsets[] = { FVector(0.f, -210.f, 0.f), FVector(0.f, 210.f, 0.f), FVector(-340.f, 0.f, 0.f), FVector(340.f, 0.f, 0.f) };
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRCarExit), false, this);
	if (Driver)
	{
		Params.AddIgnoredActor(Driver);
	}
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(40.f, 90.f);
	if (bInWater)
	{
		// No ground to find out here: drop the player beside the car and let swimming take over.
		for (const FVector& Offset : Offsets)
		{
			const FVector P = GetActorLocation() + Yaw.RotateVector(Offset) + FVector(0.f, 0.f, 60.f);
			if (!World->OverlapBlockingTestByChannel(P, FQuat::Identity, ECC_Pawn, Capsule, Params))
			{
				return P;
			}
		}
		return GetActorLocation() + FVector(0.f, 0.f, 220.f);
	}
	for (const FVector& Offset : Offsets)
	{
		const FVector P = GetActorLocation() + Yaw.RotateVector(Offset);
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, P + FVector(0.f, 0.f, 250.f), P - FVector(0.f, 0.f, 500.f), ECC_Visibility, Params))
		{
			continue;
		}
		const FVector Stand = Hit.ImpactPoint + FVector(0.f, 0.f, 96.f);
		if (!World->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, Capsule, Params))
		{
			return Stand;
		}
	}
	return GetActorLocation() + FVector(0.f, 0.f, 260.f);
}

void ABR_Car::UpdateDriverState()
{
	APawn* Seated = SeatedLocally.Get();
	if (Seated && Seated != Driver)
	{
		Seated->SetActorHiddenInGame(false);
		Seated->SetActorEnableCollision(true);
		GetMesh()->IgnoreActorWhenMoving(Seated, false);
		if (ACharacter* C = Cast<ACharacter>(Seated))
		{
			C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		}
		SeatedLocally.Reset();
	}
	if (Driver && SeatedLocally.Get() != Driver)
	{
		Driver->SetActorHiddenInGame(true);
		Driver->SetActorEnableCollision(false);
		GetMesh()->IgnoreActorWhenMoving(Driver, true);
		if (ACharacter* C = Cast<ACharacter>(Driver))
		{
			C->GetCharacterMovement()->DisableMovement();
		}
		SeatedLocally = Driver;
	}
}

void ABR_Car::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	UpdateDriverState();
	UChaosVehicleMovementComponent* Move = GetVehicleMovement();

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && PC->IsLocalController())
	{
		TickDriver(Dt, PC);
		UpdateUnderwaterView(PC);
	}
	else if (bCameraUnderwater || (UnderwaterPP && UnderwaterPP->bEnabled))
	{
		bCameraUnderwater = false;
		if (UnderwaterPP)
		{
			UnderwaterPP->bEnabled = false;
		}
	}
	TickWater(Dt);

	if (HasAuthority())
	{
		const bool bFlipped = GetActorUpVector().Z < 0.35f && GetVelocity().Size() < 250.f;
		FlippedTime = (Driver && bFlipped) ? FlippedTime + Dt : 0.f;
		if (FlippedTime > 2.5f)
		{
			FlippedTime = 0.f;
			SetActorLocationAndRotation(GetActorLocation() + FVector(0.f, 0.f, 160.f), FRotator(0.f, GetActorRotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
			GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
	}

	if (EngineSound && EngineSound->Sound)
	{
		if (Driver && !bEngineDead && !EngineSound->IsPlaying())
		{
			EngineSound->Play();
		}
		else if (EngineSound->IsPlaying() && (bEngineDead || (!Driver && GetSpeedKmh() < 3.f)))
		{
			EngineSound->FadeOut(bEngineDead ? 0.3f : 0.6f, 0.f);
		}
		if (const UChaosWheeledVehicleMovementComponent* Wheeled = Cast<UChaosWheeledVehicleMovementComponent>(Move))
		{
			const float Rpm = Wheeled->GetEngineRotationSpeed();
			const float Frac = FMath::Clamp(Rpm / FMath::Max(1.f, Wheeled->GetEngineMaxRotationSpeed()), 0.f, 1.f);
			EngineSound->SetFloatParameter(TEXT("RPM"), Rpm);
			EngineSound->SetPitchMultiplier(FMath::Lerp(0.75f, 1.9f, Frac));
			EngineSound->SetVolumeMultiplier(Driver ? 0.8f : 0.4f);
		}
	}
}

void ABR_Car::TickWater(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	USkeletalMeshComponent* Body = GetMesh();
	if (!World || !Body || !Body->IsSimulatingPhysics())
	{
		return;
	}
	const float WaterZ = GetWaterZ();
	const FBoxSphereBounds& B = Body->Bounds;
	const float Bottom = static_cast<float>(B.Origin.Z - B.BoxExtent.Z);
	const float Height = FMath::Max(60.f, static_cast<float>(B.BoxExtent.Z) * 2.f);
	const float Depth = WaterZ - Bottom;

	// Beach shallows only wet the tyres; the engine floods once water is over the door sills.
	if (HasAuthority() && !bInWater && Depth > 75.f)
	{
		bInWater = true;
		bEngineDead = true;
		WaterEnterTime = World->GetTimeSeconds();
		UChaosVehicleMovementComponent* Move = GetVehicleMovement();
		Move->SetThrottleInput(0.f);
		Move->SetSteeringInput(0.f);
		Move->SetParked(false);
		Move->SetSleeping(false);
	}
	if (!bInWater || Depth <= 0.f)
	{
		return;
	}

	const float Since = World->GetTimeSeconds() - WaterEnterTime;
	const float Flood = FMath::Clamp((Since - FloatTime) / BRCarWater::SinkBlendTime, 0.f, 1.f);
	if (!HasAuthority())
	{
		return;
	}

	// Afloat it rides with a bit under half its height in the water; flooding bleeds lift away until it sinks.
	const float FloatDepth = Height * 0.45f;
	const float Submerged = FMath::Clamp(Depth / FloatDepth, 0.f, 2.5f);
	const float Lift = FMath::Lerp(Submerged, FMath::Min(Submerged, 1.f) * BRCarWater::FloodedBuoyancy, Flood);
	const FVector V = Body->GetPhysicsLinearVelocity();
	const float VerticalDrag = FMath::Lerp(2.5f, 1.8f, Flood);
	FVector Accel(-V.X * 1.2f, -V.Y * 1.2f, 980.f * Lift - V.Z * VerticalDrag);
	Body->AddForce(Accel, NAME_None, true);

	// Water keeps it upright-ish and kills spin, so it bobs rather than tumbling.
	const FVector Ang = Body->GetPhysicsAngularVelocityInDegrees();
	Body->SetPhysicsAngularVelocityInDegrees(Ang * FMath::Max(0.f, 1.f - 2.5f * DeltaSeconds));
	const FVector Up = GetActorUpVector();
	const FVector Righting = FVector::CrossProduct(Up, FVector::UpVector) * 6.f * (1.f - Flood * 0.7f);
	Body->AddTorqueInRadians(Righting, NAME_None, true);
}

void ABR_Car::UpdateUnderwaterView(APlayerController* PC)
{
	const float CameraZ = PC->PlayerCameraManager ? static_cast<float>(PC->PlayerCameraManager->GetCameraLocation().Z) : TNumericLimits<float>::Max();
	bCameraUnderwater = CameraZ < GetWaterZ() - 2.f;
	if (bCameraUnderwater && !UnderwaterPP)
	{
		UnderwaterPP = NewObject<UPostProcessComponent>(this, TEXT("BR_CarUnderwaterPP"));
		UnderwaterPP->bUnbound = true;
		UnderwaterPP->Priority = 200.f;
		UnderwaterPP->RegisterComponent();
		FPostProcessSettings& S = UnderwaterPP->Settings;
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(0.8f, 0.9f, 1.f, 1.f);
		S.bOverride_ColorGain = true;
		S.ColorGain = FVector4(0.55f, 0.8f, 0.95f, 1.f);
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(0.85f, 0.85f, 0.85f, 1.f);
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.9f;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 1.4f;
		S.bOverride_DepthOfFieldFocalDistance = true;
		S.DepthOfFieldFocalDistance = 500.f;
		S.bOverride_DepthOfFieldFstop = true;
		S.DepthOfFieldFstop = 2.f;
		S.bOverride_DepthOfFieldSensorWidth = true;
		S.DepthOfFieldSensorWidth = 60.f;
		if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/BR_FX/M_BR_Underwater.M_BR_Underwater")))
		{
			S.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mat));
		}
	}
	if (UnderwaterPP)
	{
		UnderwaterPP->bEnabled = bCameraUnderwater;
	}
}

void ABR_Car::TickDriver(float DeltaSeconds, APlayerController* PC)
{
	if (PC->WasInputKeyJustPressed(EKeys::F) && GetWorld()->GetTimeSeconds() - LastSeatChangeTime > 0.4)
	{
		if (HasAuthority())
		{
			Exit();
		}
		else
		{
			ServerExit();
		}
		return;
	}

	float DX = 0.f;
	float DY = 0.f;
	PC->GetInputMouseDelta(DX, DY);
	PC->AddYawInput(DX);
	PC->AddPitchInput(-DY);
	LookIdleTime = (FMath::Abs(DX) + FMath::Abs(DY) > 0.01f) ? 0.f : LookIdleTime + DeltaSeconds;

	auto Key = [PC](const FKey& A, const FKey& B) { return (PC->IsInputKeyDown(A) || PC->IsInputKeyDown(B)) ? 1.f : 0.f; };
	float Throttle = Key(EKeys::W, EKeys::Up);
	float Brake = Key(EKeys::S, EKeys::Down);
	float Steer = Key(EKeys::D, EKeys::Right) - Key(EKeys::A, EKeys::Left);
	const bool bHandbrake = PC->IsInputKeyDown(EKeys::SpaceBar);
	if (bDebugInput)
	{
		Throttle = FMath::Max(DebugInput.X, 0.f);
		Brake = FMath::Max(-DebugInput.X, 0.f);
		Steer = DebugInput.Y;
	}
	if (bEngineDead)
	{
		Throttle = 0.f;
		Brake = 0.f;
		Steer = 0.f;
	}
	UChaosVehicleMovementComponent* Move = GetVehicleMovement();
	Move->SetThrottleInput(Throttle);
	Move->SetBrakeInput(Brake);
	Move->SetSteeringInput(Steer);
	Move->SetHandbrakeInput(bHandbrake);

	const float Forward = Move->GetForwardSpeed();
	if (LookIdleTime > 1.2f && Forward > 300.f)
	{
		FRotator Ctrl = PC->GetControlRotation();
		const FRotator Target(-12.f, GetActorRotation().Yaw, 0.f);
		Ctrl = FMath::RInterpTo(Ctrl, Target, DeltaSeconds, 2.5f);
		Ctrl.Roll = 0.f;
		PC->SetControlRotation(Ctrl);
	}
}

namespace BRCarDebug
{
	void Spawn(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			return;
		}
		const float Dist = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 700.f;
		const FRotator Yaw(0.f, Pawn->GetActorRotation().Yaw, 0.f);
		const FVector Top = Pawn->GetActorLocation() + Yaw.Vector() * Dist + FVector(0.f, 0.f, 2000.f);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRCarSpawn), false, Pawn);
		if (!World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.f, 0.f, 10000.f), ECC_Visibility, Params))
		{
			return;
		}
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const float YawOffset = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 90.f;
		World->SpawnActor<ABR_Car>(ABR_Car::StaticClass(), FTransform(Yaw + FRotator(0.f, YawOffset, 0.f), Hit.ImpactPoint + FVector(0.f, 0.f, 40.f)), SP);
	}

	void Enter(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		ABR_Car* Best = nullptr;
		double BestDist = 20000.0;
		for (TActorIterator<ABR_Car> It(World); Pawn && It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Pawn->GetActorLocation());
			if (D < BestDist && !It->GetDriver())
			{
				Best = *It;
				BestDist = D;
			}
		}
		if (Best)
		{
			Best->Enter(Pawn);
		}
	}

	void Exit(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (ABR_Car* Car = PC ? Cast<ABR_Car>(PC->GetPawn()) : nullptr)
		{
			Car->Exit();
		}
	}

	void Drive(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0 || Args[0] == TEXT("off"))
		{
			ABR_Car::bDebugInput = false;
			return;
		}
		ABR_Car::bDebugInput = true;
		ABR_Car::DebugInput = FVector2D(FCString::Atof(*Args[0]), Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f);
	}

	static FAutoConsoleCommandWithWorldAndArgs SpawnCmd(TEXT("BR.SpawnCar"), TEXT("BR.SpawnCar [distance]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Spawn));
	static FAutoConsoleCommandWithWorldAndArgs EnterCmd(TEXT("BR.EnterCar"), TEXT("Get into the nearest car"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Enter));
	static FAutoConsoleCommandWithWorldAndArgs ExitCmd(TEXT("BR.ExitCar"), TEXT("Leave the driven car"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Exit));
	static FAutoConsoleCommandWithWorldAndArgs DriveCmd(TEXT("BR.DebugDrive"), TEXT("BR.DebugDrive throttle steer | off"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Drive));
}
