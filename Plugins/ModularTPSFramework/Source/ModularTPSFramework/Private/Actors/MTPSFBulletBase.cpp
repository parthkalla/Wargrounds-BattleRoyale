#include "Actors/MTPSFBulletBase.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Interfaces/MTPSFDamageReceiverInterface.h"
#include "Kismet/GameplayStatics.h"

AMTPSFBulletBase::AMTPSFBulletBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);
	bAlwaysRelevant = true;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(CollisionComponent);
	CollisionComponent->InitSphereRadius(4.0f);
	CollisionComponent->SetCollisionProfileName(TEXT("Projectile"));
	CollisionComponent->SetNotifyRigidBodyCollision(true);
	CollisionComponent->SetGenerateOverlapEvents(true);

	VisualMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMeshComponent->SetupAttachment(CollisionComponent);
	VisualMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMeshComponent->SetRelativeScale3D(FVector(0.06f, 0.06f, 0.06f));

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 3000.0f;
	ProjectileMovement->MaxSpeed = 3000.0f;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;

	InitialLifeSpan = 4.0f;
}

void AMTPSFBulletBase::BeginPlay()
{
	Super::BeginPlay();

	InitialLifeSpan = InitialLifeSpanSeconds;
	if (CollisionComponent)
	{
		CollisionComponent->OnComponentHit.AddDynamic(this, &AMTPSFBulletBase::HandleBulletHit);
	}
}

void AMTPSFBulletBase::InitializeBullet(const FVector& Direction, const float InitialSpeed, const float InDamage, const float InHeadshotMultiplier, const FName InDamageTypeId, AActor* InDamageInstigator)
{
	DamageInstigatorActor = InDamageInstigator;
	BulletDamage = InDamage;
	HeadshotMultiplier = InHeadshotMultiplier;
	DamageTypeId = InDamageTypeId;

	const FVector SafeDirection = Direction.GetSafeNormal();
	if (ProjectileMovement)
	{
		const float Speed = FMath::Max(0.0f, InitialSpeed);
		ProjectileMovement->InitialSpeed = Speed;
		ProjectileMovement->MaxSpeed = Speed;
		ProjectileMovement->Velocity = SafeDirection * Speed;
	}

	if (!SafeDirection.IsNearlyZero())
	{
		SetActorRotation(SafeDirection.Rotation());
	}

	BP_OnBulletInitialized(SafeDirection, FMath::Max(0.0f, InitialSpeed));
}

void AMTPSFBulletBase::InitializeBulletFromShotRequest(const FMTPSFShotRequest& ShotRequest)
{
	bDispatchInterfaceDamage = ShotRequest.bDispatchInterfaceDamage;
	EngineDamageMode = ShotRequest.EngineDamageMode;
	EngineDamageTypeClass = ShotRequest.EngineDamageTypeClass;
	RadialInnerRadius = ShotRequest.RadialInnerRadius;
	RadialOuterRadius = ShotRequest.RadialOuterRadius;
	RadialMinimumDamage = ShotRequest.RadialMinimumDamage;
	RadialDamageFalloff = ShotRequest.RadialDamageFalloff;

	InitializeBullet(
		ShotRequest.ShotDirection,
		ShotRequest.ProjectileInitialSpeed,
		ShotRequest.Damage,
		ShotRequest.HeadshotMultiplier,
		ShotRequest.DamageTypeId,
		ShotRequest.InstigatorActor);
}

bool AMTPSFBulletBase::GetLastHitTrace(FHitResult& OutHitTrace) const
{
	if (!bHasLastHitTrace)
	{
		return false;
	}

	OutHitTrace = LastHitTrace;
	return true;
}

