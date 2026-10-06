#include "Components/MTPSFMantleComponent.h"

#include "Components/CapsuleComponent.h"
#include "Data/DA_MantleConfig.h"
#include "DrawDebugHelpers.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

UMTPSFMantleComponent::UMTPSFMantleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMTPSFMantleComponent::InitializeCoreComponent()
{
	Super::InitializeCoreComponent();
	bIsMantling = false;
	ActiveMantleDetection = FMTPSFMantleDetection();
	MantleElapsedSeconds = 0.0f;
	MantleDurationSeconds = 0.0f;
	ResolveMantleConfigRuntime();

	CachedCharacter = Cast<ACharacter>(GetOwner());
	CachedMovementComponent = CachedCharacter ? CachedCharacter->GetCharacterMovement() : nullptr;

	if (bAutoMantleWithoutBlueprintSetup)
	{
		SetAutoMantleEnabled(true);
	}
}

void UMTPSFMantleComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetAutoMantleEnabled(false);
	CancelMantle();
	Super::EndPlay(EndPlayReason);
}

void UMTPSFMantleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsMantling || !CachedCharacter)
	{
		return;
	}

	MantleElapsedSeconds += FMath::Max(0.0f, DeltaTime);
	const float Duration = FMath::Max(0.01f, MantleDurationSeconds);
	const float Alpha = FMath::Clamp(MantleElapsedSeconds / Duration, 0.0f, 1.0f);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);

	const FVector NewLocation = FMath::Lerp(MantleStartLocation, ActiveMantleDetection.MantleTargetLocation, SmoothAlpha);
	CachedCharacter->SetActorLocation(NewLocation, false);

	if (Alpha >= 1.0f - KINDA_SMALL_NUMBER)
	{
		FinishMantle(true);
	}
}

void UMTPSFMantleComponent::ResolveMantleConfigRuntime()
{
	ResolvedMantleConfig = MantleConfig.IsNull() ? nullptr : MantleConfig.LoadSynchronous();
}

float UMTPSFMantleComponent::GetMantleCooldownSeconds() const
{
	return ResolvedMantleConfig ? FMath::Max(0.0f, ResolvedMantleConfig->MantleCooldownSeconds) : FMath::Max(0.0f, DefaultMantleCooldownSeconds);
}

float UMTPSFMantleComponent::GetLowMantleHeightThreshold() const
{
	return ResolvedMantleConfig ? FMath::Max(0.0f, ResolvedMantleConfig->LowMantleMaxHeight) : FMath::Max(0.0f, DefaultLowMantleHeight);
}

float UMTPSFMantleComponent::GetMantleDurationSeconds(const bool bLowMantle) const
{
	if (ResolvedMantleConfig)
	{
		return bLowMantle
			? FMath::Max(0.01f, ResolvedMantleConfig->LowMantleDurationSeconds)
			: FMath::Max(0.01f, ResolvedMantleConfig->HighMantleDurationSeconds);
	}

	return bLowMantle ? FMath::Max(0.01f, DefaultLowMantleDurationSeconds) : FMath::Max(0.01f, DefaultHighMantleDurationSeconds);
}

UAnimMontage* UMTPSFMantleComponent::ResolveMantleMontage(const bool bLowMantle) const
{
	if (!ResolvedMantleConfig)
	{
		return nullptr;
	}

	const TSoftObjectPtr<UAnimMontage> MontageRef = bLowMantle ? ResolvedMantleConfig->LowMantleMontage : ResolvedMantleConfig->HighMantleMontage;
	return MontageRef.IsNull() ? nullptr : MontageRef.LoadSynchronous();
}

bool UMTPSFMantleComponent::CheckApproachAngle(const FVector& ForwardDirection, const FVector& SurfaceNormal, const float MaxApproachAngleDegrees) const
{
	if (ForwardDirection.IsNearlyZero() || SurfaceNormal.IsNearlyZero())
	{
		return false;
	}

	const FVector OpposedForward = -ForwardDirection.GetSafeNormal();
	const FVector NormalizedNormal = SurfaceNormal.GetSafeNormal();
	const float Dot = FVector::DotProduct(OpposedForward, NormalizedNormal);
	const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(FMath::Max(0.0f, MaxApproachAngleDegrees)));
	return Dot >= CosThreshold;
}

