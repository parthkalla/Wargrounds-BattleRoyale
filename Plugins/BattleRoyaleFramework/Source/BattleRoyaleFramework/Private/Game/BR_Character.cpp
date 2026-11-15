#include "Game/BR_Character.h"

#include "Actors/BR_Aeroplane.h"
#include "Actors/BR_LootPickup.h"
#include "Animations/BR_LocomotionAnimInstance.h"
#include "Animations/BR_RetargetAnimInstance.h"
#include "HAL/IConsoleManager.h"
#include "Retargeter/IKRetargeter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/Combat/BR_AmmoComponent.h"
#include "Components/Combat/BR_FireComponent.h"
#include "Components/Combat/BR_WeaponComponent.h"
#include "Components/Player/BR_AnimationComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_InventoryComponent.h"
#include "Components/Player/BR_PowerComponent.h"
#include "Components/Player/BR_SkillComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Components/Player/BR_TraversalComponent.h"
#include "Components/Player/BR_SpectatorComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Game/BR_GameMode.h"
#include "Game/BR_Skins.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerController.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/BR_ArsenalComponent.h"
#include "Items/BR_BackpackComponent.h"
#include "Weapons/BR_ThrowableComponent.h"

ABR_Character::ABR_Character(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 500.f, 0.f);
	// Keep the normal jump compact and grounded (roughly 1 metre at default
	// gravity). Traversal has its own mantle/vault height and is unaffected.
	Move->JumpZVelocity = 450.f;
	Move->AirControl = 0.35f;
	Move->MaxWalkSpeed = RunSpeed;
	Move->MinAnalogWalkSpeed = 20.f;
	Move->BrakingDecelerationWalking = 1400.f;
	Move->bUseSeparateBrakingFriction = true;
	Move->BrakingFriction = 0.f;
	Move->MaxAcceleration = 1800.f;
	Move->NavAgentProps.bCanCrouch = true;
	Move->SetCrouchedHalfHeight(60.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	DamageReceiverComponent = CreateDefaultSubobject<UBR_DamageReceiverComponent>(TEXT("DamageReceiverComponent"));
	WeaponComponent = CreateDefaultSubobject<UBR_WeaponComponent>(TEXT("WeaponComponent"));
	AmmoComponent = CreateDefaultSubobject<UBR_AmmoComponent>(TEXT("AmmoComponent"));
	FireComponent = CreateDefaultSubobject<UBR_FireComponent>(TEXT("FireComponent"));
	InventoryComponent = CreateDefaultSubobject<UBR_InventoryComponent>(TEXT("InventoryComponent"));
	SkydiveComponent = CreateDefaultSubobject<UBR_SkydiveComponent>(TEXT("SkydiveComponent"));
	SwimComponent = CreateDefaultSubobject<UBR_SwimComponent>(TEXT("SwimComponent"));
	VaultComponent = CreateDefaultSubobject<UBR_TraversalComponent>(TEXT("VaultComponent"));
	ArsenalComponent = CreateDefaultSubobject<UBR_ArsenalComponent>(TEXT("ArsenalComponent"));
	BackpackComponent = CreateDefaultSubobject<UBR_BackpackComponent>(TEXT("BackpackComponent"));
	ThrowableComponent = CreateDefaultSubobject<UBR_ThrowableComponent>(TEXT("ThrowableComponent"));
	SpectatorComponent = CreateDefaultSubobject<UBR_SpectatorComponent>(TEXT("SpectatorComponent"));
	PowerComponent = CreateDefaultSubobject<UBR_PowerComponent>(TEXT("PowerComponent"));
	SkillComponent = CreateDefaultSubobject<UBR_SkillComponent>(TEXT("SkillComponent"));
	AnimationComponent = CreateDefaultSubobject<UBR_AnimationComponent>(TEXT("AnimationComponent"));

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCFinder(TEXT("/Game/Input/IMC_Sandbox.IMC_Sandbox"));
	if (IMCFinder.Succeeded())
	{
		DefaultMappingContext = IMCFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveFinder(TEXT("/Game/Input/IA_Move.IA_Move"));
	if (MoveFinder.Succeeded()) { MoveAction = MoveFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> LookFinder(TEXT("/Game/Input/IA_Look.IA_Look"));
	if (LookFinder.Succeeded()) { LookAction = LookFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> JumpFinder(TEXT("/Game/Input/IA_Jump.IA_Jump"));
	if (JumpFinder.Succeeded()) { JumpAction = JumpFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> CrouchFinder(TEXT("/Game/Input/IA_Crouch.IA_Crouch"));
	if (CrouchFinder.Succeeded()) { CrouchAction = CrouchFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> SprintFinder(TEXT("/Game/Input/IA_Sprint.IA_Sprint"));
	if (SprintFinder.Succeeded()) { SprintAction = SprintFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> WalkFinder(TEXT("/Game/Input/IA_Walk.IA_Walk"));
	if (WalkFinder.Succeeded()) { WalkAction = WalkFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> TraverseFinder(TEXT("/Game/Input/IA_Traverse.IA_Traverse"));
	if (TraverseFinder.Succeeded()) { TraverseAction = TraverseFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UInputAction> InteractFinder(TEXT("/Game/Input/IA_Interact.IA_Interact"));
	if (InteractFinder.Succeeded()) { InteractCombatAction = InteractFinder.Object; }

	LocomotionAnimClass = UBR_LocomotionAnimInstance::StaticClass();

	// The migrated GASP TraceTraversal asset is not valid in this project: its
	// Blueprint pins reference removed structs/functions and compile errors were
	// reported every time a traversal asset loaded. Native VaultComponent is the
	// supported traversal path, so do not instantiate the broken optional asset.
	TraversalComponentClass.Reset();
}

void ABR_Character::BeginPlay()
{
	Super::BeginPlay();

	// The battle map is a third-person shooter.  Some migrated Blueprint
	// defaults came from the FPS sample and can restore a first-person camera
	// after the native constructor has run, so enforce the gameplay camera here.
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = 350.f;
		CameraBoom->SocketOffset = FVector(0.f, 55.f, 65.f);
		CameraBoom->bUsePawnControlRotation = true;
	}
	if (FollowCamera)
	{
		FollowCamera->bUsePawnControlRotation = false;
	}

	if (USkeletalMeshComponent* Skel = GetMesh())
	{
		Skel->SetOwnerNoSee(false);
		Skel->SetOnlyOwnerSee(false);
		Skel->SetVisibility(true, true);
		UClass* CurrentAnim = Skel->GetAnimClass();
		if (LocomotionAnimClass && (!CurrentAnim || !CurrentAnim->IsChildOf(LocomotionAnimClass)))
		{
			Skel->SetAnimInstanceClass(LocomotionAnimClass);
		}

		// Prefer the restored project's full-body character.  This is the same
		// skeleton used by the Content/Assets locomotion fallbacks and keeps the
		// native BR character (weapons, backpack, plane and loot components) as
		// the actual playable pawn on Level_Battle.
		if (!Skel->GetSkeletalMeshAsset())
		{
			USkeletalMesh* PlayerMesh = LoadObject<USkeletalMesh>(
				nullptr, TEXT("/Game/Assets/Humans/Female/Meshs/Female/SKM_Female.SKM_Female"));
			if (!PlayerMesh)
			{
				PlayerMesh = LoadObject<USkeletalMesh>(
					nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
			}
			if (PlayerMesh)
			{
				Skel->SetSkeletalMesh(PlayerMesh);
				Skel->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
				Skel->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
				UE_LOG(LogTemp, Log, TEXT("BR Character: using player mesh %s"), *PlayerMesh->GetPathName());
			}
		}
		StandingMeshZ = Skel->GetRelativeLocation().Z;
		CacheInitialMeshOffset(Skel->GetRelativeLocation(), Skel->GetRelativeRotation());
	}

	// Registering a component while the actor's components are still in BeginPlay trips an array ensure.
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { EnsureTraversalComponent(); }));
	// Blueprint defaults can restore the movement component's constructor values.
	// Enforce the intended compact jump at runtime as well (about 60 cm high).
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->JumpZVelocity = 350.f;
		Move->GravityScale = 1.f;
	}
	RefreshMovementSpeeds();

	if (HasAuthority() && DamageReceiverComponent)
	{
		DamageReceiverComponent->OnEliminated.AddUniqueDynamic(this, &ABR_Character::HandleEliminated);
	}
}

void ABR_Character::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	SetMeshBaseZ(StandingMeshZ + HalfHeightAdjust);
}

void ABR_Character::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	SetMeshBaseZ(StandingMeshZ);
}

void ABR_Character::SetMeshBaseZ(float Z)
{
	// ACharacter restores the mesh from the CDO offset (0), but the mannequin offset is applied at runtime.
	// It writes RelativeLocation directly without updating the world transform, so write it the same way and sync.
	if (USkeletalMeshComponent* Skel = GetMesh())
	{
		Skel->GetRelativeLocation_DirectMutable().Z = Z;
		Skel->UpdateComponentToWorld();
		BaseTranslationOffset.Z = Z;
	}
}

void ABR_Character::StartRagdoll()
{
	bRagdolled = true;
	USkeletalMeshComponent* Skel = GetMesh();
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
		Move->SetComponentTickEnabled(false);
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (!Skel)
	{
		return;
	}
	if (!Skel->GetPhysicsAsset())
	{
		if (UPhysicsAsset* Physics = LoadObject<UPhysicsAsset>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Rigs/PA_UEFN_Mannequin.PA_UEFN_Mannequin")))
		{
			Skel->SetPhysicsAsset(Physics);
		}
	}
	Skel->SetCollisionProfileName(TEXT("Ragdoll"));
	Skel->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Skel->SetAllBodiesSimulatePhysics(true);
	Skel->SetSimulatePhysics(true);
	Skel->WakeAllRigidBodies();
	Skel->SetPhysicsLinearVelocity(GetVelocity() * 0.5f);
	Skel->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
}

static TAutoConsoleVariable<int32> CVarBRBotSkins(TEXT("BR.BotSkins"), 1, TEXT("Give every bot one of the player characters (costs a retarget per bot)"));

void ABR_Character::UpdateSkin()
{
	USkeletalMeshComponent* Body = GetMesh();
	if (!Body)
	{
		return;
	}
	int32 Want = 0;
	if (IsPlayerControlled())
	{
		Want = BRSkins::GetPlayerSkin();
	}
	else if (CVarBRBotSkins.GetValueOnGameThread() != 0 && BRSkins::Num() > 1)
	{
		Want = 1 + static_cast<int32>(GetUniqueID() % (BRSkins::Num() - 1));
	}
	if (Want != SkinIndex)
	{
		SkinIndex = Want;
		BRSkins::Apply(this, Body, Want, SkinMesh, SkinExtra);
	}
}

void ABR_Character::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateSkin();
	if (!bRagdolled && DamageReceiverComponent && DamageReceiverComponent->bIsDead)
	{
		StartRagdoll();
	}
	if (bRagdolled)
	{
		return;
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Acceleration = Move->GetCurrentAcceleration();
	}
	UpdateLocoState();

	if (CameraBoom && IsLocallyControlled())
	{
		float Target = GroundArmLength;
		if (SkydiveComponent && SkydiveComponent->bIsSkydiving)
		{
			Target = SkydiveComponent->IsParachuteOpen() ? ParachuteArmLength : FreefallArmLength;
		}
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, Target, DeltaSeconds, 3.0f);
	}
}

void ABR_Character::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	if (ArsenalComponent)
	{
		ArsenalComponent->ModifyView(OutResult);
	}
}

void ABR_Character::DebugSetSprint(bool bSprint)
{
	bIsSprinting = bSprint;
	bWantsToWalk = false;
	RefreshMovementSpeeds();
}

void ABR_Character::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	AddMappingContext();
	if (HasAuthority() && DamageReceiverComponent)
	{
		DamageReceiverComponent->OnEliminated.AddUniqueDynamic(this, &ABR_Character::HandleEliminated);
	}
}

