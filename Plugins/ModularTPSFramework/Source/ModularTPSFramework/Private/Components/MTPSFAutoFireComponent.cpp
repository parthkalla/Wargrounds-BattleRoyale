#include "Components/MTPSFAutoFireComponent.h"

#include "Components/MTPSFCombatComponent.h"
#include "Data/DA_WeaponBehaviorConfig.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

UMTPSFAutoFireComponent::UMTPSFAutoFireComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UMTPSFAutoFireComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoFireEnabled)
	{
		SetAutoFireEnabled(true);
	}
}

void UMTPSFAutoFireComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimerHandle);
	}

	// If we were holding an automatic fire loop, release it.
	if (bHoldingAutoFire)
	{
		if (UMTPSFCombatComponent* Combat = ResolveCombat())
		{
			Combat->StopFire();
		}
	}
	bHoldingAutoFire = false;

	Super::EndPlay(EndPlayReason);
}

void UMTPSFAutoFireComponent::SetAutoFireEnabled(const bool bEnabled)
{
	bAutoFireEnabled = bEnabled;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimerHandle);
	}

	if (!bAutoFireEnabled)
	{
		if (bHoldingAutoFire)
		{
			if (UMTPSFCombatComponent* Combat = ResolveCombat())
			{
				Combat->StopFire();
			}
		}
		bHoldingAutoFire = false;
		return;
	}

	// Only drive input on the owning local pawn.
	if (!IsLocallyControlled())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			UpdateTimerHandle,
			this,
			&UMTPSFAutoFireComponent::TickAutoFire,
			FMath::Max(0.02f, UpdateIntervalSeconds),
			true);
	}
}

bool UMTPSFAutoFireComponent::IsLocallyControlled() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled();
}

UMTPSFCombatComponent* UMTPSFAutoFireComponent::ResolveCombat() const
{
	AActor* OwnerActor = GetOwner();
	return OwnerActor ? OwnerActor->FindComponentByClass<UMTPSFCombatComponent>() : nullptr;
}

bool UMTPSFAutoFireComponent::TryGetViewRay(FVector& OutStart, FVector& OutDir) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return false;
	}

	AController* Controller = Pawn->GetController();
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC)
	{
		return false;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);

	OutStart = ViewLoc;
	OutDir = ViewRot.Vector().GetSafeNormal();
	return true;
}

bool UMTPSFAutoFireComponent::TraceForTarget(const FVector& Start, const FVector& Dir, FHitResult& OutHit) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(MTPSFAutoFireTrace), true);
	Params.bTraceComplex = false;
	Params.AddIgnoredActor(GetOwner());

	const FVector End = Start + Dir * FMath::Max(100.0f, TraceDistance);
	const bool bHit = World->LineTraceSingleByChannel(OutHit, Start, End, TraceChannel, Params);
	return bHit;
}

void UMTPSFAutoFireComponent::TickAutoFire()
{
	if (!bAutoFireEnabled)
	{
		return;
	}

	if (!IsLocallyControlled())
	{
		return;
	}

	UMTPSFCombatComponent* Combat = ResolveCombat();
	if (!Combat)
	{
		return;
	}

	// Need behavior config to decide auto vs manual.
	if (!Combat->ActiveBehaviorConfig)
	{
		Combat->ResolveActiveFirePolicy();
	}
	const UDA_WeaponBehaviorConfig* Behavior = Combat->ActiveBehaviorConfig;
	if (!Behavior)
	{
		return;
	}

	FVector RayStart, RayDir;
	if (!TryGetViewRay(RayStart, RayDir))
	{
		return;
	}

	// Add intentional imprecision.
	const float ConeRad = FMath::DegreesToRadians(FMath::Max(0.0f, ExtraAimConeDegrees));
	FVector ImpreciseDir = ConeRad > KINDA_SMALL_NUMBER ? FMath::VRandCone(RayDir, ConeRad) : RayDir;

	if (ExtraAimJitterDegrees > KINDA_SMALL_NUMBER)
	{
		const float J = FMath::DegreesToRadians(ExtraAimJitterDegrees);
		const float YawJ = FMath::FRandRange(-J, J);
		const float PitchJ = FMath::FRandRange(-J, J);
		ImpreciseDir = FRotator(FMath::RadiansToDegrees(PitchJ), FMath::RadiansToDegrees(YawJ), 0.0f).RotateVector(ImpreciseDir);
		ImpreciseDir.Normalize();
	}

	FHitResult Hit;
	const bool bTraced = TraceForTarget(RayStart, ImpreciseDir, Hit);
	AActor* HitActor = bTraced ? Hit.GetActor() : nullptr;

	bool bHasTarget = (HitActor != nullptr);
	if (bRequireBlockingHit)
	{
		bHasTarget = bHasTarget && Hit.bBlockingHit;
	}
	if (bOnlyTargetPawns)
	{
		bHasTarget = bHasTarget && Cast<APawn>(HitActor) != nullptr;
	}
	if (bHasTarget && bRequireTargetHasAutoFireComponent)
	{
		UMTPSFAutoFireComponent* TargetAutoFire = HitActor ? HitActor->FindComponentByClass<UMTPSFAutoFireComponent>() : nullptr;
		bHasTarget = (TargetAutoFire != nullptr);
		if (bHasTarget && bRequireTargetAutoFireEnabled)
		{
			bHasTarget = TargetAutoFire->IsAutoFireEnabled();
		}
	}

	if (Behavior->bAutomatic)
	{
		if (bHasTarget)
		{
			if (!bHoldingAutoFire)
			{
				if (Combat->StartFire())
				{
					bHoldingAutoFire = true;
				}
			}
		}
		else
		{
			if (bHoldingAutoFire)
			{
				Combat->StopFire();
				bHoldingAutoFire = false;
			}
		}

		return;
	}

	// Manual weapon: tap at an interval while target is present.
	if (!bHasTarget)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	const double MinInterval = FMath::Max(0.05f, ManualTapIntervalSeconds);
	if (LastManualTapTimeSeconds >= 0.0 && (Now - LastManualTapTimeSeconds) < MinInterval)
	{
		return;
	}

	const bool bStarted = Combat->StartFire();
	if (bStarted)
	{
		LastManualTapTimeSeconds = Now;
	}
}

