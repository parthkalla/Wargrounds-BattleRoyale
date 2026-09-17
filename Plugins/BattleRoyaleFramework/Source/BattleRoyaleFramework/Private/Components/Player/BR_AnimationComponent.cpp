#include "Components/Player/BR_AnimationComponent.h"
#include "Animations/BR_AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"

UBR_AnimationComponent::UBR_AnimationComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

bool UBR_AnimationComponent::PlayAnimation(EBR_AnimationType Type)
{
	if (IsServer())
	{
		const FBR_AnimationEntry* Entry = AnimationMap.Find(Type);
		if (!Entry)
		{
			return false;
		}
		if (UBR_AnimInstance* Anim = GetBRAnimInstance())
		{
			if (!Entry->AnimationMontage.IsNull())
			{
				Anim->PlayMontageEntry(*Entry);
			}
			else
			{
				Anim->PlaySequenceEntry(*Entry);
			}
			return true;
		}
		return false;
	}

	if (IsLocallyControlled())
	{
		ServerPlayAnimation(Type);
		return true;
	}
	return false;
}

void UBR_AnimationComponent::ServerPlayAnimation_Implementation(EBR_AnimationType Type)
{
	PlayAnimation(Type);
}

bool UBR_AnimationComponent::ServerPlayAnimation_Validate(EBR_AnimationType Type)
{
	return true;
}

UBR_AnimInstance* UBR_AnimationComponent::GetBRAnimInstance() const
{
	if (AActor* Owner = GetOwner())
	{
		if (USkeletalMeshComponent* Mesh = Owner->FindComponentByClass<USkeletalMeshComponent>())
		{
			return Cast<UBR_AnimInstance>(Mesh->GetAnimInstance());
		}
	}
	return nullptr;
}
