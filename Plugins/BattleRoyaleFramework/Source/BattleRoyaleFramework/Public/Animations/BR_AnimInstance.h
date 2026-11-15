#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Shared/BR_Enums.h"
#include "Shared/BR_Types.h"
#include "BR_AnimInstance.generated.h"

class ABR_Character;

/**
 * Native AnimInstance for Battle Royale + GASP Motion Matching.
 * Parent class for Content/GASP/Player/ABP_Character_GASP (or ABP_BR_GASP_Loco).
 * Exposes locomotion fields the GASP AnimBP / PoseSearch choosers consume.
 */
UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API UBR_AnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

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

	// ---- GASP locomotion mirror (read by AnimBP / MM) ----

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	float Speed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	float GroundSpeed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FVector Acceleration = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FVector2D MovementInput = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bHasMovementInput = false;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsMovingOnGround = true;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsFalling = false;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsCrouching = false;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsSprinting = false;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bWantsToWalk = false;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsSkydiving = false;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	EBR_Gait Gait = EBR_Gait::Run;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	EBR_Stance Stance = EBR_Stance::Standing;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	EBR_LocoState LocoState = EBR_LocoState::Ground;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	float Direction = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FRotator ActorRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FRotator ControlRotation = FRotator::ZeroRotator;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	TWeakObjectPtr<ABR_Character> BRCharacter;
};
