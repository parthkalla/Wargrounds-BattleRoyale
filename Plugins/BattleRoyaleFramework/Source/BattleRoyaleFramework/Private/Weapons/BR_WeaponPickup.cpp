#include "Weapons/BR_WeaponPickup.h"
#include "Weapons/BR_GunTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ABR_WeaponPickup::ABR_WeaponPickup()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	SetNetCullDistanceSquared(FMath::Square(20000.f));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->bNoSkeletonUpdate = true;
	Mesh->SetComponentTickEnabled(false);
	Mesh->SetCastShadow(true);
	Mesh->bRenderCustomDepth = true;
	Mesh->CustomDepthStencilValue = 2;

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	Glow->SetIntensity(900.f);
	Glow->SetAttenuationRadius(140.f);
	Glow->SetCastShadows(false);
	Glow->SetLightColor(FLinearColor(1.f, 0.75f, 0.35f));
	Glow->MaxDrawDistance = 5000.f;
	Mesh->SetCachedMaxDrawDistance(20000.f);
}

void ABR_WeaponPickup::BeginPlay()
{
	Super::BeginPlay();
	RefreshVisual();
}

void ABR_WeaponPickup::InitPickup(int32 InGunIndex, int32 InMag, int32 InReserve)
{
	GunIndex = InGunIndex;
	Mag = InMag;
	Reserve = InReserve;
	bClaimed = false;
	RefreshVisual();
}

bool ABR_WeaponPickup::TryClaim(APawn* Claimant)
{
	if (!HasAuthority() || bClaimed || !Claimant || GunIndex == INDEX_NONE)
	{
		return false;
	}
	if (FVector::Dist(Claimant->GetActorLocation(), GetActorLocation()) > PickupRange + 150.f)
	{
		return false;
	}
	bClaimed = true;
	Destroy();
	return true;
}

void ABR_WeaponPickup::OnRep_Gun()
{
	RefreshVisual();
}

void ABR_WeaponPickup::RefreshVisual()
{
	const FBR_GunSpec* Spec = BRGuns::Get(GunIndex);
	if (!Spec || !Mesh)
	{
		return;
	}
	if (USkeletalMesh* SK = Cast<USkeletalMesh>(Spec->Mesh.TryLoad()))
	{
		Mesh->SetSkeletalMesh(SK);
	}
	// Lie on the side: canonical barrel along X, top along -Y, centred over the root.
	const FQuat Canon = FRotator(0.f, 0.f, 90.f).Quaternion() * Spec->MeshRotation.Quaternion();
	const FVector Centre = FRotator(0.f, 0.f, 90.f).RotateVector((Spec->MuzzlePoint + Spec->GripPoint) * 0.5f);
	Mesh->SetRelativeRotation(Canon);
	Mesh->SetRelativeLocation(FVector(-Centre.X, -Centre.Y, 6.f));
	const bool bRare = Spec->Class == EBR_GunClass::Sniper || Spec->Class == EBR_GunClass::LMG;
	Glow->SetLightColor(bRare ? FLinearColor(1.f, 0.35f, 0.9f) : FLinearColor(1.f, 0.75f, 0.35f));
}

void ABR_WeaponPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_WeaponPickup, GunIndex);
	DOREPLIFETIME(ABR_WeaponPickup, Mag);
	DOREPLIFETIME(ABR_WeaponPickup, Reserve);
}

// ---------------------------------------------------------------------------------------------

ABR_Tracer::ABR_Tracer()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	Streak = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Streak"));
	SetRootComponent(Streak);
	Streak->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Streak->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylinder.Succeeded())
	{
		Streak->SetStaticMesh(Cylinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/BR_FX/M_BR_Tracer.M_BR_Tracer"));
	if (Mat.Succeeded())
	{
		Streak->SetMaterial(0, Mat.Object);
	}
}

void ABR_Tracer::Init(const FVector& InStart, const FVector& InEnd)
{
	Start = InStart;
	const FVector Delta = InEnd - InStart;
	Length = static_cast<float>(Delta.Size());
	Dir = Delta.GetSafeNormal();
	Travel = 0.f;
	// The engine cylinder is 100 units tall along Z and 100 wide.
	SetActorRotation(FRotationMatrix::MakeFromZ(Dir).Rotator());
	SetActorScale3D(FVector(0.018f, 0.018f, FMath::Min(StreakLength, Length) / 100.f));
	Tick(0.f);
}

void ABR_Tracer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Travel += Speed * DeltaSeconds;
	const float Head = FMath::Min(Travel + StreakLength, Length);
	const float Tail = FMath::Min(Travel, Length);
	if (Tail >= Length - 1.f)
	{
		Destroy();
		return;
	}
	SetActorLocation(Start + Dir * ((Head + Tail) * 0.5f));
	SetActorScale3D(FVector(0.018f, 0.018f, FMath::Max(Head - Tail, 1.f) / 100.f));
}