void ABR_Character::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	AddMappingContext();
}

void ABR_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Keep crouch usable even if a migrated Enhanced Input asset lost its key
	// mapping. These are fallbacks, not a replacement for the asset action.
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ABR_Character::CrouchKeyPressed);
	PlayerInputComponent->BindKey(EKeys::C, IE_Released, this, &ABR_Character::CrouchKeyReleased);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ABR_Character::CrouchKeyPressed);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Released, this, &ABR_Character::CrouchKeyReleased);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	auto BindPress = [EIC](UInputAction* Action, auto* Obj, auto Method)
	{
		if (Action)
		{
			EIC->BindAction(Action, ETriggerEvent::Started, Obj, Method);
		}
	};
	auto BindRelease = [EIC](UInputAction* Action, auto* Obj, auto Method)
	{
		if (Action)
		{
			EIC->BindAction(Action, ETriggerEvent::Completed, Obj, Method);
		}
	};

	if (UInputAction* Move = MoveAction.LoadSynchronous())
	{
		EIC->BindAction(Move, ETriggerEvent::Triggered, this, &ABR_Character::Move);
	}
	if (UInputAction* Look = LookAction.LoadSynchronous())
	{
		EIC->BindAction(Look, ETriggerEvent::Triggered, this, &ABR_Character::Look);
	}

	BindPress(JumpAction.LoadSynchronous(), this, &ABR_Character::JumpStarted);
	BindRelease(JumpAction.Get(), this, &ABR_Character::JumpStopped);
	BindPress(CrouchAction.LoadSynchronous(), this, &ABR_Character::CrouchStarted);
	BindRelease(CrouchAction.Get(), this, &ABR_Character::CrouchStopped);
	BindPress(SprintAction.LoadSynchronous(), this, &ABR_Character::SprintStarted);
	BindRelease(SprintAction.Get(), this, &ABR_Character::SprintStopped);
	BindPress(WalkAction.LoadSynchronous(), this, &ABR_Character::WalkStarted);
	BindRelease(WalkAction.Get(), this, &ABR_Character::WalkStopped);
	BindPress(TraverseAction.LoadSynchronous(), this, &ABR_Character::TraverseStarted);

	// Runtime combat mapping context + actions
	if (!CombatMappingContext)
	{
		CombatMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_BR_Combat"));
	}
	if (!FireAction)
	{
		FireAction = NewObject<UInputAction>(this, TEXT("IA_BR_Fire"));
		FireAction->ValueType = EInputActionValueType::Boolean;
		CombatMappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
	}
	if (!ReloadAction)
	{
		ReloadAction = NewObject<UInputAction>(this, TEXT("IA_BR_Reload"));
		ReloadAction->ValueType = EInputActionValueType::Boolean;
		CombatMappingContext->MapKey(ReloadAction, EKeys::R);
	}
	if (!PowerAction)
	{
		PowerAction = NewObject<UInputAction>(this, TEXT("IA_BR_Power"));
		PowerAction->ValueType = EInputActionValueType::Boolean;
		CombatMappingContext->MapKey(PowerAction, EKeys::Q);
	}
	if (!JumpPlaneAction)
	{
		JumpPlaneAction = NewObject<UInputAction>(this, TEXT("IA_BR_JumpPlane"));
		JumpPlaneAction->ValueType = EInputActionValueType::Boolean;
		CombatMappingContext->MapKey(JumpPlaneAction, EKeys::F);
	}
	if (!InteractCombatAction)
	{
		InteractCombatAction = NewObject<UInputAction>(this, TEXT("IA_BR_Interact"));
		InteractCombatAction->ValueType = EInputActionValueType::Boolean;
		CombatMappingContext->MapKey(InteractCombatAction, EKeys::E);
	}
	else
	{
		// Ensure E is mapped even if using Content IA_Interact
		CombatMappingContext->MapKey(InteractCombatAction, EKeys::E);
	}

	BindPress(FireAction, this, &ABR_Character::FireStarted);
	BindRelease(FireAction, this, &ABR_Character::FireStopped);
	BindPress(ReloadAction, this, &ABR_Character::ReloadStarted);
	BindPress(PowerAction, this, &ABR_Character::PowerStarted);
	BindPress(InteractCombatAction, this, &ABR_Character::InteractStarted);
	BindPress(JumpPlaneAction, this, &ABR_Character::JumpPlaneStarted);

	AddMappingContext();
}

