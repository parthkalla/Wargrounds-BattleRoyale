#include "Actors/BR_Aeroplane.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

ABR_Aeroplane::ABR_Aeroplane()
{
	bReplicates = true;
	SetReplicateMovement(true);
	PrimaryActorTick.bCanEverTick = true;
}

void ABR_Aeroplane::BeginPlay()
{
	Super::BeginPlay();
}

void ABR_Aeroplane::StartFlight(const FVector& InStart, const FVector& InEnd)
{
	if (!HasAuthority())
	{
		return;
	}

	FlightStart = InStart;
	FlightEnd = InEnd;
	FlightProgress = 0.0f;
	SetActorLocation(FlightStart);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ForceJumpHandle, this, &ABR_Aeroplane::ForceJumpAll, ForceJumpTime, false);
	}
}

void ABR_Aeroplane::SeatPlayer(APawn* PlayerPawn)
{
	if (!HasAuthority() || !PlayerPawn)
	{
		return;
	}

	SeatedPlayers.AddUnique(PlayerPawn);
	PlayerPawn->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	PlayerPawn->SetActorEnableCollision(false);
}

void ABR_Aeroplane::ForceJumpAll()
{
	if (!HasAuthority())
	{
		return;
	}

	TArray<TObjectPtr<APawn>> Copy = SeatedPlayers;
	for (APawn* Pawn : Copy)
	{
		JumpPlayerInternal(Pawn);
	}
}

void ABR_Aeroplane::RequestJump(APawn* PlayerPawn)
{
	if (HasAuthority())
	{
		JumpPlayerInternal(PlayerPawn);
	}
	else
	{
		ServerRequestJump(PlayerPawn);
	}
}

void ABR_Aeroplane::ServerRequestJump_Implementation(APawn* PlayerPawn)
{
	JumpPlayerInternal(PlayerPawn);
}

bool ABR_Aeroplane::ServerRequestJump_Validate(APawn* PlayerPawn)
{
	return PlayerPawn != nullptr;
}

void ABR_Aeroplane::JumpPlayerInternal(APawn* PlayerPawn)
{
	if (!HasAuthority() || !PlayerPawn)
	{
		return;
	}

	SeatedPlayers.Remove(PlayerPawn);
	PlayerPawn->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	PlayerPawn->SetActorEnableCollision(true);

	if (UBR_SkydiveComponent* Skydive = PlayerPawn->FindComponentByClass<UBR_SkydiveComponent>())
	{
		Skydive->BeginSkydive();
	}
}

void ABR_Aeroplane::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	const float Distance = FVector::Distance(FlightStart, FlightEnd);
	if (Distance <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	FlightProgress = FMath::Min(1.0f, FlightProgress + (FlightSpeed * DeltaSeconds) / Distance);
	const FVector Loc = FMath::Lerp(FlightStart, FlightEnd, FlightProgress);
	SetActorLocationAndRotation(Loc, (FlightEnd - FlightStart).Rotation());
}

void ABR_Aeroplane::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABR_Aeroplane, FlightProgress);
	DOREPLIFETIME(ABR_Aeroplane, FlightStart);
	DOREPLIFETIME(ABR_Aeroplane, FlightEnd);
	DOREPLIFETIME(ABR_Aeroplane, SeatedPlayers);
}
