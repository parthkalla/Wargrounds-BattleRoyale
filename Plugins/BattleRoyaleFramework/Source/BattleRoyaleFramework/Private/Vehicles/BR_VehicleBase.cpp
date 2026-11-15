#include "Vehicles/BR_VehicleBase.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

ABR_VehicleBase::ABR_VehicleBase()
{
	bReplicates = true;
	SetReplicateMovement(true);
	PrimaryActorTick.bCanEverTick = true;
	Health = MaxHealth;
}

void ABR_VehicleBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

bool ABR_VehicleBase::TryEnter(APawn* Passenger, int32 SeatIndex)
{
	if (HasAuthority())
	{
		ServerTryEnter_Implementation(Passenger, SeatIndex);
		return Occupants.Contains(Passenger);
	}
	ServerTryEnter(Passenger, SeatIndex);
	return true;
}

void ABR_VehicleBase::ExitSeat(APawn* Passenger)
{
	if (HasAuthority())
	{
		ServerExit_Implementation(Passenger);
	}
	else
	{
		ServerExit(Passenger);
	}
}

void ABR_VehicleBase::ServerTryEnter_Implementation(APawn* Passenger, int32 SeatIndex)
{
	if (!Passenger || Occupants.Num() >= MaxSeats || Health <= 0.f)
	{
		return;
	}
	Occupants.AddUnique(Passenger);
	Passenger->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	if (Occupants.Num() == 1)
	{
		if (AController* C = Passenger->GetController())
		{
			C->Possess(this);
		}
	}
	OnPassengerEntered(Passenger);
}

bool ABR_VehicleBase::ServerTryEnter_Validate(APawn* Passenger, int32 SeatIndex)
{
	return Passenger != nullptr;
}

void ABR_VehicleBase::ServerExit_Implementation(APawn* Passenger)
{
	if (!Passenger)
	{
		return;
	}
	if (!Occupants.Contains(Passenger))
	{
		return;
	}
	Occupants.Remove(Passenger);
	Passenger->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Passenger->SetActorLocation(GetExitLocation(Passenger));
	if (AController* C = GetController())
	{
		if (Occupants.IsEmpty())
		{
			C->Possess(Cast<APawn>(Passenger));
		}
	}
	OnPassengerExited(Passenger);
}

bool ABR_VehicleBase::ServerExit_Validate(APawn* Passenger)
{
	return true;
}

void ABR_VehicleBase::ApplyVehicleDamage(float Amount)
{
	if (!HasAuthority())
	{
		return;
	}
	Health = FMath::Max(0.f, Health - Amount);
	if (Health <= 0.f)
	{
		TArray<TObjectPtr<APawn>> Copy = Occupants;
		for (APawn* P : Copy)
		{
			ServerExit_Implementation(P);
		}
		Destroy();
	}
}

void ABR_VehicleBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && !PendingMoveInput.IsNearlyZero())
	{
		AddActorWorldOffset(PendingMoveInput.GetSafeNormal() * MoveSpeed * DeltaSeconds, true);
	}
}

void ABR_VehicleBase::OnRep_Health()
{
}

void ABR_VehicleBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_VehicleBase, Health);
	DOREPLIFETIME(ABR_VehicleBase, Occupants);
	DOREPLIFETIME(ABR_VehicleBase, TurretRotation);
}