void ABR_Character::AddMappingContext()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (UInputMappingContext* IMC = DefaultMappingContext.LoadSynchronous())
			{
				Subsystem->AddMappingContext(IMC, MappingPriority);
			}
			if (CombatMappingContext)
			{
				Subsystem->AddMappingContext(CombatMappingContext, MappingPriority + 1);
			}
		}
	}
}

void ABR_Character::EnsureTraversalComponent()
{
	if (TraversalComponent)
	{
		return;
	}

	if (UClass* CompClass = TraversalComponentClass.LoadSynchronous())
	{
		TraversalComponent = NewObject<UActorComponent>(this, CompClass, TEXT("TraceTraversal"));
		if (TraversalComponent)
		{
			TraversalComponent->RegisterComponent();
			AddInstanceComponent(TraversalComponent);
		}
	}
}

bool ABR_Character::TryCallTraversalOnComponent()
{
	EnsureTraversalComponent();
	if (!TraversalComponent)
	{
		return false;
	}

	// Call common Blueprint function names used by GASP TraceTraversal
	static const FName FuncNames[] = {
		FName(TEXT("TryTraversal")),
		FName(TEXT("Traverse")),
		FName(TEXT("PerformTraversalCheck")),
		FName(TEXT("StartTraversal"))
	};

	for (const FName& FuncName : FuncNames)
	{
		if (UFunction* Func = TraversalComponent->FindFunction(FuncName))
		{
			TArray<uint8> Params;
			Params.SetNumZeroed(Func->ParmsSize);
			TraversalComponent->ProcessEvent(Func, Params.GetData());
			if (FBoolProperty* Result = CastField<FBoolProperty>(Func->GetReturnProperty()))
			{
				return Result->GetPropertyValue_InContainer(Params.GetData());
			}
			return bIsTraversing;
		}
	}
	return false;
}

