#include "Components/Player/BR_SkydiveComponent.h"
#include "Items/BR_ItemTransforms.h"
#include "Actors/BR_Aeroplane.h"
#include "Animation/AnimInstance.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Game/BR_Fx.h"
#include "Game/BR_PlayerState.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

UBR_SkydiveComponent::UBR_SkydiveComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// The project ships the canopy as a skeletal mesh, not a Blueprint actor.
	// Spawn the native mesh fallback below so parachute deployment never depends
	// on a missing PARACHUTE_C asset.
	ParachuteActorClass = nullptr;
	auto Anim = [](const TCHAR* Name)
	{
		return TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/Assets/Animations/Humans/Female/Parachute/%s.%s"), Name, Name)));
	};
	FreefallLoopAnim = Anim(TEXT("AS_Air_FreeFalling"));
	DiveLoopAnim = Anim(TEXT("AS_Air_SpeedUp"));
	DiveLeftAnim = Anim(TEXT("AS_Air_SpeedUpLeft"));
	DiveRightAnim = Anim(TEXT("AS_Air_SpeedUpRight"));
	ParachuteOpenAnim = Anim(TEXT("AS_Air_OpenParachute"));
	ParachuteLoopAnim = Anim(TEXT("AS_Air_FreeParachute"));
	LandAnim = Anim(TEXT("AS_Air_ToGround"));
	CanopyLandAnim = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Assets/Animations/Parachute/AS_Parachute_Land.AS_Parachute_Land")));
	ParachuteMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Assets/Others/Materials/M_MI_ParachuteCare.M_MI_ParachuteCare")));
}

float UBR_SkydiveComponent::GetFallSpeed() const
{
	const AActor* Owner = GetOwner();
	return Owner ? -Owner->GetVelocity().Z : 0.0f;
}

UBR_SkydiveComponent* UBR_SkydiveComponent::FindOrAdd(APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	if (UBR_SkydiveComponent* Existing = Pawn->FindComponentByClass<UBR_SkydiveComponent>())
	{
		return Existing;
	}
	if (!Pawn->HasAuthority())
	{
		return nullptr;
	}
	UBR_SkydiveComponent* Comp = NewObject<UBR_SkydiveComponent>(Pawn, TEXT("BR_Skydive"));
	Pawn->AddInstanceComponent(Comp);
	Comp->RegisterComponent();
	return Comp;
}

void UBR_SkydiveComponent::EnsureInputBound()
{
	APawn* Pawn = GetOwningPawn();
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (BoundController.Get() == PC && SkydiveInput)
	{
		return;
	}
	if (APlayerController* Old = BoundController.Get())
	{
		if (SkydiveInput)
		{
			Old->PopInputComponent(SkydiveInput);
		}
	}
	if (!SkydiveInput)
	{
		SkydiveInput = NewObject<UInputComponent>(this, TEXT("BR_SkydiveInput"));
		SkydiveInput->Priority = 10;
		for (const FKey& Key : { EKeys::F, EKeys::SpaceBar })
		{
			FInputKeyBinding& Binding = SkydiveInput->BindKey(Key, IE_Pressed, this, &UBR_SkydiveComponent::HandleActionKey);
			Binding.bConsumeInput = false;
		}
		FInputKeyBinding& FollowBinding = SkydiveInput->BindKey(EKeys::G, IE_Pressed, this, &UBR_SkydiveComponent::HandleFollowKey);
		FollowBinding.bConsumeInput = false;
	}
	PC->PushInputComponent(SkydiveInput);
	BoundController = PC;
}

void UBR_SkydiveComponent::HandleActionKey()
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn)
	{
		return;
	}
	if (Cast<ABR_Aeroplane>(Pawn->GetAttachParentActor()))
	{
		ServerRequestPlaneJump();
	}
	else if (SkydiveState == EBR_SkydiveState::Freefall)
	{
		ServerRequestDeploy();
	}
}

void UBR_SkydiveComponent::ServerRequestPlaneJump_Implementation()
{
	APawn* Pawn = GetOwningPawn();
	if (ABR_Aeroplane* Plane = Pawn ? Cast<ABR_Aeroplane>(Pawn->GetAttachParentActor()) : nullptr)
	{
		Plane->RequestJump(Pawn);
	}
}

