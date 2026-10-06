#include "FPSCompetitiveBombRulesComponent.h"

#include "FPSCompetitiveRulesHelpers.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UFPSCompetitiveBombRulesComponent::UFPSCompetitiveBombRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UFPSCompetitiveBombRulesComponent::BeginPlay()
{
	Super::BeginPlay();
	ClientSideLastKnownBombPhase = BombRep.BombPhase;
}

void UFPSCompetitiveBombRulesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UFPSCompetitiveBombRulesComponent, BombRep);
}

void UFPSCompetitiveBombRulesComponent::OnRep_BombRep()
{
	if (ClientSideLastKnownBombPhase != BombRep.BombPhase)
	{
		OnBombPhaseChanged.Broadcast(ClientSideLastKnownBombPhase, BombRep.BombPhase);
		ClientSideLastKnownBombPhase = BombRep.BombPhase;
	}
}

void UFPSCompetitiveBombRulesComponent::NotifyBombPhaseFromAuthority(EFPSCompetitiveBombPhase OldPhase, EFPSCompetitiveBombPhase NewPhase)
{
	if (OldPhase == NewPhase)
	{
		return;
	}

	OnBombPhaseChanged.Broadcast(OldPhase, NewPhase);
	ClientSideLastKnownBombPhase = NewPhase;
}

float UFPSCompetitiveBombRulesComponent::GetRemainingFuseSeconds() const
{
	if (BombRep.BombPhase != EFPSCompetitiveBombPhase::Planted || BombRep.FuseEndTimeServerSeconds <= 0.0f)
	{
		return 0.0f;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	const float Now = FPSCompetitive_GetSyncedWorldTimeSeconds(World);
	return FMath::Max(0.0f, BombRep.FuseEndTimeServerSeconds - Now);
}

float UFPSCompetitiveBombRulesComponent::GetRemainingDefuseSeconds() const
{
	if (BombRep.DefuseEndTimeServerSeconds <= 0.0f)
	{
		return 0.0f;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	const float Now = FPSCompetitive_GetSyncedWorldTimeSeconds(World);
	return FMath::Max(0.0f, BombRep.DefuseEndTimeServerSeconds - Now);
}

bool UFPSCompetitiveBombRulesComponent::HasActiveDefuseTimer() const
{
	return BombRep.DefuseEndTimeServerSeconds > KINDA_SMALL_NUMBER;
}

void UFPSCompetitiveBombRulesComponent::ServerResetBombForNewRound()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::Inactive;
	BombRep.CarrierPlayerState = nullptr;
	BombRep.PlantLocation = FVector::ZeroVector;
	BombRep.FuseEndTimeServerSeconds = 0.0f;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
}

void UFPSCompetitiveBombRulesComponent::ServerSpawnBombInWorld(FVector WorldLocation)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::SpawnedWorld;
	BombRep.CarrierPlayerState = nullptr;
	BombRep.PlantLocation = WorldLocation;
	BombRep.FuseEndTimeServerSeconds = 0.0f;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
}

void UFPSCompetitiveBombRulesComponent::ServerGiveBombToPlayer(APlayerState* PlayerState)
{
	if (!HasAuthorityOwner() || !PlayerState)
	{
		return;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.CarrierPlayerState = PlayerState;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::Carried;
	BombRep.PlantLocation = FVector::ZeroVector;
	BombRep.FuseEndTimeServerSeconds = 0.0f;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
}

bool UFPSCompetitiveBombRulesComponent::ServerTryPlantBomb(APlayerState* Planter, FVector WorldLocation)
{
	if (!HasAuthorityOwner() || !Planter)
	{
		return false;
	}

	if (!CanPlayerPlant(Planter))
	{
		return false;
	}

	if (!CanPlantAtLocation(Planter, WorldLocation))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::Planted;
	BombRep.PlantLocation = WorldLocation;
	BombRep.CarrierPlayerState = nullptr;
	BombRep.FuseEndTimeServerSeconds = World->GetTimeSeconds() + FuseDurationSeconds;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
	return true;
}

void UFPSCompetitiveBombRulesComponent::ServerMarkDefused(APlayerState* Defuser)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::Defused;
	BombRep.FuseEndTimeServerSeconds = 0.0f;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
}

void UFPSCompetitiveBombRulesComponent::ServerMarkDetonated()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::Detonated;
	BombRep.FuseEndTimeServerSeconds = 0.0f;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
}

void UFPSCompetitiveBombRulesComponent::ServerDropBombAt(FVector WorldLocation)
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const EFPSCompetitiveBombPhase Old = BombRep.BombPhase;
	BombRep.CarrierPlayerState = nullptr;
	BombRep.BombPhase = EFPSCompetitiveBombPhase::SpawnedWorld;
	BombRep.PlantLocation = WorldLocation;
	BombRep.FuseEndTimeServerSeconds = 0.0f;
	BombRep.DefuseEndTimeServerSeconds = 0.0f;
	NotifyBombPhaseFromAuthority(Old, BombRep.BombPhase);
}

void UFPSCompetitiveBombRulesComponent::ServerBeginDefuse(APlayerState* Defuser, float OptionalDefuseDurationSeconds)
{
	if (!HasAuthorityOwner() || !Defuser)
	{
		return;
	}

	if (BombRep.BombPhase != EFPSCompetitiveBombPhase::Planted)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Duration = OptionalDefuseDurationSeconds > KINDA_SMALL_NUMBER ? OptionalDefuseDurationSeconds : DefaultDefuseDurationSeconds;
	BombRep.DefuseEndTimeServerSeconds = World->GetTimeSeconds() + Duration;
}

void UFPSCompetitiveBombRulesComponent::ServerCancelDefuse()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	BombRep.DefuseEndTimeServerSeconds = 0.0f;
}

bool UFPSCompetitiveBombRulesComponent::CanPlantAtLocation_Implementation(APlayerState* Planter, FVector WorldLocation) const
{
	return true;
}

bool UFPSCompetitiveBombRulesComponent::CanPlayerPlant_Implementation(APlayerState* Planter) const
{
	if (!Planter)
	{
		return false;
	}

	return BombRep.BombPhase == EFPSCompetitiveBombPhase::Carried && BombRep.CarrierPlayerState == Planter;
}

bool UFPSCompetitiveBombRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
