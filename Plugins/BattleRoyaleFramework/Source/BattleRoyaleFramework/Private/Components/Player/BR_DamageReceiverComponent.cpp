#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Net/UnrealNetwork.h"

UBR_DamageReceiverComponent::UBR_DamageReceiverComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_DamageReceiverComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IsServer())
	{
		Health = MaxHealth;
	}
}

void UBR_DamageReceiverComponent::ReceiveDamage(float DamageAmount, const FVector& DamageDirection, bool bCanRevive)
{
	if (!IsServer() || bIsDead || DamageAmount <= 0.0f)
	{
		return;
	}

	OnDamaged.Broadcast(DamageAmount, nullptr);
	ApplyDamageInternal(DamageAmount, bCanRevive);
}

void UBR_DamageReceiverComponent::ApplyDamageInternal(float DamageAmount, bool bCanRevive)
{
	float Remaining = DamageAmount;
	if (Shield > 0.0f)
	{
		const float Absorbed = FMath::Min(Shield, Remaining);
		Shield -= Absorbed;
		Remaining -= Absorbed;
	}

	if (Remaining > 0.0f)
	{
		Health = FMath::Max(0.0f, Health - Remaining);
	}

	if (Health <= 0.0f)
	{
		if (bCanRevive && !bIsKnocked)
		{
			bIsKnocked = true;
			Health = 0.0f;
		}
		else
		{
			bIsDead = true;
			bIsKnocked = false;
			bIsBeingRevived = false;
			OnEliminated.Broadcast(GetOwningPlayerState());
		}
	}
}

void UBR_DamageReceiverComponent::StartRevive()
{
	if (IsServer() && bIsKnocked && !bIsDead)
	{
		bIsBeingRevived = true;
	}
}

void UBR_DamageReceiverComponent::CompleteRevive()
{
	if (!IsServer() || !bIsBeingRevived)
	{
		return;
	}
	bIsBeingRevived = false;
	bIsKnocked = false;
	Health = MaxHealth * 0.5f;
}

void UBR_DamageReceiverComponent::CancelRevive()
{
	if (IsServer())
	{
		bIsBeingRevived = false;
	}
}

void UBR_DamageReceiverComponent::OnRep_Health() {}
void UBR_DamageReceiverComponent::OnRep_Shield() {}
void UBR_DamageReceiverComponent::OnRep_IsKnocked() {}
void UBR_DamageReceiverComponent::OnRep_IsDead() {}

void UBR_DamageReceiverComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_DamageReceiverComponent, Health);
	DOREPLIFETIME(UBR_DamageReceiverComponent, Shield);
	DOREPLIFETIME(UBR_DamageReceiverComponent, bIsKnocked);
	DOREPLIFETIME(UBR_DamageReceiverComponent, bIsDead);
	DOREPLIFETIME(UBR_DamageReceiverComponent, bIsBeingRevived);
}
