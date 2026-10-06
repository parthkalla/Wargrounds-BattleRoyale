#include "Animations/BR_AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Game/BR_Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void UBR_AnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	BRCharacter = Cast<ABR_Character>(TryGetPawnOwner());
}

void UBR_AnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* Pawn = TryGetPawnOwner();
	if (!Pawn)
	{
		return;
	}

	if (!BRCharacter.IsValid())
	{
		BRCharacter = Cast<ABR_Character>(Pawn);
	}

	Velocity = Pawn->GetVelocity();
	GroundSpeed = Velocity.Size2D();
	Speed = Velocity.Size();
	ActorRotation = Pawn->GetActorRotation();

	if (AController* Controller = Pawn->GetController())
	{
		ControlRotation = Controller->GetControlRotation();
	}

	Direction = UKismetMathLibrary::NormalizedDeltaRotator(Velocity.ToOrientationRotator(), ActorRotation).Yaw;

	if (ABR_Character* Character = BRCharacter.Get())
	{
		MovementInput = Character->GetMoveInput();
		bHasMovementInput = !MovementInput.IsNearlyZero(0.01f);
		bIsSprinting = Character->IsSprinting();
		bWantsToWalk = Character->WantsToWalk();
		Gait = Character->GetGait();
		Stance = Character->GetStance();
		LocoState = Character->GetLocoState();
		Acceleration = Character->GetAcceleration();

		if (UBR_SkydiveComponent* Skydive = Character->SkydiveComponent)
		{
			bIsSkydiving = Skydive->bIsSkydiving;
		}

		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			bIsMovingOnGround = Move->IsMovingOnGround();
			bIsFalling = Move->IsFalling();
			bIsCrouching = Move->IsCrouching();
		}
	}
	else if (ACharacter* GenericCharacter = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* Move = GenericCharacter->GetCharacterMovement())
		{
			bIsMovingOnGround = Move->IsMovingOnGround();
			bIsFalling = Move->IsFalling();
			bIsCrouching = Move->IsCrouching();
			Acceleration = Move->GetCurrentAcceleration();
		}
	}
}

void UBR_AnimInstance::PlayMontageEntry(const FBR_AnimationEntry& Entry)
{
	if (UAnimMontage* Montage = Entry.AnimationMontage.LoadSynchronous())
	{
		Montage_Play(Montage, Entry.PlayRate);
		if (Entry.SectionName != NAME_None)
		{
			Montage_JumpToSection(Entry.SectionName, Montage);
		}
	}
}

void UBR_AnimInstance::PlaySequenceEntry(const FBR_AnimationEntry& Entry)
{
	IdleAnimation = Entry.AnimationSequence.LoadSynchronous();
}