void UBR_SkydiveComponent::ServerRequestDeploy_Implementation()
{
	DeployParachute();
}

void UBR_SkydiveComponent::HandleFollowKey()
{
	if (Cast<ABR_Aeroplane>(GetOwningPawn() ? GetOwningPawn()->GetAttachParentActor() : nullptr))
	{
		ToggleFollowLeader();
	}
}

void UBR_SkydiveComponent::ToggleFollowLeader()
{
	bFollowLeader = !bFollowLeader;
	if (!IsServer())
	{
		ServerSetFollowLeader(bFollowLeader);
	}
}

void UBR_SkydiveComponent::ServerSetFollowLeader_Implementation(bool bEnabled)
{
	bFollowLeader = bEnabled;
}

void UBR_SkydiveComponent::BeginSkydive()
{
	if (!IsServer())
	{
		return;
	}
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Character->SetActorEnableCollision(true);
		Character->SetActorHiddenInGame(false);
	}
	SetState(EBR_SkydiveState::Freefall);
}

bool UBR_SkydiveComponent::CanDeployParachute() const
{
	const UWorld* World = GetWorld();
	return SkydiveState == EBR_SkydiveState::Freefall && World && (World->GetTimeSeconds() - StateStartTime) >= MinFreefallTime;
}

void UBR_SkydiveComponent::DeployParachute()
{
	if (!IsServer() || !CanDeployParachute())
	{
		return;
	}
	SetState(EBR_SkydiveState::Parachute);
}

void UBR_SkydiveComponent::EndSkydive()
{
	if (!IsServer() || SkydiveState == EBR_SkydiveState::None)
	{
		return;
	}
	SetState(EBR_SkydiveState::None);

	if (ABR_PlayerState* PS = Cast<ABR_PlayerState>(GetOwningPlayerState()))
	{
		PS->bHasLanded = true;
	}
}

void UBR_SkydiveComponent::SetState(EBR_SkydiveState NewState)
{
	if (SkydiveState == NewState)
	{
		return;
	}
	const EBR_SkydiveState Previous = SkydiveState;
	SkydiveState = NewState;
	bIsSkydiving = NewState != EBR_SkydiveState::None;
	ApplyStateLocally(Previous);
}

