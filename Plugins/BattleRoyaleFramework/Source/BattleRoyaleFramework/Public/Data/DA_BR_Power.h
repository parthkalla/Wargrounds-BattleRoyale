#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Shared/BR_Enums.h"
#include "DA_BR_Power.generated.h"

UCLASS(BlueprintType, meta = (DisplayName = "BR Power"))
class BATTLEROYALEFRAMEWORK_API UDA_BR_Power : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	EBR_PowerType PowerType = EBR_PowerType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	float Cooldown = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	float Magnitude = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	FText DisplayName;
};
