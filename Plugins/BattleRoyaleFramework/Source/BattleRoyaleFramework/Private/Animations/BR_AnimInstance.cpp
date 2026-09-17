#include "Animations/BR_AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"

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
	// Sequences are typically driven by AnimBP state machines; keep soft-load hook for Blueprints.
	IdleAnimation = Entry.AnimationSequence.LoadSynchronous();
}
