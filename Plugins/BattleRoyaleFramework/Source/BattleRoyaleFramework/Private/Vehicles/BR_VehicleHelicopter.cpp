#include "Vehicles/BR_VehicleHelicopter.h"

ABR_Vehicle_Helicopter::ABR_Vehicle_Helicopter()
{
	VehicleType = EBR_VehicleType::Helicopter;
	MaxSeats = 4;
	MaxHealth = 1500.f;
	Health = MaxHealth;
	MoveSpeed = 1800.f;
}
