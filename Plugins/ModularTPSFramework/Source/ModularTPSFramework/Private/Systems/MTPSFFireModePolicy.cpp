#include "Systems/MTPSFFireModePolicy.h"

#include "Actors/MTPSFBulletBase.h"
#include "Data/DA_WeaponBehaviorConfig.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/MTPSFDamageReceiverInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void UMTPSFFireModePolicy::InitializePolicy_Implementation(UDA_WeaponBehaviorConfig* InBehaviorConfig)
{
	BehaviorConfig = InBehaviorConfig;
}

bool UMTPSFFireModePolicy::CanFire_Implementation(const FMTPSFShotRequest& ShotRequest) const
{
	return ShotRequest.InstigatorActor != nullptr && ShotRequest.Range > 0.0f && !ShotRequest.ShotDirection.IsNearlyZero();
}

void UMTPSFFireModePolicy::ExecuteFire_Implementation(const FMTPSFShotRequest& ShotRequest, FMTPSFShotResult& OutResult)
{
	OutResult.bFired = CanFire(ShotRequest);
	OutResult.bHitBlocking = false;
}

float UMTPSFFireModePolicy::ResolveDamageForHit(const FMTPSFShotRequest& ShotRequest, const FHitResult& HitResult) const
{
	float Damage = ShotRequest.Damage;
	if (HitResult.BoneName == TEXT("head") || HitResult.BoneName == TEXT("Head"))
	{
		Damage *= FMath::Max(1.0f, ShotRequest.HeadshotMultiplier);
	}

	return Damage;
}

AController* UMTPSFFireModePolicy::ResolveInstigatorController(const FMTPSFShotRequest& ShotRequest) const
{
	if (const APawn* PawnInstigator = Cast<APawn>(ShotRequest.InstigatorActor))
	{
		return PawnInstigator->GetController();
	}

	return nullptr;
}

float UMTPSFFireModePolicy::DispatchConfiguredDamage(const FMTPSFShotRequest& ShotRequest, const FHitResult& HitResult) const
{
	const float EffectiveDamage = ResolveDamageForHit(ShotRequest, HitResult);
	AActor* HitActor = HitResult.GetActor();
	float TotalAppliedDamage = 0.0f;

	if (ShotRequest.bDispatchInterfaceDamage && HitActor && HitActor->GetClass()->ImplementsInterface(UMTPSFDamageReceiverInterface::StaticClass()))
	{
		if (IMTPSFDamageReceiverInterface::Execute_CanReceiveWeaponDamage(HitActor, ShotRequest.DamageTypeId))
		{
			const float AppliedDamage = IMTPSFDamageReceiverInterface::Execute_ReceiveWeaponDamage(
				HitActor,
				EffectiveDamage,
				HitResult,
				ShotRequest.InstigatorActor,
				ShotRequest.DamageTypeId);
			TotalAppliedDamage += FMath::Max(0.0f, AppliedDamage);
		}
	}

	if (ShotRequest.EngineDamageMode == EMTPSFEngineDamageMode::None)
	{
		return TotalAppliedDamage;
	}

	TSubclassOf<UDamageType> DamageTypeClass = UDamageType::StaticClass();
	if (!ShotRequest.EngineDamageTypeClass.IsNull())
	{
		if (UClass* LoadedDamageTypeClass = ShotRequest.EngineDamageTypeClass.LoadSynchronous())
		{
			if (LoadedDamageTypeClass->IsChildOf(UDamageType::StaticClass()))
			{
				DamageTypeClass = LoadedDamageTypeClass;
			}
		}
	}

	AController* EventInstigator = ResolveInstigatorController(ShotRequest);

	switch (ShotRequest.EngineDamageMode)
	{
	case EMTPSFEngineDamageMode::AnyDamage:
		if (HitActor)
		{
			TotalAppliedDamage += UGameplayStatics::ApplyDamage(HitActor, EffectiveDamage, EventInstigator, ShotRequest.InstigatorActor, DamageTypeClass);
		}
		break;
	case EMTPSFEngineDamageMode::PointDamage:
		if (HitActor)
		{
			const FVector ShotDir = (HitResult.TraceEnd - HitResult.TraceStart).GetSafeNormal();
			TotalAppliedDamage += UGameplayStatics::ApplyPointDamage(
				HitActor,
				EffectiveDamage,
				ShotDir.IsNearlyZero() ? ShotRequest.ShotDirection.GetSafeNormal() : ShotDir,
				HitResult,
				EventInstigator,
				ShotRequest.InstigatorActor,
				DamageTypeClass);
		}
		break;
	case EMTPSFEngineDamageMode::RadialDamage:
		{
			const FVector DamageOrigin = HitResult.ImpactPoint.IsNearlyZero() ? HitResult.Location : HitResult.ImpactPoint;
			TArray<AActor*> IgnoreActors;
			for (AActor* IgnoredActor : ShotRequest.ActorsToIgnore)
			{
				if (IgnoredActor)
				{
					IgnoreActors.Add(IgnoredActor);
				}
			}

			const bool bAnyDamaged = UGameplayStatics::ApplyRadialDamageWithFalloff(
				this,
				EffectiveDamage,
				FMath::Max(0.0f, ShotRequest.RadialMinimumDamage),
				DamageOrigin,
				FMath::Max(0.0f, ShotRequest.RadialInnerRadius),
				FMath::Max(FMath::Max(0.0f, ShotRequest.RadialInnerRadius), ShotRequest.RadialOuterRadius),
				FMath::Max(0.0f, ShotRequest.RadialDamageFalloff),
				DamageTypeClass,
				IgnoreActors,
				ShotRequest.InstigatorActor,
				EventInstigator,
				ShotRequest.TraceChannel);

			if (bAnyDamaged)
			{
				TotalAppliedDamage += EffectiveDamage;
			}
		}
		break;
	default:
		break;
	}

	return TotalAppliedDamage;
}

