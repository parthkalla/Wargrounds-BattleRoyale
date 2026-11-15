#include "Weapons/BR_Grenade.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Game/BR_Fx.h"
#include "Items/BR_BackpackComponent.h"
#include "Items/BR_ItemTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "Audio/BR_Audio.h"
#include "Vehicles/BR_VehicleBase.h"

namespace BRNadeFx
{
	const TCHAR* Explosion = TEXT("/Game/Assets/Particles/Particles/P_BombingArea_Blast1.P_BombingArea_Blast1");
	const TCHAR* Fragments = TEXT("/Game/Assets/Particles/Particles/P_BombingArea_Fragmentation.P_BombingArea_Fragmentation");
	const TCHAR* ExplosionSmoke = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Explosion/P_Explosion_Smoke.P_Explosion_Smoke");
	const TCHAR* FireSmall = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Fire/P_Fire_Small.P_Fire_Small");
	const TCHAR* FireBig = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Fire/P_Fire_Big.P_Fire_Big");
	const TCHAR* SmokeCloud = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Smoke/P_Smoke_D.P_Smoke_D");
	const TCHAR* SmokeColumn = TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Smoke/P_Smoke_F.P_Smoke_F");
	const TCHAR* ExplosionSound = TEXT("/Game/StarterContent/Audio/Explosion_Cue.Explosion_Cue");
	const TCHAR* GlassSound = TEXT("/Game/DEFINITIVE_FPS_KIT/NPC/Zombies/Perks/Perk_Bottle/Sound/break.break");
	const TCHAR* BounceSound = TEXT("/Game/DEFINITIVE_FPS_KIT/Weapons/Common/Sounds/Shell_Impact/Bullet_Bounce_03.Bullet_Bounce_03");
}

static TAutoConsoleVariable<float> CVarBRNadeFxScale(TEXT("BR.NadeFxScale"), 1.f, TEXT("Scale multiplier for grenade burst effects."));
static TAutoConsoleVariable<float> CVarBRNadeSmokeScale(TEXT("BR.NadeSmokeScale"), 2.2f, TEXT("Scale of each smoke grenade puff emitter."));
static TAutoConsoleVariable<float> CVarBRNadeFireScale(TEXT("BR.NadeFireScale"), 1.f, TEXT("Scale of each molotov fire emitter."));
static TAutoConsoleVariable<float> CVarBRNadeBoomScale(TEXT("BR.NadeBoomScale"), 0.7f, TEXT("Scale of the frag explosion emitter."));

namespace BRNades
{
	void GetAssetPaths(TArray<FSoftObjectPath>& Out)
	{
		for (const TCHAR* P : { BRNadeFx::Explosion, BRNadeFx::Fragments, BRNadeFx::ExplosionSmoke, BRNadeFx::FireSmall, BRNadeFx::FireBig, BRNadeFx::SmokeCloud,
			BRNadeFx::SmokeColumn, BRNadeFx::ExplosionSound, BRNadeFx::GlassSound, BRNadeFx::BounceSound })
		{
			Out.AddUnique(FSoftObjectPath(P));
		}
	}

	EBR_NadeType TypeOf(int32 Item)
	{
		const FBR_ItemSpec* Spec = BRItems::Get(Item);
		if (!Spec || !Spec->IsThrowable())
		{
			return EBR_NadeType::None;
		}
		if (Spec->Id == FName(TEXT("FragGrenade")))
		{
			return EBR_NadeType::Frag;
		}
		if (Spec->Id == FName(TEXT("Molotov")))
		{
			return EBR_NadeType::Molotov;
		}
		return EBR_NadeType::Smoke;
	}
}

ABR_Grenade::ABR_Grenade()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(30.f);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(5.f);
	Collision->SetCollisionProfileName(TEXT("Projectile"));
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Collision->SetCanEverAffectNavigation(false);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(true);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.3f;
	Movement->Friction = 0.45f;
	Movement->BounceVelocityStopSimulatingThreshold = 35.f;
	Movement->bRotationFollowsVelocity = false;
	Movement->ProjectileGravityScale = 1.f;
	Movement->InitialSpeed = 0.f;
	Movement->MaxSpeed = 4000.f;
	Movement->bAutoActivate = false;
}

