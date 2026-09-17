#include "Vehicles/BR_VehicleFighterJet.h"

ABR_Vehicle_FighterJet::ABR_Vehicle_FighterJet()
{
	VehicleType = EBR_VehicleType::FighterJet;
	MaxSeats = 1;
	MaxHealth = 800.f;
	Health = MaxHealth;
	MoveSpeed = 4500.f;
}