void UBR_SkydiveComponent::ApplyStateLocally(EBR_SkydiveState PreviousState)
{
	UWorld* World = GetWorld();
	StateStartTime = World ? World->GetTimeSeconds() : 0.0f;

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;

	if (Move)
	{
		if (PreviousState == EBR_SkydiveState::None && SkydiveState != EBR_SkydiveState::None)
		{
			SavedAirControl = Move->AirControl;
			SavedMaxWalkSpeed = Move->MaxWalkSpeed;
			SavedBrakingDecelFalling = Move->BrakingDecelerationFalling;
			SavedGravityScale = Move->GravityScale;
			bSavedOrientToMovement = Move->bOrientRotationToMovement;
			bSavedUseControllerYaw = Character->bUseControllerRotationYaw;
			bSavedUseDesiredRotation = Move->bUseControllerDesiredRotation;
			SavedRotationRate = Move->RotationRate;
			LastYaw = Character->GetActorRotation().Yaw;
			YawRate = 0.0f;
		}
		else if (PreviousState != EBR_SkydiveState::None && SkydiveState == EBR_SkydiveState::None)
		{
			Move->bOrientRotationToMovement = bSavedOrientToMovement;
			Move->bUseControllerDesiredRotation = bSavedUseDesiredRotation;
			Move->RotationRate = SavedRotationRate;
			Character->bUseControllerRotationYaw = bSavedUseControllerYaw;
			// Glide speed and the hands-off forward input must not carry into walking.
			if (Character->IsLocallyControlled() || Character->HasAuthority())
			{
				Move->StopMovementImmediately();
				Character->ConsumeMovementInputVector();
				if (AController* Controller = Character->GetController())
				{
					if (!bLandLocked)
					{
						Controller->SetIgnoreMoveInput(true);
						LandLockController = Controller;
						bLandLocked = true;
					}
					LandLockUntil = (World ? World->GetTimeSeconds() : 0.0f) + LandingLockTime;
				}
			}
		}

		switch (SkydiveState)
		{
		case EBR_SkydiveState::Freefall:
			// Vertical speed is driven in UpdateFlight, not by gravity.
			Move->SetMovementMode(MOVE_Falling);
			Move->GravityScale = 0.0f;
			Move->AirControl = 1.0f;
			Move->AirControlBoostMultiplier = 1.0f;
			Move->MaxWalkSpeed = FreefallHorizontalSpeed;
			Move->BrakingDecelerationFalling = 600.0f;
			break;
		case EBR_SkydiveState::Parachute:
			IdleGlideUsed = 0.0f;
			LandPoseTime = -1.0f;
			Move->SetMovementMode(MOVE_Falling);
			Move->GravityScale = 0.0f;
			Move->AirControl = 1.0f;
			Move->MaxWalkSpeed = ParachuteGlideSpeed;
			Move->BrakingDecelerationFalling = 300.0f;
			// Canopy opening jerk: kill most of the freefall speed at once.
			Move->Velocity.Z = FMath::Max(Move->Velocity.Z, -ParachuteFallSpeed * 2.0f);
			break;
		default:
			Move->GravityScale = SavedGravityScale;
			Move->AirControl = SavedAirControl;
			Move->MaxWalkSpeed = SavedMaxWalkSpeed;
			Move->BrakingDecelerationFalling = SavedBrakingDecelFalling;
			if (Move->IsFalling())
			{
				Move->SetMovementMode(MOVE_Walking);
			}
			break;
		}
	}

	// Cosmetic canopy, spawned locally on every machine.
	if (SkydiveState == EBR_SkydiveState::Parachute && !ParachuteActor && Character && World && World->GetNetMode() != NM_DedicatedServer)
	{
		UClass* ChuteClass = ParachuteActorClass.LoadSynchronous();
		FActorSpawnParameters Params;
		Params.Owner = Character;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ParachuteActor = World->SpawnActor<AActor>(ChuteClass ? ChuteClass : AActor::StaticClass(), Character->GetActorTransform(), Params);
		if (ParachuteActor)
		{
			if (!ChuteClass)
			{
				if (USkeletalMeshComponent* ChuteMesh = NewObject<USkeletalMeshComponent>(ParachuteActor, TEXT("ProjectParachuteMesh")))
				{
					ChuteMesh->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Assets/Parachute/Meshes/SKM_Parachute.SKM_Parachute")));
					ChuteMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					ChuteMesh->RegisterComponent();
					ParachuteActor->SetRootComponent(ChuteMesh);
				}
			}
			ParachuteActor->SetReplicates(false);
			ParachuteActor->SetActorEnableCollision(false);
			ParachuteActor->AttachToActor(Character, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			ChuteSway = FRotator::ZeroRotator;
			UpdateParachuteVisual(0.0f, Character);
			if (UMaterialInterface* Mat = ParachuteMaterial.LoadSynchronous())
			{
				TInlineComponentArray<UMeshComponent*> Meshes(ParachuteActor);
				for (UMeshComponent* Mesh : Meshes)
				{
					for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i)
					{
						Mesh->SetMaterial(i, Mat);
					}
				}
			}
		}
	}
	else if (SkydiveState != EBR_SkydiveState::Parachute && ParachuteActor)
	{
		ReleaseCanopy(Character);
	}
	if (SkydiveState == EBR_SkydiveState::None)
	{
		BodyLean = 0.0f;
		BodyRoll = 0.0f;
		ApplyBodyLean(Character, 0.0f);
	}

	switch (SkydiveState)
	{
	case EBR_SkydiveState::Freefall: PlayLoop(FreefallLoopAnim); break;
	case EBR_SkydiveState::Parachute:
		if (!ParachuteOpenAnim.IsNull())
		{
			PlayLoop(ParachuteOpenAnim, 0.3f, 1);
		}
		else
		{
			PlayLoop(ParachuteLoopAnim);
		}
		break;
	default:
		StopLoop();
		if (PreviousState == EBR_SkydiveState::Parachute && Character)
		{
			const FVector Feet = Character->GetActorLocation() - FVector(0.f, 0.f, 90.f);
			BRFx::Burst(GetWorld(), BRFx::GroundDust, Feet, 1.f);
		}
		// The pose usually started just before touchdown; only play it here if the ground came too fast.
		if (PreviousState == EBR_SkydiveState::Parachute && Character && (LandPoseTime < 0.0f || !World || World->GetTimeSeconds() - LandPoseTime > 1.5f))
		{
			PlayLandPose(Character);
		}
		LandPoseTime = -1.0f;
		break;
	}

	OnSkydiveStateChanged.Broadcast(SkydiveState);
}