void ABR_Grenade::Init(int32 InItem, const FVector& Velocity, float CookTime)
{
	Item = InItem;
	Movement->Velocity = Velocity;
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	switch (GetType())
	{
	case EBR_NadeType::Frag:  DetonateTime = Now + FMath::Max(0.05f, BRNades::FragFuse - CookTime); break;
	case EBR_NadeType::Smoke: DetonateTime = Now + BRNades::SmokeFuse; break;
	default:                  DetonateTime = Now + 12.0; break;
	}
	RefreshMesh();
}

void ABR_Grenade::BeginPlay()
{
	Super::BeginPlay();
	RefreshMesh();
	if (HasAuthority())
	{
		Movement->OnProjectileBounce.AddDynamic(this, &ABR_Grenade::OnBounce);
		Movement->OnProjectileStop.AddDynamic(this, &ABR_Grenade::OnStop);
		if (APawn* Thrower = GetInstigator())
		{
			Collision->IgnoreActorWhenMoving(Thrower, true);
		}
		Movement->SetUpdatedComponent(Collision);
		Movement->Activate(true);
	}
	else
	{
		// Clients follow replicated movement.
		Movement->Deactivate();
	}
	SetLifeSpan(40.f);
}

void ABR_Grenade::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UFXSystemComponent* Fx : BurstFx)
	{
		if (Fx)
		{
			Fx->DestroyComponent();
		}
	}
	BurstFx.Reset();
	Super::EndPlay(EndPlayReason);
}

void ABR_Grenade::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_Grenade, Item);
	DOREPLIFETIME(ABR_Grenade, Burst);
	DOREPLIFETIME(ABR_Grenade, BurstLocation);
}

void ABR_Grenade::OnRep_Item()
{
	RefreshMesh();
}

void ABR_Grenade::RefreshMesh()
{
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	if (!Spec || !Mesh)
	{
		return;
	}
	UStaticMesh* SM = Cast<UStaticMesh>(Spec->Mesh.TryLoad());
	if (!SM || Mesh->GetStaticMesh() == SM)
	{
		return;
	}
	Mesh->SetStaticMesh(SM);
	Mesh->SetRelativeScale3D(FVector(Spec->MeshScale));
	const FBoxSphereBounds B = SM->GetBounds();
	Mesh->SetRelativeLocation(-B.Origin * Spec->MeshScale);
}

void ABR_Grenade::OnBounce(const FHitResult& Hit, const FVector& ImpactVelocity)
{
	if (GetType() == EBR_NadeType::Molotov && !HasBurst())
	{
		Detonate(Hit.ImpactPoint);
		return;
	}
	if (BounceSoundCooldown <= 0.f && ImpactVelocity.Size() > 150.f)
	{
		BRAudio::PlayAt(this, LoadObject<USoundBase>(nullptr, BRNadeFx::BounceSound), GetActorLocation(), BRAudio::ECat::Impact, 0.6f, 0.1f);
		BounceSoundCooldown = 0.15f;
	}
}

void ABR_Grenade::OnStop(const FHitResult& Hit)
{
	if (GetType() == EBR_NadeType::Molotov && !HasBurst())
	{
		Detonate(Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation());
	}
}

void ABR_Grenade::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	BounceSoundCooldown -= DeltaSeconds;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (!HasBurst())
	{
		if (Movement && Movement->IsActive())
		{
			// Tumble while flying.
			Mesh->AddLocalRotation(FRotator(-720.f * DeltaSeconds, 0.f, 240.f * DeltaSeconds));
		}
		if (HasAuthority() && Now >= DetonateTime)
		{
			Detonate(GetActorLocation());
		}
		return;
	}
	if (HasAuthority() && GetType() == EBR_NadeType::Molotov && Now < BurstEndTime)
	{
		TickFire(DeltaSeconds);
	}
	if (Now >= BurstEndTime && BurstFx.Num() > 0)
	{
		for (UFXSystemComponent* Fx : BurstFx)
		{
			if (Fx)
			{
				Fx->Deactivate();
			}
		}
		BurstFx.Reset();
	}
}

