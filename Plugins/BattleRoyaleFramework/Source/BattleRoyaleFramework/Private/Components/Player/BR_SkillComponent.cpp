#include "Components/Player/BR_SkillComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Data/DA_BR_Skill.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

UBR_SkillComponent::UBR_SkillComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UBR_SkillComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IsServer())
	{
		InitializeRuntimeStates();
	}
}

void UBR_SkillComponent::InitializeRuntimeStates()
{
	RuntimeStates.Reset();
	for (const TSoftObjectPtr<UDA_BR_Skill>& Definition : SkillDefinitions)
	{
		UDA_BR_Skill* Skill = Definition.LoadSynchronous();
		FBRSkillRuntimeState& State = RuntimeStates.AddDefaulted_GetRef();
		if (Skill)
		{
			State.SkillId = Skill->SkillId;
			State.Charges = FMath::Clamp(Skill->StartingCharges, 0, Skill->MaxCharges);
		}
	}
}

int32 UBR_SkillComponent::FindSkillIndex(EBR_SkillSlot Slot) const
{
	for (int32 I = 0; I < SkillDefinitions.Num(); ++I)
	{
		if (const UDA_BR_Skill* Skill = SkillDefinitions[I].LoadSynchronous(); Skill && Skill->Slot == Slot)
		{
			return I;
		}
	}
	return INDEX_NONE;
}

UDA_BR_Skill* UBR_SkillComponent::LoadSkill(int32 Index) const
{
	return SkillDefinitions.IsValidIndex(Index) ? SkillDefinitions[Index].LoadSynchronous() : nullptr;
}

void UBR_SkillComponent::SelectSkillSlot(EBR_SkillSlot Slot)
{
	SelectedSlot = Slot;
}

bool UBR_SkillComponent::ActivateSelectedSkill()
{
	return ActivateSkill(SelectedSlot);
}

bool UBR_SkillComponent::ActivateSkill(EBR_SkillSlot Slot)
{
	if (IsServer())
	{
		ActivateSkillServer(Slot);
		return true;
	}
	if (IsLocallyControlled())
	{
		ServerActivateSkill(Slot);
	}
	return true;
}

void UBR_SkillComponent::ActivateSkillServer(EBR_SkillSlot Slot)
{
	const int32 Index = FindSkillIndex(Slot);
	if (Index == INDEX_NONE || !RuntimeStates.IsValidIndex(Index))
	{
		return;
	}
	UDA_BR_Skill* Skill = LoadSkill(Index);
	if (!Skill || !GetWorld())
	{
		return;
	}
	FBRSkillRuntimeState& State = RuntimeStates[Index];
	const float Now = GetWorld()->GetTimeSeconds();
	if (State.Charges <= 0 || Now < State.CooldownEndServerTime)
	{
		return;
	}

	if (Skill->Effect == EBR_SkillEffect::Dash)
	{
		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->AddImpulse(Character->GetActorForwardVector() * Skill->Magnitude, true);
			}
		}
	}
	else if (UBR_DamageReceiverComponent* Damage = GetOwner()->FindComponentByClass<UBR_DamageReceiverComponent>())
	{
		if (Skill->Effect == EBR_SkillEffect::HealSelf)
		{
			Damage->Health = FMath::Min(Damage->MaxHealth, Damage->Health + Skill->Magnitude);
		}
		else if (Skill->Effect == EBR_SkillEffect::ShieldSelf)
		{
			Damage->Shield = FMath::Min(Damage->MaxShield, Damage->Shield + Skill->Magnitude);
		}
	}

	State.Charges = FMath::Max(0, State.Charges - 1);
	State.CooldownEndServerTime = Now + Skill->CooldownSeconds;
}

void UBR_SkillComponent::ServerActivateSkill_Implementation(EBR_SkillSlot Slot)
{
	ActivateSkillServer(Slot);
}

bool UBR_SkillComponent::ServerActivateSkill_Validate(EBR_SkillSlot Slot)
{
	return Slot == EBR_SkillSlot::Primary || Slot == EBR_SkillSlot::Secondary || Slot == EBR_SkillSlot::Ultimate;
}

float UBR_SkillComponent::GetCooldownRemaining(EBR_SkillSlot Slot) const
{
	const int32 Index = FindSkillIndex(Slot);
	return RuntimeStates.IsValidIndex(Index) && GetWorld() ? FMath::Max(0.f, RuntimeStates[Index].CooldownEndServerTime - GetWorld()->GetTimeSeconds()) : 0.f;
}

int32 UBR_SkillComponent::GetCharges(EBR_SkillSlot Slot) const
{
	const int32 Index = FindSkillIndex(Slot);
	return RuntimeStates.IsValidIndex(Index) ? RuntimeStates[Index].Charges : 0;
}

void UBR_SkillComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_SkillComponent, SelectedSlot);
	DOREPLIFETIME(UBR_SkillComponent, RuntimeStates);
}
