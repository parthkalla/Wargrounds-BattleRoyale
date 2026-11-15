#include "Items/BR_ItemPickup.h"
#include "Items/BR_ItemTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

ABR_ItemPickup::ABR_ItemPickup()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	SetNetCullDistanceSquared(FMath::Square(15000.f));
	NetDormancy = DORM_Initial;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bRenderCustomDepth = true;
	Mesh->CustomDepthStencilValue = 2;
	Mesh->SetCachedMaxDrawDistance(9000.f);
}

void ABR_ItemPickup::BeginPlay()
{
	Super::BeginPlay();
	RefreshVisual();
}

void ABR_ItemPickup::InitPickup(int32 InItem, int32 InCount, float InDurability)
{
	FlushNetDormancy();
	Item = InItem;
	Count = FMath::Max(1, InCount);
	Durability = InDurability;
	bEmpty = false;
	RefreshVisual();
}

int32 ABR_ItemPickup::Take(APawn* Claimant, int32 Amount)
{
	if (!HasAuthority() || bEmpty || !Claimant || Item == INDEX_NONE || Amount <= 0)
	{
		return 0;
	}
	if (FVector::Dist(Claimant->GetActorLocation(), GetActorLocation()) > PickupRange + 150.f)
	{
		return 0;
	}
	FlushNetDormancy();
	const int32 Taken = FMath::Min(Amount, Count);
	Count -= Taken;
	if (Count <= 0)
	{
		bEmpty = true;
		Destroy();
	}
	return Taken;
}

ABR_ItemPickup* ABR_ItemPickup::SpawnDrop(UWorld* World, int32 InItem, int32 InCount, const FVector& Location, AActor* Ignore, float InDurability)
{
	if (!World || InCount <= 0 || !BRItems::Get(InItem))
	{
		return nullptr;
	}
	FVector Spot = Location;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRItemDrop), false, Ignore);
	if (World->LineTraceSingleByChannel(Hit, Location + FVector(0.f, 0.f, 50.f), Location - FVector(0.f, 0.f, 400.f), ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint;
	}
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABR_ItemPickup* Pickup = World->SpawnActor<ABR_ItemPickup>(ABR_ItemPickup::StaticClass(), FTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Spot), SpawnParams);
	if (Pickup)
	{
		Pickup->InitPickup(InItem, InCount, InDurability);
	}
	return Pickup;
}

void ABR_ItemPickup::OnRep_Item()
{
	RefreshVisual();
}

void ABR_ItemPickup::RefreshVisual()
{
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	if (!Spec || !Mesh)
	{
		return;
	}
	UStaticMesh* SM = Cast<UStaticMesh>(Spec->Mesh.TryLoad());
	if (!SM)
	{
		return;
	}
	Mesh->SetStaticMesh(SM);
	Mesh->SetRelativeScale3D(FVector(Spec->MeshScale));
	// Rest the mesh on the ground, centred over the root.
	FBoxSphereBounds B = SM->GetBounds();
	B.Origin *= Spec->MeshScale;
	B.BoxExtent *= Spec->MeshScale;
	const bool bLieFlat = Spec->Kind == EBR_ItemKind::Vest || Spec->Kind == EBR_ItemKind::Backpack;
	if (bLieFlat)
	{
		const FRotator Flat(0.f, 0.f, -90.f);
		const FVector C = Flat.RotateVector(B.Origin);
		const FVector E = Flat.RotateVector(B.BoxExtent).GetAbs();
		Mesh->SetRelativeRotation(Flat);
		Mesh->SetRelativeLocation(FVector(-C.X, -C.Y, E.Z - C.Z + 1.f));
	}
	else
	{
		Mesh->SetRelativeRotation(FRotator::ZeroRotator);
		Mesh->SetRelativeLocation(FVector(-B.Origin.X, -B.Origin.Y, B.BoxExtent.Z - B.Origin.Z + 1.f));
	}
}

void ABR_ItemPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_ItemPickup, Item);
	DOREPLIFETIME(ABR_ItemPickup, Count);
	DOREPLIFETIME(ABR_ItemPickup, Durability);
}