float AMTPSFBulletBase::DispatchConfiguredDamage(const FHitResult& HitResult)
{
	AActor* HitActor = HitResult.GetActor();
	const AActor* InstigatorActor = DamageInstigatorActor.Get();

	float EffectiveDamage = BulletDamage;
	if (HitResult.BoneName == TEXT("head") || HitResult.BoneName == TEXT("Head"))
	{
		EffectiveDamage *= FMath::Max(1.0f, HeadshotMultiplier);
	}

	float TotalAppliedDamage = 0.0f;
	if (bDispatchInterfaceDamage && HitActor && HitActor->GetClass()->ImplementsInterface(UMTPSFDamageReceiverInterface::StaticClass()))
	{
		if (IMTPSFDamageReceiverInterface::Execute_CanReceiveWeaponDamage(HitActor, DamageTypeId))
		{
			const float AppliedDamage = IMTPSFDamageReceiverInterface::Execute_ReceiveWeaponDamage(
				HitActor,
				EffectiveDamage,
				HitResult,
				DamageInstigatorActor.Get(),
				DamageTypeId);
			TotalAppliedDamage += FMath::Max(0.0f, AppliedDamage);
		}
	}

	if (EngineDamageMode == EMTPSFEngineDamageMode::None)
	{
		return TotalAppliedDamage;
	}

	TSubclassOf<UDamageType> DamageTypeClass = UDamageType::StaticClass();
	if (!EngineDamageTypeClass.IsNull())
	{
		if (UClass* LoadedDamageTypeClass = EngineDamageTypeClass.LoadSynchronous())
		{
			if (LoadedDamageTypeClass->IsChildOf(UDamageType::StaticClass()))
			{
				DamageTypeClass = LoadedDamageTypeClass;
			}
		}
	}

	AController* EventInstigator = nullptr;
	if (const APawn* InstigatorPawn = Cast<APawn>(InstigatorActor))
	{
		EventInstigator = InstigatorPawn->GetController();
	}

	switch (EngineDamageMode)
	{
	case EMTPSFEngineDamageMode::AnyDamage:
		if (HitActor)
		{
			TotalAppliedDamage += UGameplayStatics::ApplyDamage(HitActor, EffectiveDamage, EventInstigator, DamageInstigatorActor.Get(), DamageTypeClass);
		}
		break;
	case EMTPSFEngineDamageMode::PointDamage:
		if (HitActor)
		{
			TotalAppliedDamage += UGameplayStatics::ApplyPointDamage(
				HitActor,
				EffectiveDamage,
				GetActorForwardVector(),
				HitResult,
				EventInstigator,
				DamageInstigatorActor.Get(),
				DamageTypeClass);
		}
		break;
	case EMTPSFEngineDamageMode::RadialDamage:
		{
			const FVector DamageOrigin = HitResult.ImpactPoint.IsNearlyZero() ? GetActorLocation() : FVector(HitResult.ImpactPoint);
			TArray<AActor*> IgnoreActors;
			IgnoreActors.Add(this);
			if (DamageInstigatorActor.IsValid())
			{
				IgnoreActors.Add(DamageInstigatorActor.Get());
			}

			const bool bAnyDamaged = UGameplayStatics::ApplyRadialDamageWithFalloff(
				this,
				EffectiveDamage,
				FMath::Max(0.0f, RadialMinimumDamage),
				DamageOrigin,
				FMath::Max(0.0f, RadialInnerRadius),
				FMath::Max(FMath::Max(0.0f, RadialInnerRadius), RadialOuterRadius),
				FMath::Max(0.0f, RadialDamageFalloff),
				DamageTypeClass,
				IgnoreActors,
				DamageInstigatorActor.Get(),
				EventInstigator,
				ECC_Visibility);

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

void AMTPSFBulletBase::HandleBulletHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& HitResult)
{
	if (!OtherActor || OtherActor == GetOwner())
	{
		return;
	}

	bHasLastHitTrace = true;
	LastHitTrace = HitResult;
	OnBulletHitTrace.Broadcast(HitResult);
	BP_OnBulletImpact(HitResult);

	if (!HasAuthority())
	{
		return;
	}

	DispatchConfiguredDamage(HitResult);

	if (bDestroyOnImpact)
	{
		Destroy();
	}
}