bool UMTPSFMantleComponent::EvaluateMantleInternal(FMTPSFMantleDetection& OutDetection, ACharacter* CharacterOwner, UCharacterMovementComponent* MovementComp) const
{
	OutDetection = FMTPSFMantleDetection();

	if (!CharacterOwner || !MovementComp || bIsMantling)
	{
		return false;
	}

	UWorld* World = GetWorld();
	UCapsuleComponent* CapsuleComp = CharacterOwner->GetCapsuleComponent();
	if (!World || !CapsuleComp)
	{
		return false;
	}

	if (MovementComp->MovementMode == MOVE_None || MovementComp->IsFlying() || MovementComp->IsSwimming())
	{
		return false;
	}

	const FMTPSFMantleTraceSettings TraceSettings = ResolvedMantleConfig ? ResolvedMantleConfig->TraceSettings : FMTPSFMantleTraceSettings();
	const float MaxApproachAngleDegrees = ResolvedMantleConfig ? ResolvedMantleConfig->MaxApproachAngleDegrees : 65.0f;
	const ECollisionChannel TraceChannel = ResolvedMantleConfig ? ResolvedMantleConfig->TraceChannel.GetValue() : ECC_Visibility;

	const float CapsuleRadius = CapsuleComp->GetScaledCapsuleRadius();
	const float CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
	const FVector ActorLocation = CharacterOwner->GetActorLocation();
	const float CharacterBaseZ = ActorLocation.Z - CapsuleHalfHeight;

	FVector ForwardDirection = CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
	const FVector HorizontalVelocity = FVector(CharacterOwner->GetVelocity().X, CharacterOwner->GetVelocity().Y, 0.0f);
	if (!HorizontalVelocity.IsNearlyZero())
	{
		ForwardDirection = HorizontalVelocity.GetSafeNormal();
	}

	if (ForwardDirection.IsNearlyZero())
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MTPSFMantleTrace), false, CharacterOwner);
	QueryParams.bReturnPhysicalMaterial = false;
	QueryParams.AddIgnoredActor(CharacterOwner);

	const float ChestTraceHeight = FMath::Clamp(TraceSettings.MinLedgeHeight + 20.0f, 20.0f, TraceSettings.MaxLedgeHeight);
	const FVector WallTraceStart = FVector(ActorLocation.X, ActorLocation.Y, CharacterBaseZ + ChestTraceHeight);
	const FVector WallTraceEnd = WallTraceStart + (ForwardDirection * (CapsuleRadius + TraceSettings.ForwardTraceDistance));
	const FCollisionShape WallTraceShape = FCollisionShape::MakeSphere(FMath::Max(8.0f, CapsuleRadius * 0.35f));

	FHitResult WallHit;
	const bool bWallHit = World->SweepSingleByChannel(
		WallHit,
		WallTraceStart,
		WallTraceEnd,
		FQuat::Identity,
		TraceChannel,
		WallTraceShape,
		QueryParams);

	if (bDrawDebugTraces)
	{
		DrawDebugLine(World, WallTraceStart, WallTraceEnd, bWallHit ? FColor::Green : FColor::Red, false, 0.08f, 0, 1.5f);
	}

	if (!bWallHit || !CheckApproachAngle(ForwardDirection, WallHit.ImpactNormal, MaxApproachAngleDegrees))
	{
		return false;
	}

	const float VerticalProbeHeight = TraceSettings.MaxLedgeHeight + CapsuleHalfHeight + 40.0f;
	const FVector LedgeTraceStart = WallHit.ImpactPoint + (ForwardDirection * (CapsuleRadius + 6.0f)) + FVector::UpVector * VerticalProbeHeight;
	const FVector LedgeTraceEnd = LedgeTraceStart - FVector::UpVector * (VerticalProbeHeight + TraceSettings.MaxLedgeHeight + 80.0f);

	FHitResult LedgeHit;
	const bool bLedgeHit = World->LineTraceSingleByChannel(LedgeHit, LedgeTraceStart, LedgeTraceEnd, TraceChannel, QueryParams);

	if (bDrawDebugTraces)
	{
		DrawDebugLine(World, LedgeTraceStart, LedgeTraceEnd, bLedgeHit ? FColor::Cyan : FColor::Red, false, 0.08f, 0, 1.5f);
	}

	if (!bLedgeHit)
	{
		return false;
	}

	const float MantleHeight = LedgeHit.ImpactPoint.Z - CharacterBaseZ;
	if (MantleHeight < TraceSettings.MinLedgeHeight || MantleHeight > TraceSettings.MaxLedgeHeight)
	{
		return false;
	}

	const FVector MantleTargetLocation = LedgeHit.ImpactPoint + (ForwardDirection * (CapsuleRadius + TraceSettings.ClearanceDepth)) + FVector::UpVector * (CapsuleHalfHeight + 2.0f);
	const float ClearanceRadius = FMath::Max(8.0f, CapsuleRadius - TraceSettings.CapsuleRadiusPadding);
	const FCollisionShape ClearanceShape = FCollisionShape::MakeCapsule(ClearanceRadius, CapsuleHalfHeight);
	const bool bBlockedAtTarget = World->OverlapBlockingTestByChannel(
		MantleTargetLocation,
		FQuat::Identity,
		ECC_Pawn,
		ClearanceShape,
		QueryParams);

	if (bDrawDebugTraces)
	{
		DrawDebugCapsule(World, MantleTargetLocation, CapsuleHalfHeight, ClearanceRadius, FQuat::Identity, bBlockedAtTarget ? FColor::Red : FColor::Green, false, 0.08f, 0, 1.0f);
	}

	if (bBlockedAtTarget)
	{
		return false;
	}

	OutDetection.bCanMantle = true;
	OutDetection.MantleTargetLocation = MantleTargetLocation;
	OutDetection.LedgeLocation = LedgeHit.ImpactPoint;
	OutDetection.SurfaceNormal = WallHit.ImpactNormal;
	OutDetection.MantleHeight = MantleHeight;
	OutDetection.bIsLowMantle = MantleHeight <= GetLowMantleHeightThreshold();
	return true;
}

