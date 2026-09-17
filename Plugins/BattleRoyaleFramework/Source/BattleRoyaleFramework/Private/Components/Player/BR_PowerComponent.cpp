#include "Components/Player/BR_PowerComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

UBR_PowerComponent::UBR_PowerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_PowerComponent::GrantPower(EBR_PowerType Power)
{
	if (IsServer())
	{
		ActivePower = Power;
	}
}

void UBR_PowerComponent::ActivatePower()
{
	if (IsServer())
	{
		ServerActivatePower_Implementation();
	}
	else if (IsLocallyControlled())
	{
		ServerActivatePower();
	}
}

void UBR_PowerComponent::ServerActivatePower_Implementation()
{
	if (ActivePower == EBR_PowerType::None || !GetWorld())
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < CooldownEndServerTime)
	{
		return;
	}

	switch (ActivePower)
	{
	case EBR_PowerType::Dash:
		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				Move->AddImpulse(Character->GetActorForwardVector() * DashStrength, true);
			}
		}
		break;
	case EBR_PowerType::ShieldBurst:
		if (UBR_DamageReceiverComponent* Damage = GetOwner()->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			Damage->Shield = FMath::Min(Damage->MaxShield, Damage->Shield + ShieldBurstAmount);
		}
		break;
	case EBR_PowerType::HealAura:
		if (UBR_DamageReceiverComponent* Damage = GetOwner()->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			Damage->Health = FMath::Min(Damage->MaxHealth, Damage->Health + HealAuraAmount);
		}
		break;
	default:
		break;
	}

	CooldownEndServerTime = Now + CooldownSeconds;
}

bool UBR_PowerComponent::ServerActivatePower_Validate()
{
	return true;
}

void UBR_PowerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_PowerComponent, ActivePower);
	DOREPLIFETIME(UBR_PowerComponent, CooldownEndServerTime);
}
