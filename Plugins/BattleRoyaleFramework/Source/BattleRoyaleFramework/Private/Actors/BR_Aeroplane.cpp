#include "Actors/BR_Aeroplane.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Game/BR_PlayerState.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

#include "Net/UnrealNetwork.h"

#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ABR_Aeroplane::ABR_Aeroplane()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	// Position is simulated from the replicated route + server time on every machine.
	SetReplicateMovement(false);
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	PlaneMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("PlaneMesh"));
	PlaneMesh->SetupAttachment(Root);
	PlaneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaneMesh->SetRelativeScale3D(FVector(1.2f));
	PlaneMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	// IL78 is modelled nose along +X.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> PlaneFinder(TEXT("/Game/VigilanteContent/Vehicles/East_AirTanker_IL78/SK_East_AirTanker_IL78.SK_East_AirTanker_IL78"));
	if (PlaneFinder.Succeeded())
	{
		PlaneMesh->SetSkeletalMesh(PlaneFinder.Object);
	}
	static ConstructorHelpers::FClassFinder<UAnimInstance> PlaneAnimFinder(TEXT("/Game/VigilanteContent/Vehicles/East_AirTanker_IL78/ABP_East_AirTanker_IL78"));
	if (PlaneAnimFinder.Succeeded())
	{
		PlaneMesh->SetAnimInstanceClass(PlaneAnimFinder.Class);
	}

	ProjectPlaneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectPlaneMesh"));
	ProjectPlaneMesh->SetupAttachment(Root);
	ProjectPlaneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectPlaneMesh->SetRelativeScale3D(FVector(1.2f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ProjectPlaneFinder(TEXT("/Game/Assets/Vehicle/Meshes/Aircraft/M_Aircraft_130.M_Aircraft_130"));
	if (ProjectPlaneFinder.Succeeded())
	{
		ProjectPlaneMesh->SetStaticMesh(ProjectPlaneFinder.Object);
		// Only the project aircraft is allowed to render; the optional tanker is
		// intentionally disabled even if its legacy plugin asset exists.
		ProjectPlaneMesh->SetVisibility(true);
		PlaneMesh->SetVisibility(false);
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(Root);
	CameraBoom->TargetArmLength = 6000.0f;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 600.f));
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.0f;

	PlaneCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PlaneCamera"));
	PlaneCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
}

float ABR_Aeroplane::GetServerTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}
	if (const AGameStateBase* GS = World->GetGameState())
	{
		return static_cast<float>(GS->GetServerWorldTimeSeconds());
	}
	return World->GetTimeSeconds();
}

void ABR_Aeroplane::ApplyFlightPose(USkeletalMeshComponent* Mesh)
{
	UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
	if (!Anim)
	{
		return;
	}
	auto Set = [Anim](const TCHAR* Name, double Value)
	{
		FProperty* Prop = Anim->GetClass()->FindPropertyByName(FName(Name));
		if (!Prop)
		{
			return;
		}
		void* Ptr = Prop->ContainerPtrToValuePtr<void>(Anim);
		if (FBoolProperty* B = CastField<FBoolProperty>(Prop))
		{
			B->SetPropertyValue(Ptr, Value > 0.5);
		}
		else if (FFloatProperty* F = CastField<FFloatProperty>(Prop))
		{
			F->SetPropertyValue(Ptr, static_cast<float>(Value));
		}
		else if (FDoubleProperty* D = CastField<FDoubleProperty>(Prop))
		{
			D->SetPropertyValue(Ptr, Value);
		}
	};
	Set(TEXT("FrontWheelRetract"), 1.0);
	Set(TEXT("RearWheelLRetract"), 1.0);
	Set(TEXT("RearWheelRRetract"), 1.0);
	Set(TEXT("TurbinesSpeed"), 20.0);
}

float ABR_Aeroplane::GetFlightDuration() const
{
	return FVector::Distance(FlightStart, FlightEnd) / FMath::Max(1.0f, FlightSpeed);
}

FVector ABR_Aeroplane::GetLocationAtServerTime(float ServerTime) const
{
	const float Duration = GetFlightDuration();
	const float Alpha = Duration > KINDA_SMALL_NUMBER ? FMath::Clamp((ServerTime - FlightStartServerTime) / Duration, 0.0f, 1.0f) : 1.0f;
	return FMath::Lerp(FlightStart, FlightEnd, Alpha);
}

void ABR_Aeroplane::StartFlight(const FVector& InStart, const FVector& InEnd)
{
	if (!HasAuthority())
	{
		return;
	}

	FlightStart = InStart;
	FlightEnd = InEnd;
	FlightProgress = 0.0f;
	FlightStartServerTime = GetServerTime();
	SetActorLocationAndRotation(FlightStart, (FlightEnd - FlightStart).Rotation());

	if (UWorld* World = GetWorld())
	{
		const float JumpTime = FMath::Max(1.0f, GetFlightDuration() - ForceJumpBeforeEnd);
		World->GetTimerManager().SetTimer(ForceJumpHandle, this, &ABR_Aeroplane::ForceJumpAll, JumpTime, false);
	}
}

