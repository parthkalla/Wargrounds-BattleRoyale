#include "Actors/BR_LootPickup.h"
#include "Data/DA_BR_LootItem.h"
#include "Net/UnrealNetwork.h"

ALootPickup::ALootPickup()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	SetNetCullDistanceSquared(FMath::Square(15000.0f));
}

void ALootPickup::InitializeLoot(UDA_BR_LootItem* InItem, int32 InQuantity)
{
	if (!HasAuthority())
	{
		return;
	}
	LootItem = InItem;
	Quantity = InQuantity;
	bClaimed = false;
}

bool ALootPickup::TryClaim(APawn* Claimant)
{
	if (!HasAuthority() || bClaimed || !Claimant || !LootItem)
	{
		return false;
	}
	if (FVector::Dist(Claimant->GetActorLocation(), GetActorLocation()) > 300.0f)
	{
		return false;
	}
	bClaimed = true;
	Destroy();
	return true;
}

void ALootPickup::OnRep_LootItem()
{
}

void ALootPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALootPickup, LootItem);
	DOREPLIFETIME(ALootPickup, Quantity);
	DOREPLIFETIME(ALootPickup, bClaimed);
}
