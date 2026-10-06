#include "Components/MTPSFGrenadeTrajectoryComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

UMTPSFGrenadeTrajectoryComponent::UMTPSFGrenadeTrajectoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UMTPSFGrenadeTrajectoryComponent::ResolveLaunchTransform(FTransform& OutWorldXform) const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	USkeletalMeshComponent* Mesh = MeshOverride.Get();
	if (!Mesh)
	{
		if (ACharacter* Char = Cast<ACharacter>(Owner))
		{
			Mesh = Char->GetMesh();
		}
	}

	if (Mesh && !LaunchSocketName.IsNone())
	{
		OutWorldXform = Mesh->GetSocketTransform(LaunchSocketName, ERelativeTransformSpace::RTS_World);
		return true;
	}

	OutWorldXform = Owner->GetActorTransform();
	return true;
}

bool UMTPSFGrenadeTrajectoryComponent::PredictGrenadePath(
	FVector& OutLaunchVelocity,
	TArray<FVector>& OutPathPoints,
	FHitResult& OutHit) const
{
	OutPathPoints.Reset();
	OutLaunchVelocity = FVector::ZeroVector;

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	FTransform StartXform;
	if (!ResolveLaunchTransform(StartXform))
	{
		return false;
	}

	const FVector StartLoc = StartXform.GetLocation();
	FRotator AimRot = Owner->GetActorRotation();
	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		if (AController* C = Pawn->GetController())
		{
			AimRot = C->GetControlRotation();
		}
	}

	OutLaunchVelocity = AimRot.Vector() * ThrowSpeed;

	TArray<AActor*> Ignore;
	Ignore.Add(Owner);

	const EDrawDebugTrace::Type DebugType =
		bDrawDebugTrace ? EDrawDebugTrace::Type::ForDuration : EDrawDebugTrace::Type::None;

	FVector LastPos;
	const bool bHit = UGameplayStatics::Blueprint_PredictProjectilePath_ByTraceChannel(
		Owner,
		OutHit,
		OutPathPoints,
		LastPos,
		StartLoc,
		OutLaunchVelocity,
		true,
		ProjectileRadius,
		TraceChannel,
		bTraceComplex,
		Ignore,
		DebugType,
		DebugDrawTimeSeconds,
		SimFrequency,
		MaxSimTime,
		0.f);

	return bHit || OutPathPoints.Num() > 0;
}
