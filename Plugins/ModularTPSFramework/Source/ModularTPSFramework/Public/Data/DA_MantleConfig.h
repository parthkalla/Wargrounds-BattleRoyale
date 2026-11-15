#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/MTPSFTypes.h"
#include "DA_MantleConfig.generated.h"

class UAnimMontage;

UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_MantleConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle")
	FMTPSFMantleTraceSettings TraceSettings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle")
	TSoftObjectPtr<UAnimMontage> LowMantleMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle")
	TSoftObjectPtr<UAnimMontage> HighMantleMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle", meta = (ClampMin = "0.0"))
	float MaxApproachAngleDegrees = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle", meta = (ClampMin = "0.0"))
	float LowMantleMaxHeight = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle", meta = (ClampMin = "0.01"))
	float LowMantleDurationSeconds = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle", meta = (ClampMin = "0.01"))
	float HighMantleDurationSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle", meta = (ClampMin = "0.01"))
	float MantleCooldownSeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Auto")
	bool bEnableAutoMantle = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Auto", meta = (ClampMin = "0.02"))
	float AutoMantleCheckIntervalSeconds = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Auto", meta = (ClampMin = "0.0"))
	float MinForwardSpeedForAutoMantle = 160.0f;
};
