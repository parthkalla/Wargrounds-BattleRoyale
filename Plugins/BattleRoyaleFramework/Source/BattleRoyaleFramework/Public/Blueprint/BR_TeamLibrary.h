#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Shared/BR_Enums.h"
#include "BR_TeamLibrary.generated.h"

class ABR_PlayerState;

UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_TeamLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Teams")
	static int32 GetRosterSize(EBR_TeamSize TeamSize);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Teams", meta = (WorldContext = "WorldContextObject"))
	static int32 GetAliveTeamCount(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Teams", meta = (WorldContext = "WorldContextObject"))
	static TArray<APlayerState*> GetTeammates(const UObject* WorldContextObject, APlayerState* Player);
};
