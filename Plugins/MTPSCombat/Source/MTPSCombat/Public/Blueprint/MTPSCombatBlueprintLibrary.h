#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MTPSCombatTypes.h"
#include "MTPSCombatBlueprintLibrary.generated.h"

class UMTPSCombatScoringComponent;

UCLASS()
class MTPSCOMBAT_API UMTPSCombatBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score", meta = (WorldContext = "WorldContextObject"))
	static UMTPSCombatScoringComponent* GetScoringComponent(const UObject* WorldContextObject);

	/** Convenience wrapper for calling RegisterKill on the scoring component. */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Score", meta = (WorldContext = "WorldContextObject"))
	static bool RegisterKill(const UObject* WorldContextObject, const FMTPSCombatKillEvent& KillEvent);
};