bool UMTPSFMantleComponent::EvaluateMantle(FMTPSFMantleDetection& OutDetection) const
{
	ACharacter* CharacterOwner = CachedCharacter ? CachedCharacter.Get() : Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* MovementComp = CachedMovementComponent ? CachedMovementComponent.Get() : (CharacterOwner ? CharacterOwner->GetCharacterMovement() : nullptr);
	return EvaluateMantleInternal(OutDetection, CharacterOwner, MovementComp);
}

void UMTPSFMantleComponent::StartMantle(const FMTPSFMantleDetection& Detection, ACharacter* CharacterOwner, UCharacterMovementComponent* MovementComp)
{
	if (!CharacterOwner || !MovementComp)
	{
		FinishMantle(false);
		return;
	}

	ActiveMantleDetection = Detection;
	bIsMantling = true;
	MantleElapsedSeconds = 0.0f;
	MantleDurationSeconds = GetMantleDurationSeconds(Detection.bIsLowMantle);
	MantleStartLocation = CharacterOwner->GetActorLocation();

	if (UWorld* World = GetWorld())
	{
		LastMantleTimestamp = World->GetTimeSeconds();
	}

	MovementModeBeforeMantle = MovementComp->MovementMode;
	CustomMovementModeBeforeMantle = MovementComp->CustomMovementMode;

	if (bDisableMovementDuringMantle)
	{
		MovementComp->StopMovementImmediately();
		MovementComp->DisableMovement();
	}

	if (UAnimMontage* Montage = ResolveMantleMontage(Detection.bIsLowMantle))
	{
		CharacterOwner->PlayAnimMontage(Montage);
	}

	SetComponentTickEnabled(true);
	OnMantleStarted.Broadcast(Detection);
	BP_OnMantleStarted(Detection);
}

