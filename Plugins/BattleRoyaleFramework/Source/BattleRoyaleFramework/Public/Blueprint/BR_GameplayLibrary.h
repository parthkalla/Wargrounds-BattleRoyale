#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Shared/BR_Enums.h"
#include "BR_GameplayLibrary.generated.h"

class ABR_GameState;
class ABR_PlayerState;

UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_GameplayLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Library", meta = (WorldContext = "WorldContextObject"))
	static ABR_GameState* GetBRGameState(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Library", meta = (WorldContext = "WorldContextObject"))
	static EBR_MatchPhase GetMatchPhase(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Library", meta = (WorldContext = "WorldContextObject"))
	static int32 GetAlivePlayerCount(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Library")
	static bool IsFriendlyFireDisabled(const ABR_PlayerState* A, const ABR_PlayerState* B);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Library")
	static void ApplyDamageToActor(AActor* Target, float Damage, FVector Direction, bool bCanRevive);
};
