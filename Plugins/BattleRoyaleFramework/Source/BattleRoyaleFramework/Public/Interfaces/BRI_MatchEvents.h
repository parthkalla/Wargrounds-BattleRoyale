#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Shared/BR_Enums.h"
#include "BRI_MatchEvents.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UBRI_MatchEvents : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALEFRAMEWORK_API IBRI_MatchEvents
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	void OnMatchPhaseChanged(EBR_MatchPhase NewPhase);
};