void UBR_SkydiveComponent::PlayLoop(const TSoftObjectPtr<UAnimSequenceBase>& Anim, float BlendIn, int32 LoopCount)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UAnimSequenceBase* Seq = Anim.LoadSynchronous();
	if (!Character || !Seq || !Character->GetMesh())
	{
		return;
	}
	UAnimInstance* AnimInstance = Character->GetMesh()->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}
	// A new slot montage blends over the old one; no explicit stop so variants cross-fade.
	ActiveLoopMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(Seq, AnimSlotName, BlendIn, 0.25f, 1.0f, LoopCount);
	ActiveLoopAnim = Seq;
}

void UBR_SkydiveComponent::PlayLandPose(ACharacter* Character)
{
	UAnimInstance* Anim = Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim)
	{
		return;
	}
	if (UAnimSequenceBase* Land = LandAnim.LoadSynchronous())
	{
		Anim->PlaySlotAnimationAsDynamicMontage(Land, AnimSlotName, 0.2f, 0.35f, 1.0f, 1);
	}
	else if (UAnimMontage* LandM = LandMontage.LoadSynchronous())
	{
		Anim->Montage_Play(LandM);
	}
}

void UBR_SkydiveComponent::ReleaseCanopy(const ACharacter* Character)
{
	AActor* Chute = ParachuteActor;
	ParachuteActor = nullptr;
	if (!Chute)
	{
		return;
	}
	if (AActor* Old = ReleasedCanopy.Get())
	{
		Old->Destroy();
	}
	Chute->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	// Settle upright so the cloth folds onto the ground instead of a tilted rigid shell.
	FRotator Rot = Chute->GetActorRotation();
	Chute->SetActorRotation(FRotator(0.f, Rot.Yaw, 0.f));
	float Life = 0.4f;
	USkeletalMeshComponent* Sk = Chute->FindComponentByClass<USkeletalMeshComponent>();
	UAnimSequenceBase* Collapse = CanopyLandAnim.LoadSynchronous();
	if (Sk && Collapse)
	{
		Sk->PlayAnimation(Collapse, false);
		Life = Collapse->GetPlayLength() + 0.6f;
	}
	Chute->SetLifeSpan(Life);
	ReleasedCanopy = Chute;
	ReleasedCanopyVelocity = Character ? FVector(Character->GetVelocity().X, Character->GetVelocity().Y, 0.f) : FVector::ZeroVector;
	if (ReleasedCanopyVelocity.IsNearlyZero(50.f) && Character)
	{
		ReleasedCanopyVelocity = Character->GetActorForwardVector() * 450.f;
	}
}

void UBR_SkydiveComponent::TickAfterLanding(float DeltaTime, ACharacter* Character)
{
	const UWorld* World = GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	if (bLandLocked)
	{
		if (UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr)
		{
			Move->Velocity.X = 0.0f;
			Move->Velocity.Y = 0.0f;
		}
		if (Now >= LandLockUntil || SkydiveState != EBR_SkydiveState::None)
		{
			if (AController* Controller = LandLockController.Get())
			{
				Controller->SetIgnoreMoveInput(false);
			}
			LandLockController.Reset();
			bLandLocked = false;
		}
	}
	if (AActor* Chute = ReleasedCanopy.Get())
	{
		// The canopy keeps a little of the glide momentum and drifts down as it folds.
		Chute->AddActorWorldOffset(ReleasedCanopyVelocity * DeltaTime + FVector(0.f, 0.f, -60.f * DeltaTime));
		ReleasedCanopyVelocity *= FMath::Exp(-2.2f * DeltaTime);
	}
}