void ABR_Character::Move(const FInputActionValue& Value)
{
	if (bIsTraversing)
	{
		return;
	}
	if (SkydiveComponent && SkydiveComponent->bIsSkydiving)
	{
		// Allow limited air steer while skydiving
	}

	const FVector2D Axis = Value.Get<FVector2D>();
	MoveInput = Axis;
	if (Controller && !Axis.IsNearlyZero())
	{
		const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(Forward, Axis.Y);
		AddMovementInput(Right, Axis.X);
	}
}

void ABR_Character::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ABR_Character::JumpStarted(const FInputActionValue& Value)
{
	if (bIsTraversing)
	{
		return;
	}
	if (IsInPlane())
	{
		RequestJumpFromPlane();
		return;
	}
	if (SkydiveComponent && SkydiveComponent->GetSkydiveState() == EBR_SkydiveState::Freefall)
	{
		RequestDeployParachute();
		return;
	}
	if (SkydiveComponent && SkydiveComponent->bIsSkydiving)
	{
		return;
	}
	if (VaultComponent && !(SwimComponent && SwimComponent->IsSwimming()) && VaultComponent->TryTraversal())
	{
		return;
	}
	// The project also contains the GASP trace traversal component. Use it as a
	// fallback when the native probe cannot classify a level-specific prop.
	if (TryCallTraversalOnComponent())
	{
		return;
	}
	Jump();
}

