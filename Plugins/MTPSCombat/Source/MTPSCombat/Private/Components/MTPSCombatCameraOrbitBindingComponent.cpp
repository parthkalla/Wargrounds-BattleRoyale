#include "Components/MTPSCombatCameraOrbitBindingComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

// Optional dependency: ModularTPSFramework combat component
#include "Components/MTPSFCombatComponent.h"

UMTPSCombatCameraOrbitBindingComponent::UMTPSCombatCameraOrbitBindingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMTPSCombatCameraOrbitBindingComponent::BeginPlay()
{
	Super::BeginPlay();
}

UMTPSFCombatComponent* UMTPSCombatCameraOrbitBindingComponent::ResolveCombat() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	// If attached to PlayerController, use its pawn.
	if (APlayerController* PC = Cast<APlayerController>(OwnerActor))
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			return Pawn->FindComponentByClass<UMTPSFCombatComponent>();
		}
		return nullptr;
	}

	// If attached to Pawn/Character.
	return OwnerActor->FindComponentByClass<UMTPSFCombatComponent>();
}

float UMTPSCombatCameraOrbitBindingComponent::ApplyDeadzone(float Value, float Dz)
{
	const float Abs = FMath::Abs(Value);
	if (Abs <= Dz)
	{
		return 0.0f;
	}

	// Re-scale so it ramps from 0 after deadzone.
	const float Sign = FMath::Sign(Value);
	const float Scaled = (Abs - Dz) / FMath::Max(KINDA_SMALL_NUMBER, (1.0f - Dz));
	return Sign * FMath::Clamp(Scaled, 0.0f, 1.0f);
}

void UMTPSCombatCameraOrbitBindingComponent::InputOrbitAxis(float AxisX, float AxisY, float DeltaSeconds)
{
	if (DeltaSeconds <= KINDA_SMALL_NUMBER)
	{
		if (const UWorld* World = GetWorld())
		{
			DeltaSeconds = World->GetDeltaSeconds();
		}
	}

	if (DeltaSeconds <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float X = ApplyDeadzone(AxisX, Deadzone);
	float Y = ApplyDeadzone(AxisY, Deadzone);
	if (bInvertY)
	{
		Y *= -1.0f;
	}

	if (FMath::IsNearlyZero(X) && FMath::IsNearlyZero(Y))
	{
		return;
	}

	UMTPSFCombatComponent* Combat = ResolveCombat();
	if (!Combat)
	{
		if (bRequireMTPSFCombatComponent)
		{
			return;
		}
		return;
	}

	const float DeltaYaw = X * YawSpeedDegPerSec * DeltaSeconds;
	const float DeltaPitch = Y * PitchSpeedDegPerSec * DeltaSeconds;

	Combat->AddTopDownCameraOrbitYawDegrees(DeltaYaw);
	Combat->AddTopDownCameraOrbitPitchDegrees(DeltaPitch);
}