float UBR_SkydiveComponent::GetStateAge() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() - StateStartTime : 0.0f;
}

float UBR_SkydiveComponent::GetParachuteOpenLength() const
{
	const UAnimSequenceBase* Open = ParachuteOpenAnim.Get();
	return Open ? Open->GetPlayLength() : 0.0f;
}

void UBR_SkydiveComponent::UpdateAirPose()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}
	const UWorld* World = GetWorld();
	if (SkydiveState == EBR_SkydiveState::Parachute)
	{
		if (LandPoseTime >= 0.0f)
		{
			return;
		}
		// Open animation first, then hang under the canopy.
		const UAnimSequenceBase* Open = ParachuteOpenAnim.Get();
		const float OpenLen = Open ? Open->GetPlayLength() : 0.0f;
		if (World && World->GetTimeSeconds() - StateStartTime > OpenLen - 0.25f && ActiveLoopAnim != ParachuteLoopAnim.Get())
		{
			PlayLoop(ParachuteLoopAnim, 0.3f);
		}
		return;
	}
	if (SkydiveState != EBR_SkydiveState::Freefall)
	{
		return;
	}
	const float Pitch = Character->GetBaseAimRotation().GetNormalized().Pitch;
	const float Dive = FMath::Clamp(FMath::GetRangePct(DivePitchRange, -Pitch), 0.0f, 1.0f);
	const FVector LocalVel = Character->GetActorRotation().UnrotateVector(Character->GetVelocity());
	const float Lateral = LocalVel.Y / FMath::Max(1.0f, FreefallHorizontalSpeed);
	TSoftObjectPtr<UAnimSequenceBase> Want = FreefallLoopAnim;
	if (Dive > 0.35f || LocalVel.X > FreefallHorizontalSpeed * 0.6f)
	{
		Want = Lateral < -0.35f ? DiveLeftAnim : (Lateral > 0.35f ? DiveRightAnim : DiveLoopAnim);
	}
	UAnimSequenceBase* WantSeq = Want.LoadSynchronous();
	if (WantSeq && WantSeq != ActiveLoopAnim)
	{
		PlayLoop(Want, 0.35f);
	}
}

void UBR_SkydiveComponent::StopLoop()
{
	if (!ActiveLoopMontage)
	{
		return;
	}
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->Montage_Stop(0.25f, ActiveLoopMontage);
		}
	}
	ActiveLoopMontage = nullptr;
	ActiveLoopAnim = nullptr;
}

void UBR_SkydiveComponent::UpdateHeightAboveGround()
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}
	const float TraceLength = 200000.0f;
	const FVector Start = Owner->GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, TraceLength);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRSkydiveHeight), false, Owner);
	HeightAboveGround = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) ? Hit.Distance : TraceLength;
}

void UBR_SkydiveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	EnsureInputBound();
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	TickAfterLanding(DeltaTime, Character);
	if (SkydiveState == EBR_SkydiveState::None)
	{
		return;
	}

	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move)
	{
		return;
	}

	UpdateHeightAboveGround();
	UpdateAirPose();

	if (SkydiveState == EBR_SkydiveState::Parachute && LandPoseTime < 0.0f && GetStateAge() > GetParachuteOpenLength())
	{
		const float Fall = FMath::Max(150.0f, -Move->Velocity.Z);
		const float Clearance = HeightAboveGround - Character->GetSimpleCollisionHalfHeight();
		if (Clearance / Fall < LandFoldLeadTime)
		{
			LandPoseTime = GetWorld()->GetTimeSeconds();
			PlayLandPose(Character);
		}
	}

	// Steep roofs / domes never count as walkable floor, so also end once the capsule is resting on something.
	const float HalfHeight = Character->GetSimpleCollisionHalfHeight();
	const bool bResting = HeightAboveGround < HalfHeight + 15.0f && Move->Velocity.Z > -150.0f;
	if (IsServer() && (Move->IsMovingOnGround() || Move->IsSwimming() || bResting))
	{
		EndSkydive();
		return;
	}

	if (SkydiveState == EBR_SkydiveState::Freefall && IsServer() && HeightAboveGround < AutoDeployHeight)
	{
		SetState(EBR_SkydiveState::Parachute);
		return;
	}

	UpdateFlight(DeltaTime, Character, Move);
	UpdateFreefallPose(DeltaTime, Character);
	UpdateParachuteVisual(DeltaTime, Character);
}

