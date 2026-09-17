#include "Components/Player/BR_SkydiveComponent.h"
#include "Game/BR_PlayerState.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

UBR_SkydiveComponent::UBR_SkydiveComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UBR_SkydiveComponent::BeginSkydive()
{
	if (!IsServer())
	{
		return;
	}

	bIsSkydiving = true;
	SetComponentTickEnabled(true);

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Character->SetActorEnableCollision(true);
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->SetMovementMode(MOVE_Falling);
			Move->GravityScale = GravityScale;
		}
	}
}

void UBR_SkydiveComponent::EndSkydive()
{
	if (!IsServer())
	{
		return;
	}

	bIsSkydiving = false;
	SetComponentTickEnabled(false);

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->GravityScale = 1.0f;
		}
	}

	if (ABR_PlayerState* PS = Cast<ABR_PlayerState>(GetOwningPlayerState()))
	{
		PS->bHasLanded = true;
	}
}

void UBR_SkydiveComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bIsSkydiving)
	{
		return;
	}

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (Character->GetCharacterMovement() && Character->GetCharacterMovement()->IsMovingOnGround())
		{
			EndSkydive();
		}
	}
}

void UBR_SkydiveComponent::OnRep_IsSkydiving()
{
	SetComponentTickEnabled(bIsSkydiving);
}

void UBR_SkydiveComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_SkydiveComponent, bIsSkydiving);
}
