#include "Vehicles/BR_VehicleFighterJet.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"

ABR_Vehicle_FighterJet::ABR_Vehicle_FighterJet()
{
	Configure(true, TEXT("SU-33 FIGHTER JET"),
		TEXT("/Game/VigilanteContent/Vehicles/East_Fighter_Su33/SK_East_Fighter_Su33.SK_East_Fighter_Su33"),
		TEXT("/Game/VigilanteContent/Vehicles/East_Fighter_Su33/BPA_East_Fighter_Su33.BPA_East_Fighter_Su33_C"),
		FVector(1080.f, 320.f, 170.f));
	Body->SetRelativeLocation(FVector(-152.f, 0.f, -170.f));
	Boom->TargetArmLength = 2600.f;
	Boom->SocketOffset = FVector(0.f, 0.f, 450.f);
	Boom->CameraLagSpeed = 10.f;
	EnterRange = 1200.f;
	VehicleType = EBR_VehicleType::FighterJet;
	MaxSeats = 1;
	MaxHealth = 900.f;
	Health = MaxHealth;
	MaxSpeed = 8000.f;
	TakeoffSpeed = 2600.f;
	StallSpeed = 2100.f;
}