void UMTPSFMantleComponent::FinishMantle(const bool bSuccess)
{
	if (!bIsMantling)
	{
		return;
	}

	bIsMantling = false;
	SetComponentTickEnabled(false);

	if (CachedCharacter)
	{
		if (bSuccess)
		{
			CachedCharacter->SetActorLocation(ActiveMantleDetection.MantleTargetLocation, false);
		}

		if (CachedMovementComponent && bDisableMovementDuringMantle)
		{
			const EMovementMode RestoreMode = bSuccess ? MOVE_Walking : static_cast<EMovementMode>(MovementModeBeforeMantle.GetValue());
			CachedMovementComponent->SetMovementMode(RestoreMode, CustomMovementModeBeforeMantle);
		}
	}

	OnMantleEnded.Broadcast(bSuccess, ActiveMantleDetection.bIsLowMantle);
	BP_OnMantleFinished(bSuccess);
	ActiveMantleDetection = FMTPSFMantleDetection();
}

bool UMTPSFMantleComponent::TryMantle()
{
	if (bIsMantling)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (World && (World->GetTimeSeconds() - LastMantleTimestamp) < GetMantleCooldownSeconds())
	{
		return false;
	}

	ACharacter* CharacterOwner = CachedCharacter ? CachedCharacter.Get() : Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* MovementComp = CachedMovementComponent ? CachedMovementComponent.Get() : (CharacterOwner ? CharacterOwner->GetCharacterMovement() : nullptr);

	FMTPSFMantleDetection Detection;
	if (!EvaluateMantleInternal(Detection, CharacterOwner, MovementComp))
	{
		BP_OnMantleFinished(false);
		return false;
	}

	StartMantle(Detection, CharacterOwner, MovementComp);
	return true;
}

bool UMTPSFMantleComponent::TryMantleOrJump()
{
	if (TryMantle())
	{
		return true;
	}

	if (ACharacter* CharacterOwner = CachedCharacter ? CachedCharacter.Get() : Cast<ACharacter>(GetOwner()))
	{
		CharacterOwner->Jump();
	}

	return false;
}

void UMTPSFMantleComponent::CancelMantle()
{
	FinishMantle(false);
}

void UMTPSFMantleComponent::AutoMantleTick()
{
	if (!bAutoMantleWithoutBlueprintSetup || bIsMantling)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World && (World->GetTimeSeconds() - LastMantleTimestamp) < GetMantleCooldownSeconds())
	{
		return;
	}

	ACharacter* CharacterOwner = CachedCharacter ? CachedCharacter.Get() : Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* MovementComp = CachedMovementComponent ? CachedMovementComponent.Get() : (CharacterOwner ? CharacterOwner->GetCharacterMovement() : nullptr);
	if (!CharacterOwner || !MovementComp)
	{
		return;
	}

	if (!(MovementComp->IsMovingOnGround() || MovementComp->IsFalling()))
	{
		return;
	}

	const float MinForwardSpeed = ResolvedMantleConfig ? ResolvedMantleConfig->MinForwardSpeedForAutoMantle : 160.0f;
	FVector HorizontalVelocity = CharacterOwner->GetVelocity();
	HorizontalVelocity.Z = 0.0f;
	if (HorizontalVelocity.Size() < MinForwardSpeed)
	{
		return;
	}

	const float ForwardDotVelocity = FVector::DotProduct(HorizontalVelocity.GetSafeNormal(), CharacterOwner->GetActorForwardVector().GetSafeNormal2D());
	if (ForwardDotVelocity < 0.35f)
	{
		return;
	}

	FMTPSFMantleDetection Detection;
	if (EvaluateMantleInternal(Detection, CharacterOwner, MovementComp))
	{
		StartMantle(Detection, CharacterOwner, MovementComp);
	}
}

void UMTPSFMantleComponent::SetAutoMantleEnabled(const bool bEnabled)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(AutoMantleTimerHandle);

	if (!bEnabled)
	{
		return;
	}

	ResolveMantleConfigRuntime();
	if (ResolvedMantleConfig && !ResolvedMantleConfig->bEnableAutoMantle)
	{
		return;
	}

	const float Interval = ResolvedMantleConfig ? FMath::Max(0.02f, ResolvedMantleConfig->AutoMantleCheckIntervalSeconds) : 0.05f;
	World->GetTimerManager().SetTimer(AutoMantleTimerHandle, this, &UMTPSFMantleComponent::AutoMantleTick, Interval, true, Interval);
}