void UBR_SkydiveComponent::UpdateFreefallPose(float DeltaTime, const ACharacter* Character)
{
	if (SkydiveState != EBR_SkydiveState::Freefall || !Character || DeltaTime <= 0.0f)
	{
		return;
	}
	const float Yaw = Character->GetActorRotation().Yaw;
	YawRate = FMath::FInterpTo(YawRate, FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / DeltaTime, DeltaTime, 6.0f);
	LastYaw = Yaw;

	const float Pitch = Character->GetBaseAimRotation().GetNormalized().Pitch;
	const float Dive = FMath::Clamp(FMath::GetRangePct(DivePitchRange, -Pitch), 0.0f, 1.0f);
	const FVector LocalVel = Character->GetActorRotation().UnrotateVector(Character->GetVelocity());
	const float Lateral = FMath::Clamp(LocalVel.Y / FMath::Max(1.0f, FreefallHorizontalSpeed), -1.0f, 1.0f);
	const float Fwd = FMath::Clamp(LocalVel.X / FMath::Max(1.0f, FreefallHorizontalSpeed), -1.0f, 1.0f);

	const float TargetPitch = Dive * 18.0f + FMath::Max(Fwd, 0.0f) * 8.0f - FMath::Max(-Fwd, 0.0f) * 12.0f;
	const float TargetRoll = FMath::Clamp(Lateral * 16.0f + YawRate * 0.06f, -25.0f, 25.0f);
	BodyLean = FMath::FInterpTo(BodyLean, TargetPitch, DeltaTime, 3.0f);
	BodyRoll = FMath::FInterpTo(BodyRoll, TargetRoll, DeltaTime, 3.0f);
	ApplyBodyLean(Character, BodyLean, BodyRoll, 20.0f);
}

