#include "Actors/MTPSFGrenadeBase.h"

#include "Data/DA_GrenadeDefinition.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"

AMTPSFGrenadeBase::AMTPSFGrenadeBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	CollisionComp->InitSphereRadius(8.f);
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComp->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComp->BodyInstance.SetObjectType(ECC_PhysicsBody);
	CollisionComp->CanCharacterStepUpOn = ECB_No;
	RootComponent = CollisionComp;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	MeshComp->SetupAttachment(CollisionComp);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMove = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMove"));
	ProjectileMove->UpdatedComponent = CollisionComp;
	ProjectileMove->bRotationFollowsVelocity = true;
	ProjectileMove->bShouldBounce = true;
	ProjectileMove->ProjectileGravityScale = 1.f;
}

void AMTPSFGrenadeBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMTPSFGrenadeBase, FuseSeconds);
	DOREPLIFETIME(AMTPSFGrenadeBase, DamageRadius);
	DOREPLIFETIME(AMTPSFGrenadeBase, BaseDamage);
	DOREPLIFETIME(AMTPSFGrenadeBase, DamageTypeClass);
}

void AMTPSFGrenadeBase::BeginPlay()
{
	Super::BeginPlay();
	ArmFuseTimer();
}

void AMTPSFGrenadeBase::ApplyDefinition(const UDA_GrenadeDefinition* Definition)
{
	if (!Definition)
	{
		return;
	}

	FuseSeconds = Definition->FuseSeconds;
	DamageRadius = Definition->DamageRadius;
	BaseDamage = Definition->BaseDamage;
	DamageTypeClass = Definition->DamageType;
	ExplosionFx = Definition->ExplosionFx;

	if (ProjectileMove)
	{
		ProjectileMove->ProjectileGravityScale = Definition->ProjectileGravityScale;
	}
}

void AMTPSFGrenadeBase::ArmFuseTimer()
{
	if (GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	const float Fuse = FMath::Max(0.05f, FuseSeconds);
	GetWorldTimerManager().SetTimer(FuseTimerHandle, this, &AMTPSFGrenadeBase::HandleFuseExpired, Fuse, false);
}

void AMTPSFGrenadeBase::HandleFuseExpired()
{
	Explode();
}

void AMTPSFGrenadeBase::Explode_Implementation()
{
	const FVector Loc = GetActorLocation();

	if (HasAuthority())
	{
		UGameplayStatics::ApplyRadialDamage(
			this,
			BaseDamage,
			Loc,
			DamageRadius,
			DamageTypeClass,
			TArray<AActor*>(),
			this,
			GetInstigatorController(),
			true,
			ECC_Visibility);
	}

	Multicast_PlayExplosionFx(Loc);

	if (HasAuthority())
	{
		Destroy();
	}
}

void AMTPSFGrenadeBase::Multicast_PlayExplosionFx_Implementation(const FVector Location)
{
	if (ExplosionFx.IsNull())
	{
		return;
	}

	UObject* Loaded = ExplosionFx.LoadSynchronous();
	if (!Loaded)
	{
		return;
	}

	if (UNiagaraSystem* NS = Cast<UNiagaraSystem>(Loaded))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), NS, Location);
	}
	else if (UParticleSystem* PS = Cast<UParticleSystem>(Loaded))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), PS, Location, FRotator::ZeroRotator, FVector::OneVector, true, EPSCPoolMethod::None, true);
	}
}
