#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Shared/BR_Types.h"
#include "BR_AnimInstance.generated.h"

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API UBR_AnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Animation")
	void PlayMontageEntry(const FBR_AnimationEntry& Entry);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Animation")
	void PlaySequenceEntry(const FBR_AnimationEntry& Entry);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Animation")
	TObjectPtr<UAnimSequence> WalkAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Animation")
	TObjectPtr<UAnimSequence> RunAnimation;
};