void ABR_Grenade::Detonate(const FVector& Location)
{
	if (!HasAuthority() || HasBurst())
	{
		return;
	}
	UWorld* World = GetWorld();
	FVector At = Location;
	if (GetType() != EBR_NadeType::Frag && World)
	{
		// Fire and smoke settle on the floor below the impact (walls, windows, ceilings).
		FHitResult Floor;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRNadeFloor), false, this);
		if (APawn* Thrower = GetInstigator())
		{
			Params.AddIgnoredActor(Thrower);
		}
		if (World->LineTraceSingleByChannel(Floor, Location + FVector(0.f, 0.f, 30.f), Location - FVector(0.f, 0.f, 800.f), ECC_WorldStatic, Params))
		{
			At = Floor.ImpactPoint;
		}
	}
	Movement->StopMovementImmediately();
	Movement->Deactivate();
	SetActorLocation(At);
	BurstLocation = At;
	Burst = 1;
	OnRep_Burst();
	switch (GetType())
	{
	case EBR_NadeType::Frag:
		ApplyFragDamage();
		SetLifeSpan(5.f);
		break;
	case EBR_NadeType::Molotov:
		SetLifeSpan(14.f);
		break;
	default:
		SetLifeSpan(34.f);
		break;
	}
	ForceNetUpdate();
}

void ABR_Grenade::OnRep_Burst()
{
	if (!HasBurst() || bFxPlayed)
	{
		return;
	}
	bFxPlayed = true;
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	switch (GetType())
	{
	case EBR_NadeType::Frag:    BurstEndTime = Now + 3.0; break;
	case EBR_NadeType::Molotov: BurstEndTime = Now + 10.0; break;
	default:                    BurstEndTime = Now + 30.0; break;
	}
	if (Mesh && GetType() != EBR_NadeType::Smoke)
	{
		Mesh->SetVisibility(false);
	}
	PlayBurstFx();
}

UFXSystemComponent* ABR_Grenade::SpawnFx(const TCHAR* Path, const FVector& Location, float Scale)
{
	UObject* Asset = LoadObject<UObject>(nullptr, Path);
	const FVector S(Scale * CVarBRNadeFxScale.GetValueOnGameThread());
	if (UNiagaraSystem* NS = Cast<UNiagaraSystem>(Asset))
	{
		return UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), NS, Location, FRotator::ZeroRotator, S, false, true, ENCPoolMethod::None, true);
	}
	if (UParticleSystem* PS = Cast<UParticleSystem>(Asset))
	{
		return UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), PS, FTransform(FRotator::ZeroRotator, Location, S), false, EPSCPoolMethod::None, true);
	}
	return nullptr;
}

