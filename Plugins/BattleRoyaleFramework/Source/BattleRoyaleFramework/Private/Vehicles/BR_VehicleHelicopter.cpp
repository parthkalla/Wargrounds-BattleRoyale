#include "Vehicles/BR_VehicleHelicopter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"

ABR_Vehicle_Helicopter::ABR_Vehicle_Helicopter()
{
	Configure(false, TEXT("AH-64 HELICOPTER"),
		TEXT("/Game/VigilanteContent/Vehicles/West_Heli_AH64D/SK_West_Heli_AH64D.SK_West_Heli_AH64D"),
		TEXT("/Game/VigilanteContent/Vehicles/West_Heli_AH64D/ABP_West_Heli_AH64D.ABP_West_Heli_AH64D_C"),
		FVector(880.f, 210.f, 200.f));
	Body->SetRelativeLocation(FVector(155.f, 0.f, -200.f));
	Boom->TargetArmLength = 1700.f;
	VehicleType = EBR_VehicleType::Helicopter;
	MaxSeats = 1;
	MaxHealth = 1500.f;
	Health = MaxHealth;
	MaxSpeed = 2600.f;
	ClimbSpeed = 1300.f;
}