void ABR_Character::JumpStopped(const FInputActionValue& Value)
{
	StopJumping();
}

void ABR_Character::CrouchKeyPressed()
{
	if (!bIsTraversing && !IsInPlane() && !(SwimComponent && SwimComponent->IsSwimming()))
	{
		Crouch();
		Stance = EBR_Stance::Crouching;
		RefreshMovementSpeeds();
	}
}

void ABR_Character::CrouchKeyReleased()
{
	UnCrouch();
	Stance = EBR_Stance::Standing;
	RefreshMovementSpeeds();
}

void ABR_Character::CrouchStarted(const FInputActionValue& Value)
{
	Crouch();
	Stance = EBR_Stance::Crouching;
	RefreshMovementSpeeds();
}

void ABR_Character::CrouchStopped(const FInputActionValue& Value)
{
	UnCrouch();
	Stance = EBR_Stance::Standing;
	RefreshMovementSpeeds();
}

void ABR_Character::SprintStarted(const FInputActionValue& Value)
{
	bIsSprinting = true;
	bWantsToWalk = false;
	RefreshMovementSpeeds();
}

void ABR_Character::SprintStopped(const FInputActionValue& Value)
{
	bIsSprinting = false;
	RefreshMovementSpeeds();
}

void ABR_Character::WalkStarted(const FInputActionValue& Value)
{
	bWantsToWalk = true;
	bIsSprinting = false;
	RefreshMovementSpeeds();
}