void ABR_Grenade::PlayBurstFx()
{
	UWorld* World = GetWorld();
	if (!BRFx::ShouldRender(World))
	{
		return;
	}
	const FVector At = BurstLocation;
	switch (GetType())
	{
	case EBR_NadeType::Frag:
	{
		const float BS = CVarBRNadeBoomScale.GetValueOnGameThread();
		SpawnFx(BRNadeFx::Explosion, At + FVector(0.f, 0.f, 10.f), BS);
		SpawnFx(BRNadeFx::Fragments, At + FVector(0.f, 0.f, 10.f), BS);
		SpawnFx(BRNadeFx::ExplosionSmoke, At, BS * 1.5f);
		BRAudio::PlayAt(this, LoadObject<USoundBase>(nullptr, BRNadeFx::ExplosionSound), At, BRAudio::ECat::Explosion, 1.f, 0.05f);
		break;
	}
	case EBR_NadeType::Molotov:
	{
		BRAudio::PlayAt(this, LoadObject<USoundBase>(nullptr, BRNadeFx::GlassSound), At, BRAudio::ECat::Impact, 1.f, 0.05f);
		const float FS = CVarBRNadeFireScale.GetValueOnGameThread();
		if (UFXSystemComponent* C = SpawnFx(BRNadeFx::FireBig, At, 0.7f * FS))
		{
			BurstFx.Add(C);
		}
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = i * PI * 2.f / 8.f + 0.3f;
			const float R = FireRadius * (i % 2 ? 0.75f : 0.45f);
			FVector P = At + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
			FHitResult Floor;
			if (World->LineTraceSingleByChannel(Floor, P + FVector(0.f, 0.f, 120.f), P - FVector(0.f, 0.f, 200.f), ECC_WorldStatic, FCollisionQueryParams(SCENE_QUERY_STAT(BRFireFloor), false, this)))
			{
				P = Floor.ImpactPoint;
			}
			if (UFXSystemComponent* C = SpawnFx(BRNadeFx::FireSmall, P, (i % 2 ? 0.8f : 1.f) * FS))
			{
				BurstFx.Add(C);
			}
		}
		break;
	}
	case EBR_NadeType::Smoke:
	{
		const float SS = CVarBRNadeSmokeScale.GetValueOnGameThread();
		for (const float R : { 0.f, SmokeRadius * 0.3f })
		{
			if (UFXSystemComponent* C = SpawnFx(BRNadeFx::SmokeColumn, At + FVector(R, -R * 0.5f, 10.f), SS * 1.3f))
			{
				BurstFx.Add(C);
			}
		}
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = i * PI * 2.f / 8.f;
			const float R = SmokeRadius * (i % 2 ? 0.6f : 0.4f);
			const FVector P = At + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 20.f);
			if (UFXSystemComponent* C = SpawnFx(BRNadeFx::SmokeCloud, P, SS))
			{
				BurstFx.Add(C);
			}
		}
		BRAudio::PlayAt(this, LoadObject<USoundBase>(nullptr, BRNadeFx::BounceSound), At, BRAudio::ECat::Impact, 0.8f, 0.f);
		break;
	}
	default:
		break;
	}
}

bool ABR_Grenade::HasLineOfSight(const FVector& From, const AActor* Target) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRNadeLOS), false, this);
	Params.AddIgnoredActor(Target);
	const FVector Base = Target->GetActorLocation();
	for (const float Z : { 0.f, 60.f })
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, From, Base + FVector(0.f, 0.f, Z), ECC_Visibility, Params))
		{
			return true;
		}
	}
	return false;
}

void ABR_Grenade::ApplyFragDamage()
{
	UWorld* World = GetWorld();
	const FVector From = FVector(BurstLocation) + FVector(0.f, 0.f, 25.f);
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Target = *It;
		const float Dist = static_cast<float>(FVector::Dist(Target->GetActorLocation(), From));
		if (Dist > FragRadius || !HasLineOfSight(From, Target))
		{
			continue;
		}
		float Damage = 130.f * FMath::Pow(FMath::Clamp(1.f - (Dist - 120.f) / (FragRadius - 120.f), 0.f, 1.f), 1.3f);
		if (Damage < 1.f)
		{
			continue;
		}
		if (UBR_DamageReceiverComponent* Receiver = Target->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			if (UBR_BackpackComponent* Bag = Target->FindComponentByClass<UBR_BackpackComponent>())
			{
				Damage = Bag->AbsorbDamage(Damage, false);
			}
			Receiver->NoteAttacker(GetInstigator());
			Receiver->ReceiveDamage(Damage, (Target->GetActorLocation() - From).GetSafeNormal(), true);
		}
	}
	for (TActorIterator<ABR_VehicleBase> It(World); It; ++It)
	{
		const float Dist = static_cast<float>(FVector::Dist(It->GetActorLocation(), From));
		if (Dist < FragRadius)
		{
			It->ApplyVehicleDamage(250.f * (1.f - Dist / FragRadius));
		}
	}
}

