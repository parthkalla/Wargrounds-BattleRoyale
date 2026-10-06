#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSFGrenadeTrajectoryComponent.generated.h"

class USkeletalMeshComponent;

/**
 * Predicts a ballistic arc for grenade throws (hold-to-preview). Uses the same simulation as gameplay projectile prediction.
 * Attach to Character/Pawn; reads control rotation + optional hand socket for start position.
 */
UCLASS(ClassGroup = (ModularTPS), BlueprintType, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFGrenadeTrajectoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSFGrenadeTrajectoryComponent();

	/** Mesh used for socket lookup; if null, uses owner Character mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory")
	TObjectPtr<USkeletalMeshComponent> MeshOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory")
	FName LaunchSocketName = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory", meta = (ClampMin = "0.0"))
	float ThrowSpeed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory", meta = (ClampMin = "0.0"))
	float ProjectileRadius = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory", meta = (ClampMin = "0.1"))
	float MaxSimTime = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory", meta = (ClampMin = "1.0"))
	float SimFrequency = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory")
	bool bTraceComplex = false;

	/** If true, draws path in world for a short time (debug / prototyping). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory|Debug")
	bool bDrawDebugTrace = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trajectory|Debug", meta = (ClampMin = "0.0", EditCondition = "bDrawDebugTrace"))
	float DebugDrawTimeSeconds = 0.5f;

	UFUNCTION(BlueprintCallable, Category = "Trajectory")
	bool PredictGrenadePath(FVector& OutLaunchVelocity, TArray<FVector>& OutPathPoints, FHitResult& OutHit) const;

protected:
	bool ResolveLaunchTransform(FTransform& OutWorldXform) const;
};