void UMTPSFFireModePolicy_Hitscan::ExecuteFire_Implementation(const FMTPSFShotRequest& ShotRequest, FMTPSFShotResult& OutResult)
{
	if (!CanFire(ShotRequest))
	{
		OutResult.bFired = false;
		return;
	}

	UWorld* World = ShotRequest.InstigatorActor ? ShotRequest.InstigatorActor->GetWorld() : nullptr;
	if (!World)
	{
		OutResult.bFired = false;
		return;
	}

	OutResult = FMTPSFShotResult();
	OutResult.bFired = true;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MTPSFHitscanTrace), true, ShotRequest.InstigatorActor);
	QueryParams.bReturnPhysicalMaterial = false;

	for (AActor* IgnoredActor : ShotRequest.ActorsToIgnore)
	{
		if (IgnoredActor)
		{
			QueryParams.AddIgnoredActor(IgnoredActor);
		}
	}

	const int32 PelletCount = FMath::Max(1, ShotRequest.Pellets);
	const float SpreadRadians = FMath::DegreesToRadians(FMath::Max(0.0f, ShotRequest.SpreadAngleDegrees));
	const FVector BaseDirection = ShotRequest.ShotDirection.GetSafeNormal();

	for (int32 PelletIndex = 0; PelletIndex < PelletCount; ++PelletIndex)
	{
		const FVector PelletDirection = (SpreadRadians > 0.0f) ? FMath::VRandCone(BaseDirection, SpreadRadians) : BaseDirection;
		const FVector TraceEnd = ShotRequest.TraceStart + (PelletDirection * ShotRequest.Range);

		FHitResult HitResult;
		const bool bBlockingHit = World->LineTraceSingleByChannel(HitResult, ShotRequest.TraceStart, TraceEnd, ShotRequest.TraceChannel, QueryParams);
		if (!bBlockingHit)
		{
			continue;
		}

		OutResult.bHitBlocking = true;
		OutResult.HitResults.Add(HitResult);

		OutResult.TotalDamageApplied += DispatchConfiguredDamage(ShotRequest, HitResult);
	}
}

void UMTPSFFireModePolicy_Projectile::ExecuteFire_Implementation(const FMTPSFShotRequest& ShotRequest, FMTPSFShotResult& OutResult)
{
	if (!CanFire(ShotRequest))
	{
		OutResult.bFired = false;
		return;
	}

	UWorld* World = ShotRequest.InstigatorActor ? ShotRequest.InstigatorActor->GetWorld() : nullptr;
	if (!World)
	{
		OutResult.bFired = false;
		return;
	}

	UClass* ProjectileClass = ShotRequest.ProjectileClass.LoadSynchronous();
	if (!ProjectileClass)
	{
		OutResult.bFired = false;
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = ShotRequest.InstigatorActor;
	SpawnParams.Instigator = Cast<APawn>(ShotRequest.InstigatorActor);
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FTransform SpawnTransform(FRotationMatrix::MakeFromX(ShotRequest.ShotDirection).ToQuat(), ShotRequest.TraceStart);
	AActor* SpawnedProjectile = World->SpawnActor<AActor>(ProjectileClass, SpawnTransform, SpawnParams);
	if (!SpawnedProjectile)
	{
		OutResult.bFired = false;
		return;
	}

	OutResult = FMTPSFShotResult();
	OutResult.bFired = true;
	OutResult.SpawnedActor = SpawnedProjectile;

	if (AMTPSFBulletBase* BulletActor = Cast<AMTPSFBulletBase>(SpawnedProjectile))
	{
		BulletActor->InitializeBulletFromShotRequest(ShotRequest);
		return;
	}

	if (UProjectileMovementComponent* ProjectileMovement = SpawnedProjectile->FindComponentByClass<UProjectileMovementComponent>())
	{
		const FVector Velocity = ShotRequest.ShotDirection.GetSafeNormal() * FMath::Max(0.0f, ShotRequest.ProjectileInitialSpeed);
		ProjectileMovement->Velocity = Velocity;
	}
}
