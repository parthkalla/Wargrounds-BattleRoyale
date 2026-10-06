#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BR_TraversalComponent.generated.h"

class ACharacter;
class UAnimMontage;
class UAnimSequence;

UENUM()
enum class EBR_TraversalType : uint8
{
	None,
	Hurdle,
	Vault,
	Mantle,
	Climb,
};

/**
 * Hurdle, vault, mantle and high-ledge climb on the jump button. The obstacle is measured with traces, then the
 * capsule follows the clip's own root motion, stretched so the clip's hands and feet meet the real ledge.
 */
UCLASS(ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_TraversalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBR_TraversalComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Returns true when an obstacle was found and the move started (the caller should then skip its normal jump). */
	bool TryTraversal();
	bool IsTraversing() const { return Type != EBR_TraversalType::None; }

	/** Ledges higher than this above the feet are ignored. */
	UPROPERTY(EditAnywhere, Category = "Traversal")
	float MaxClimbHeight = 280.f;

	/** Obstacles at most this deep with floor behind them are vaulted rather than climbed onto. */
	UPROPERTY(EditAnywhere, Category = "Traversal")
	float MaxVaultDepth = 160.f;

	UPROPERTY(EditAnywhere, Category = "Traversal")
	float MaxVaultHeight = 180.f;

	UPROPERTY(EditAnywhere, Category = "Traversal")
	float ReachDistance = 160.f;

private:
	struct FClip
	{
		const TCHAR* Path;
		/** Fractions of the clip to play: start, end. */
		float From;
		float To;
		float Rate;
	};

	struct FObstacle
	{
		FVector WallPoint = FVector::ZeroVector;
		FVector Normal = FVector::ZeroVector;
		float TopZ = 0.f;
		float Height = 0.f;
		float Depth = 0.f;
		bool bRoomOnTop = false;
		bool bLanding = false;
		float LandZ = 0.f;
	};

	bool Measure(ACharacter* Character, FObstacle& Out) const;
	void Begin(ACharacter* Character, EBR_TraversalType InType, const FObstacle& Obs);
	void Finish(ACharacter* Character, bool bInterrupted);
	FVector ClipRoot(float Time) const;

	EBR_TraversalType Type = EBR_TraversalType::None;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> Seq;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> Montage;

	float T0 = 0.f;
	float T1 = 0.f;
	float Time = 0.f;
	float Rate = 1.f;
	FVector StartLoc = FVector::ZeroVector;
	FVector Fwd = FVector::ForwardVector;
	/** Root offset at T0 in clip space (Y forward, Z up). */
	FVector Root0 = FVector::ZeroVector;
	float ScaleF = 1.f;
	float ScaleZ = 1.f;
	/** Vault/hurdle: height change from take-off floor to landing floor, blended in over the second half. */
	float DropZ = 0.f;
	float ExitSpeed = 0.f;
	float SavedGravity = 1.f;
	uint8 SavedRootMode = 0;
};