void ABR_Aeroplane::SeatPlayer(APawn* PlayerPawn)
{
	if (!HasAuthority() || !PlayerPawn)
	{
		return;
	}

	SeatedPlayers.AddUnique(PlayerPawn);
	UBR_SkydiveComponent::FindOrAdd(PlayerPawn);
	if (ACharacter* Character = Cast<ACharacter>(PlayerPawn))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->StopMovementImmediately();
			Move->DisableMovement();
		}
	}
	PlayerPawn->SetActorEnableCollision(false);
	PlayerPawn->SetActorHiddenInGame(true);
	PlayerPawn->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	// Pawn cameras that ignore the view target (e.g. ALS camera manager) still frame the plane from behind.
	PlayerPawn->SetActorRelativeLocation(SeatOffset);

	if (APlayerController* PC = Cast<APlayerController>(PlayerPawn->GetController()))
	{
		PC->SetViewTargetWithBlend(this, 1.0f);
	}
}

void ABR_Aeroplane::ForceJumpAll()
{
	if (!HasAuthority())
	{
		return;
	}

	TArray<TObjectPtr<APawn>> Copy = SeatedPlayers;
	for (APawn* Pawn : Copy)
	{
		JumpPlayerInternal(Pawn);
	}
}

void ABR_Aeroplane::RequestJump(APawn* PlayerPawn)
{
	if (HasAuthority())
	{
		JumpPlayerInternal(PlayerPawn);

		// A teammate who armed FOLLOW LEADER in the plane leaves on the same
		// server tick. This keeps the action authoritative and works for both
		// listen-server and dedicated-server matches.
		const ABR_PlayerState* LeaderState = PlayerPawn && PlayerPawn->GetController()
			? Cast<ABR_PlayerState>(PlayerPawn->GetController()->PlayerState) : nullptr;
		if (LeaderState && LeaderState->TeamId != INDEX_NONE)
		{
			TArray<TObjectPtr<APawn>> FollowCopy = SeatedPlayers;
			for (APawn* Teammate : FollowCopy)
			{
				const ABR_PlayerState* TeammateState = Teammate && Teammate->GetController()
					? Cast<ABR_PlayerState>(Teammate->GetController()->PlayerState) : nullptr;
				UBR_SkydiveComponent* Skydive = Teammate ? Teammate->FindComponentByClass<UBR_SkydiveComponent>() : nullptr;
				if (TeammateState && TeammateState->TeamId == LeaderState->TeamId && Skydive && Skydive->IsFollowingLeader())
				{
					JumpPlayerInternal(Teammate);
				}
			}
		}
	}
}

void ABR_Aeroplane::JumpPlayerInternal(APawn* PlayerPawn)
{
	if (!HasAuthority() || !PlayerPawn || !SeatedPlayers.Contains(PlayerPawn))
	{
		return;
	}

	SeatedPlayers.Remove(PlayerPawn);
	PlayerPawn->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	const FVector Dir = (FlightEnd - FlightStart).GetSafeNormal2D();
	// Out of the rear ramp.
	const FVector DropLoc = GetActorLocation() - FVector(0.f, 0.f, JumpDropOffset) - Dir * 3200.0f;
	PlayerPawn->SetActorLocationAndRotation(DropLoc, FRotator(0.f, Dir.Rotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	PlayerPawn->SetActorHiddenInGame(false);
	PlayerPawn->SetActorEnableCollision(true);

	if (ACharacter* Character = Cast<ACharacter>(PlayerPawn))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->SetMovementMode(MOVE_Falling);
			Move->Velocity = Dir * 1500.0f;
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(PlayerPawn->GetController()))
	{
		PC->SetViewTargetWithBlend(PlayerPawn, 0.5f);
	}

	if (UBR_SkydiveComponent* Skydive = PlayerPawn->FindComponentByClass<UBR_SkydiveComponent>())
	{
		Skydive->BeginSkydive();
	}
}

void ABR_Aeroplane::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Now = GetServerTime();
	const float Duration = GetFlightDuration();
	FlightProgress = Duration > KINDA_SMALL_NUMBER ? FMath::Clamp((Now - FlightStartServerTime) / Duration, 0.0f, 1.0f) : 1.0f;
	SetActorLocationAndRotation(GetLocationAtServerTime(Now), (FlightEnd - FlightStart).Rotation());
	ApplyFlightPose(PlaneMesh);


	// Local orbit camera driven by the viewer's control rotation.
	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && PC->IsLocalController() && PC->GetViewTarget() == this)
			{
				FRotator Rot = PC->GetControlRotation();
				Rot.Pitch = FMath::ClampAngle(Rot.Pitch, -70.0f, 10.0f);
				CameraBoom->SetWorldRotation(Rot);
				break;
			}
		}
	}

	// Keep seated pawns frozen on clients too.
	for (APawn* Pawn : SeatedPlayers)
	{
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			UCharacterMovementComponent* Move = Character->GetCharacterMovement();
			if (Move && Move->MovementMode != MOVE_None)
			{
				Move->DisableMovement();
			}
		}
	}
}

void ABR_Aeroplane::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_Aeroplane, FlightProgress);
	DOREPLIFETIME(ABR_Aeroplane, FlightStart);
	DOREPLIFETIME(ABR_Aeroplane, FlightEnd);
	DOREPLIFETIME(ABR_Aeroplane, FlightStartServerTime);
	DOREPLIFETIME(ABR_Aeroplane, SeatedPlayers);
}
