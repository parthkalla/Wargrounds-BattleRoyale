#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BR_UILibrary.generated.h"

UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_UILibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|UI")
	static FText FormatTimer(float SecondsRemaining);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|UI")
	static FText FormatPlacement(int32 Placement);
};