void ABR_Character::WalkStopped(const FInputActionValue& Value)
{
	bWantsToWalk = false;
	RefreshMovementSpeeds();
}

void ABR_Character::TraverseStarted(const FInputActionValue& Value)
{
	if (VaultComponent && VaultComponent->TryTraversal())
	{
		return;
	}
	TryCallTraversalOnComponent();
}

void ABR_Character::FireStarted(const FInputActionValue& Value)
{
	RequestFirePressed();
}

void ABR_Character::FireStopped(const FInputActionValue& Value)
{
	RequestFireReleased();
}

void ABR_Character::ReloadStarted(const FInputActionValue& Value)
{
	RequestReload();
}

void ABR_Character::PowerStarted(const FInputActionValue& Value)
{
	RequestActivatePower();
}

void ABR_Character::InteractStarted(const FInputActionValue& Value)
{
	RequestInteract();
}

void ABR_Character::JumpPlaneStarted(const FInputActionValue& Value)
{
	RequestJumpFromPlane();
}

void ABR_Character::RequestFirePressed()
{
	if (bCancelSprintOnFire && bIsSprinting)
	{
		bIsSprinting = false;
		RefreshMovementSpeeds();
	}
	if (WeaponComponent)
	{
		WeaponComponent->StartFire();
	}
}

void ABR_Character::RequestFireReleased()
{
	if (WeaponComponent)
	{
		WeaponComponent->StopFire();
	}
}

void ABR_Character::RequestReload()
{
	if (WeaponComponent)
	{
		WeaponComponent->StartReload();
	}
}

void ABR_Character::RequestActivatePower()
{
	if (SkillComponent && SkillComponent->HasSkillLoadout())
	{
		SkillComponent->ActivateSelectedSkill();
	}
	else if (PowerComponent)
	{
		PowerComponent->ActivatePower();
	}
}

void ABR_Character::RequestActivateSkill(EBR_SkillSlot Slot)
{
	if (SkillComponent)
	{
		SkillComponent->ActivateSkill(Slot);
	}
}

void ABR_Character::RequestInteract()
{
	if (!GetWorld())
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRInteract), false, this);
	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(250.f),
		Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (ALootPickup* Pickup = Cast<ALootPickup>(Overlap.GetActor()))
		{
			if (InventoryComponent)
			{
				InventoryComponent->TryPickup(Pickup);
			}
			return;
		}
	}
}

bool ABR_Character::IsInPlane() const
{
	return Cast<ABR_Aeroplane>(GetAttachParentActor()) != nullptr;
}

void ABR_Character::RequestJumpFromPlane()
{
	if (HasAuthority())
	{
		if (ABR_Aeroplane* Plane = Cast<ABR_Aeroplane>(GetAttachParentActor()))
		{
			Plane->RequestJump(this);
		}
	}
	else
	{
		ServerJumpFromPlane();
	}
}

void ABR_Character::ServerJumpFromPlane_Implementation()
{
	RequestJumpFromPlane();
}

void ABR_Character::RequestDeployParachute()
{
	if (HasAuthority())
	{
		if (SkydiveComponent)
		{
			SkydiveComponent->DeployParachute();
		}
	}
	else
	{
		ServerDeployParachute();
	}
}

void ABR_Character::ServerDeployParachute_Implementation()
{
	RequestDeployParachute();
}

