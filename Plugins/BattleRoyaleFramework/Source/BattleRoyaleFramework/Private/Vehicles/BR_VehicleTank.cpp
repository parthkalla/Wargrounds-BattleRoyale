#include "Vehicles/BR_VehicleTank.h"

ABR_Vehicle_Tank::ABR_Vehicle_Tank()
{
	VehicleType = EBR_VehicleType::Tank;
	MaxSeats = 2;
	MaxHealth = 3000.f;
	Health = MaxHealth;
	MoveSpeed = 700.f;
}