void ABR_Grenade::TickFire(float DeltaSeconds)
{
	FireTick -= DeltaSeconds;
	if (FireTick > 0.f)
	{
		return;
	}
	FireTick = 0.5f;
	const FVector Centre = BurstLocation;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		APawn* Target = *It;
		const FVector Feet = Target->GetActorLocation() - FVector(0.f, 0.f, 90.f);
		const float Dz = static_cast<float>(FMath::Abs(Feet.Z - Centre.Z));
		if (FVector::Dist2D(Feet, Centre) > FireRadius || Dz > 160.f)
		{
			continue;
		}
		if (UBR_DamageReceiverComponent* Receiver = Target->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			Receiver->NoteAttacker(GetInstigator());
			Receiver->ReceiveDamage(6.f, FVector::UpVector, true);
		}
	}
}

namespace BRNadeDebug
{
	/** BR.SpawnFx <path> [scale] [forward distance] [right offset] : one-off effect in front of the player. */
	void SpawnFx(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || Args.Num() == 0)
		{
			return;
		}
		const float Scale = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 1.f;
		const float Dist = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 800.f;
		const float Side = Args.Num() > 3 ? FCString::Atof(*Args[3]) : 0.f;
		const FRotator Yaw(0.f, Pawn->GetActorRotation().Yaw, 0.f);
		FVector At = Pawn->GetActorLocation() + Yaw.Vector() * Dist + FRotationMatrix(Yaw).GetScaledAxis(EAxis::Y) * Side;
		FHitResult Floor;
		if (World->LineTraceSingleByChannel(Floor, At + FVector(0.f, 0.f, 500.f), At - FVector(0.f, 0.f, 1000.f), ECC_WorldStatic, FCollisionQueryParams(SCENE_QUERY_STAT(BRFxTest), false, Pawn)))
		{
			At = Floor.ImpactPoint;
		}
		UObject* Asset = LoadObject<UObject>(nullptr, *Args[0]);
		if (UNiagaraSystem* NS = Cast<UNiagaraSystem>(Asset))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, NS, At, FRotator::ZeroRotator, FVector(Scale));
		}
		else if (UParticleSystem* PS = Cast<UParticleSystem>(Asset))
		{
			UGameplayStatics::SpawnEmitterAtLocation(World, PS, FTransform(FRotator::ZeroRotator, At, FVector(Scale)));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("BR.SpawnFx: could not load %s"), *Args[0]);
		}
	}

	/** BR.SpawnNade <FragGrenade|Molotov|SmokeGrenade> [forward distance] : drops a live throwable. */
	void SpawnNade(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || Args.Num() == 0)
		{
			return;
		}
		const int32 Item = BRItems::IndexOf(FName(*Args[0]));
		const float Dist = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 800.f;
		const FRotator Yaw(0.f, Pawn->GetActorRotation().Yaw, 0.f);
		const FVector At = Pawn->GetActorLocation() + Yaw.Vector() * Dist + FVector(0.f, 0.f, 100.f);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.bDeferConstruction = true;
		if (ABR_Grenade* Nade = World->SpawnActor<ABR_Grenade>(ABR_Grenade::StaticClass(), FTransform(At), Params))
		{
			Nade->Init(Item, FVector(0.f, 0.f, -200.f), BRNades::TypeOf(Item) == EBR_NadeType::Frag ? BRNades::FragFuse - 1.f : 0.f);
			UGameplayStatics::FinishSpawningActor(Nade, FTransform(At));
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs FxCmd(TEXT("BR.SpawnFx"), TEXT("BR.SpawnFx <path> [scale] [dist] [side]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnFx));
	static FAutoConsoleCommandWithWorldAndArgs NadeCmd(TEXT("BR.SpawnNade"), TEXT("BR.SpawnNade <item> [dist]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnNade));
}