void ABR_Character::RefreshMovementSpeeds()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move)
	{
		return;
	}

	if (bIsSprinting && Stance != EBR_Stance::Crouching)
	{
		Gait = EBR_Gait::Sprint;
		Move->MaxWalkSpeed = SprintSpeed;
	}
	else if (bWantsToWalk || Stance == EBR_Stance::Crouching)
	{
		Gait = EBR_Gait::Walk;
		Move->MaxWalkSpeed = (Stance == EBR_Stance::Crouching) ? CrouchSpeed : WalkSpeed;
	}
	else
	{
		Gait = EBR_Gait::Run;
		Move->MaxWalkSpeed = RunSpeed;
	}

	Move->MaxWalkSpeedCrouched = CrouchSpeed;
	if (bBackpedal)
	{
		Gait = EBR_Gait::Walk;
		Move->MaxWalkSpeed = FMath::Min(Move->MaxWalkSpeed, bWantsToWalk ? WalkBackpedalSpeed : BackpedalSpeed);
		Move->MaxWalkSpeedCrouched = FMath::Min(CrouchSpeed, CrouchBackpedalSpeed);
	}
	else if (bStrafeSide && Gait != EBR_Gait::Sprint)
	{
		Move->MaxWalkSpeed = FMath::Min(Move->MaxWalkSpeed, bWantsToWalk ? WalkStrafeSideSpeed : StrafeSideSpeed);
		Move->MaxWalkSpeedCrouched = FMath::Min(CrouchSpeed, CrouchBackpedalSpeed);
	}
}

void ABR_Character::SetStrafeSide(bool bNew)
{
	if (bStrafeSide != bNew)
	{
		bStrafeSide = bNew;
		RefreshMovementSpeeds();
	}
}

void ABR_Character::SetBackpedal(bool bNew)
{
	if (bBackpedal != bNew)
	{
		bBackpedal = bNew;
		RefreshMovementSpeeds();
	}
}

void ABR_Character::UpdateLocoState()
{
	if (bIsTraversing)
	{
		LocoState = EBR_LocoState::Traversal;
		return;
	}
	if (SkydiveComponent && SkydiveComponent->bIsSkydiving)
	{
		LocoState = EBR_LocoState::Skydive;
		return;
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		LocoState = Move->IsFalling() ? EBR_LocoState::Air : EBR_LocoState::Ground;
		Stance = Move->IsCrouching() ? EBR_Stance::Crouching : EBR_Stance::Standing;
	}
}

void ABR_Character::SetTraversalActive(bool bActive)
{
	bIsTraversing = bActive;
	UpdateLocoState();
}

void ABR_Character::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (SkydiveComponent && SkydiveComponent->bIsSkydiving && HasAuthority())
	{
		SkydiveComponent->EndSkydive();
	}
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->SetMovementMode(MOVE_Walking);
		Move->GravityScale = 1.f;
	}
	bIsTraversing = false;
	UpdateLocoState();
	RefreshMovementSpeeds();
}

void ABR_Character::HandleEliminated(APlayerState* EliminatedPlayer)
{
	if (!HasAuthority())
	{
		return;
	}
	if (ThrowableComponent && ThrowableComponent->IsReady())
	{
		ThrowableComponent->RequestReady(INDEX_NONE);
	}
	if (ArsenalComponent)
	{
		ArsenalComponent->DropEverything();
	}
	if (BackpackComponent)
	{
		BackpackComponent->DropEverything();
	}
	if (ABR_GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABR_GameMode>() : nullptr)
	{
		GM->OnPlayerEliminated(EliminatedPlayer, DamageReceiverComponent ? DamageReceiverComponent->GetKillerState() : nullptr);
	}
	if (!Cast<APlayerController>(GetController()))
	{
		// Bots leave their body for a while so it can be looted and seen.
		SetLifeSpan(90.f);
	}
	if (SpectatorComponent)
	{
		SpectatorComponent->EnterSpectatorMode();
	}
}

void ABR_Character::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_Character, bIsSprinting);
	DOREPLIFETIME(ABR_Character, bWantsToWalk);
	DOREPLIFETIME(ABR_Character, bIsTraversing);
	DOREPLIFETIME(ABR_Character, Gait);
	DOREPLIFETIME(ABR_Character, Stance);
}