void UBR_SkydiveComponent::UpdateFlight(float DeltaTime, ACharacter* Character, UCharacterMovementComponent* Move)
{
	// Pawns with their own gait logic (ALS) rewrite these every frame.
	Move->AirControl = 1.0f;
	Move->GravityScale = 0.0f;
	// Body turns towards where the player looks at a capped rate instead of snapping with the mouse.
	Character->bUseControllerRotationYaw = false;
	Move->bOrientRotationToMovement = false;
	Move->bUseControllerDesiredRotation = true;
	Move->RotationRate = FRotator(0.f, SkydiveState == EBR_SkydiveState::Freefall ? 320.f : 200.f, 0.f);
	if (!Character->IsLocallyControlled() && !Character->HasAuthority())
	{
		return;
	}

	const FRotator Control = Character->GetControlRotation().GetNormalized();
	const FRotator YawRot(0.f, Control.Yaw, 0.f);
	const float MaxAccel = FMath::Max(1.0f, Move->GetMaxAcceleration());
	const FVector InputLocal = YawRot.UnrotateVector(Move->GetCurrentAcceleration() / MaxAccel);
	FlightInput = FVector2D(InputLocal.X, InputLocal.Y).GetClampedToMaxSize(1.0f);
	const float Fwd = FlightInput.X;

	float TargetFall;
	float Horizontal;
	if (SkydiveState == EBR_SkydiveState::Freefall)
	{
		// Belly-down is slow; nose towards the ground dives, W while diving pushes harder.
		float Dive = FMath::Clamp(FMath::GetRangePct(DivePitchRange, -Control.Pitch), 0.0f, 1.0f);
		Dive = FMath::Clamp(Dive * (1.0f + 0.35f * FMath::Max(Fwd, 0.0f)), 0.0f, 1.0f);
		TargetFall = FMath::Lerp(FreefallFallSpeed, FreefallDiveFallSpeed, FMath::Pow(Dive, 1.2f));
		Horizontal = FMath::Lerp(FreefallHorizontalSpeed, FreefallDiveHorizontalSpeed, Dive);
	}
	else
	{
		// Forward: lean in, nose to the ground, fast and steep. Back: flare, slow glide and sink.
		TargetFall = Fwd >= 0.0f ? FMath::Lerp(ParachuteFallSpeed, ParachuteFallRange.Y, Fwd) : FMath::Lerp(ParachuteFallSpeed, ParachuteFallRange.X, -Fwd);
		Horizontal = Fwd >= 0.0f ? FMath::Lerp(ParachuteGlideSpeed, ParachuteGlideRange.Y, Fwd) : FMath::Lerp(ParachuteGlideSpeed, ParachuteGlideRange.X, -Fwd);
		if (FlightInput.IsNearlyZero(0.05f))
		{
			// Hands off: the canopy glides on its own for a limited time, then just drifts down.
			IdleGlideUsed += DeltaTime;
			const float Budget = FMath::Max(0.1f, ParachuteIdleGlideTime);
			const float GlideLeft = 1.0f - FMath::Clamp((IdleGlideUsed - Budget * 0.7f) / (Budget * 0.3f), 0.0f, 1.0f);
			Horizontal = FMath::Lerp(ParachuteGlideRange.X * 0.5f, ParachuteGlideSpeed, GlideLeft);
			TargetFall = FMath::Lerp(ParachuteFallSpeed * 1.5f, ParachuteFallSpeed, GlideLeft);
			if (Character->IsLocallyControlled())
			{
				Character->AddMovementInput(YawRot.Vector(), 1.0f);
			}
		}
	}
	if (SkydiveState == EBR_SkydiveState::Freefall && Fwd < 0.0f)
	{
		Horizontal *= FMath::Lerp(1.0f, BackwardSpeedScale, -Fwd);
	}
	Move->MaxWalkSpeed = Horizontal;

	const UWorld* World = GetWorld();
	const float Age = World ? World->GetTimeSeconds() - StateStartTime : 10.0f;
	const float Vz = Move->Velocity.Z;
	const float Target = -TargetFall;
	const bool bSpeedingUp = Vz > Target;
	float Rate = bSpeedingUp ? 0.9f : 1.5f;
	float AccelCap = bSpeedingUp ? 2500.0f : 6000.0f;
	if (SkydiveState == EBR_SkydiveState::Parachute && Age < 1.5f)
	{
		Rate = 3.0f;
		AccelCap = 12000.0f;
	}
	const float Step = FMath::Clamp((Target - Vz) * FMath::Clamp(DeltaTime * Rate, 0.0f, 1.0f), -AccelCap * DeltaTime, AccelCap * DeltaTime);
	Move->Velocity.Z = Vz + Step;
}

