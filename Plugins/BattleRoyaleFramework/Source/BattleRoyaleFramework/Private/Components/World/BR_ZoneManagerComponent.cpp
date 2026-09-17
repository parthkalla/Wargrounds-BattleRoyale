#include "Components/World/BR_ZoneManagerComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UBR_ZoneManagerComponent::UBR_ZoneManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UBR_ZoneManagerComponent::StartZones(UDataTable* OuterPhases, const FVector& Origin)
{
	if (!IsServer())
	{
		return;
	}

	CachedPhases.Reset();
	UDataTable* Table = OuterPhases ? OuterPhases : OuterZonePhases.Get();
	if (Table)
	{
		static const FString Context(TEXT("BR_OuterZones"));
		TArray<FBR_OuterZonePhaseRow*> Rows;
		Table->GetAllRows(Context, Rows);
		for (const FBR_OuterZonePhaseRow* Row : Rows)
		{
			if (Row)
			{
				CachedPhases.Add(*Row);
			}
		}
	}

	ZoneCenter = Origin;
	bZoneActive = true;
	CurrentPhaseIndex = 0;
	ScheduleNextPhase();
	SetComponentTickEnabled(true);
}

void UBR_ZoneManagerComponent::DeactivateZones()
{
	if (!IsServer())
	{
		return;
	}
	bZoneActive = false;
	bIsShrinking = false;
	SetComponentTickEnabled(false);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PhaseStartHandle);
	}
}

bool UBR_ZoneManagerComponent::IsPointInsideSafeZone(const FVector& Location) const
{
	if (!bZoneActive)
	{
		return true;
	}
	const FVector Flat = FVector(Location.X, Location.Y, ZoneCenter.Z);
	return FVector::Dist2D(Flat, ZoneCenter) <= CurrentRadius;
}

void UBR_ZoneManagerComponent::ScheduleNextPhase()
{
	if (!CachedPhases.IsValidIndex(CurrentPhaseIndex) || !GetWorld())
	{
		return;
	}

	const FBR_OuterZonePhaseRow& Phase = CachedPhases[CurrentPhaseIndex];
	GetWorld()->GetTimerManager().SetTimer(
		PhaseStartHandle,
		FTimerDelegate::CreateUObject(this, &UBR_ZoneManagerComponent::BeginPhase, CurrentPhaseIndex),
		FMath::Max(0.01f, Phase.StartDelay),
		false);
}

void UBR_ZoneManagerComponent::BeginPhase(int32 PhaseIndex)
{
	if (!CachedPhases.IsValidIndex(PhaseIndex))
	{
		return;
	}

	const FBR_OuterZonePhaseRow& Phase = CachedPhases[PhaseIndex];
	CurrentPhaseIndex = PhaseIndex;
	PhaseStartRadius = Phase.InitialRadius;
	CurrentRadius = Phase.InitialRadius;
	TargetRadius = Phase.TargetRadius;
	ShrinkDuration = Phase.ShrinkDuration;
	ShrinkElapsed = 0.0f;
	DamagePerSecond = Phase.DamagePerSecond;
	bIsShrinking = ShrinkDuration > 0.0f;

	const float Offset = Phase.CenterRandomOffsetRadius;
	if (Offset > 0.0f)
	{
		const FVector2D Rand = FMath::RandPointInCircle(Offset);
		ZoneCenter += FVector(Rand.X, Rand.Y, 0.0f);
	}

	++CurrentPhaseIndex;
	if (CachedPhases.IsValidIndex(CurrentPhaseIndex))
	{
		GetWorld()->GetTimerManager().SetTimer(
			PhaseStartHandle,
			FTimerDelegate::CreateUObject(this, &UBR_ZoneManagerComponent::BeginPhase, CurrentPhaseIndex),
			ShrinkDuration + 1.0f,
			false);
	}
}

void UBR_ZoneManagerComponent::ApplyOutsideDamage(float DeltaTime)
{
	if (!IsServer() || !bZoneActive || DamagePerSecond <= 0.0f || !GetWorld())
	{
		return;
	}

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || IsPointInsideSafeZone(Pawn->GetActorLocation()))
		{
			continue;
		}

		if (UBR_DamageReceiverComponent* Damage = Pawn->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			Damage->ReceiveDamage(DamagePerSecond * DeltaTime, (ZoneCenter - Pawn->GetActorLocation()).GetSafeNormal(), false);
		}
	}
}

void UBR_ZoneManagerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsServer() || !bZoneActive)
	{
		return;
	}

	if (bIsShrinking && ShrinkDuration > 0.0f)
	{
		ShrinkElapsed = FMath::Min(ShrinkDuration, ShrinkElapsed + DeltaTime);
		const float Alpha = ShrinkElapsed / ShrinkDuration;
		CurrentRadius = FMath::Lerp(PhaseStartRadius, TargetRadius, Alpha);
		if (ShrinkElapsed >= ShrinkDuration)
		{
			bIsShrinking = false;
			CurrentRadius = TargetRadius;
		}
	}

	ApplyOutsideDamage(DeltaTime);
}

void UBR_ZoneManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_ZoneManagerComponent, bZoneActive);
	DOREPLIFETIME(UBR_ZoneManagerComponent, ZoneCenter);
	DOREPLIFETIME(UBR_ZoneManagerComponent, CurrentRadius);
	DOREPLIFETIME(UBR_ZoneManagerComponent, TargetRadius);
	DOREPLIFETIME(UBR_ZoneManagerComponent, DamagePerSecond);
	DOREPLIFETIME(UBR_ZoneManagerComponent, CurrentPhaseIndex);
}