void UBR_SkydiveComponent::UpdateParachuteVisual(float DeltaTime, const ACharacter* Character)
{
	if (!ParachuteActor || !Character)
	{
		return;
	}
	const UWorld* World = GetWorld();
	const float Age = World ? World->GetTimeSeconds() - StateStartTime : 10.0f;
	const float A = FMath::Clamp(Age / FMath::Max(0.05f, ParachuteOpenTime), 0.0f, 1.0f);
	// Ease-out with a small overshoot, so the canopy "pops" open.
	const float T = A - 1.0f;
	const float Open = 1.0f + 2.70158f * T * T * T + 1.70158f * T * T;
	const FVector Scale = ParachuteScale * FVector(FMath::Lerp(0.2f, 1.0f, Open), FMath::Lerp(0.2f, 1.0f, Open), FMath::Lerp(0.6f, 1.0f, Open));

	// Steering input is only known locally and on the server; other machines read it back from the drift.
	FVector2D Steer = FlightInput;
	if (!Character->IsLocallyControlled() && !Character->HasAuthority())
	{
		const FVector LocalVel = Character->GetActorRotation().UnrotateVector(Character->GetVelocity());
		Steer.X = FMath::Clamp((LocalVel.X - ParachuteGlideSpeed) / FMath::Max(1.0f, ParachuteGlideRange.Y - ParachuteGlideSpeed), -1.0f, 1.0f);
		Steer.Y = FMath::Clamp(LocalVel.Y / FMath::Max(1.0f, ParachuteGlideSpeed * 0.6f), -1.0f, 1.0f);
	}
	const float Roll = Steer.Y * ParachuteTiltAngle;
	const float Pitch = -Steer.X * ParachuteTiltAngle * 0.55f;
	if (DeltaTime > 0.0f)
	{
		BodyLean = FMath::FInterpTo(BodyLean, FMath::Max(Steer.X, 0.0f) * ParachuteLeanAngle - FMath::Max(-Steer.X, 0.0f) * 14.0f, DeltaTime, 3.5f);
		BodyRoll = FMath::FInterpTo(BodyRoll, Roll * 0.75f, DeltaTime, 3.5f);
		ChuteSway = FMath::RInterpTo(ChuteSway, FRotator(Pitch, 0.f, Roll), DeltaTime, 2.5f);
	}
	// The body hangs from the risers, so it swings around the hands.
	ApplyBodyLean(Character, BodyLean, BodyRoll, 150.0f);

	// Swing around the hands, not the chute root at the feet.
	const FVector Pivot(0.f, 0.f, 90.f);
	const FQuat Sway = ChuteSway.Quaternion();
	const FVector Location = Pivot + Sway.RotateVector(ParachuteOffset - Pivot);
	ParachuteActor->SetActorRelativeTransform(UBR_ItemTransforms::ParachuteOffset() * FTransform(Sway * ParachuteRotation.Quaternion(), Location, Scale));
}

void UBR_SkydiveComponent::ApplyBodyLean(const ACharacter* Character, float Degrees, float RollDegrees, float PivotZ)
{
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh)
	{
		return;
	}
	const bool bRest = FMath::IsNearlyZero(Degrees, 0.05f) && FMath::IsNearlyZero(RollDegrees, 0.05f);
	if (!bMeshLeanApplied)
	{
		if (bRest)
		{
			return;
		}
		SavedMeshRelative = Mesh->GetRelativeTransform();
		bMeshLeanApplied = true;
	}
	if (bRest)
	{
		Mesh->SetRelativeLocationAndRotation(SavedMeshRelative.GetLocation(), SavedMeshRelative.GetRotation());
		bMeshLeanApplied = false;
		return;
	}
	const FVector Pivot(0.f, 0.f, PivotZ);
	const FQuat Lean = FRotator(-Degrees, 0.f, RollDegrees).Quaternion();
	Mesh->SetRelativeLocationAndRotation(Pivot + Lean.RotateVector(SavedMeshRelative.GetLocation() - Pivot), Lean * SavedMeshRelative.GetRotation());
}

void UBR_SkydiveComponent::OnRep_SkydiveState(EBR_SkydiveState PreviousState)
{
	ApplyStateLocally(PreviousState);
}

void UBR_SkydiveComponent::OnRep_IsSkydiving()
{
}

void UBR_SkydiveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerController* PC = BoundController.Get())
	{
		if (SkydiveInput)
		{
			PC->PopInputComponent(SkydiveInput);
		}
	}
	BoundController.Reset();
	if (ParachuteActor)
	{
		ParachuteActor->Destroy();
		ParachuteActor = nullptr;
	}
	if (AActor* Chute = ReleasedCanopy.Get())
	{
		Chute->Destroy();
	}
	if (AController* Controller = bLandLocked ? LandLockController.Get() : nullptr)
	{
		Controller->SetIgnoreMoveInput(false);
	}
	bLandLocked = false;
	Super::EndPlay(EndPlayReason);
}

void UBR_SkydiveComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_SkydiveComponent, SkydiveState);
	DOREPLIFETIME(UBR_SkydiveComponent, bIsSkydiving);
	DOREPLIFETIME(UBR_SkydiveComponent, bFollowLeader);
}
