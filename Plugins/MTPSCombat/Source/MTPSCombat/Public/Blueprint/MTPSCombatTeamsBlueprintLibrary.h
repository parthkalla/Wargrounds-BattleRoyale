#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MTPSCombatTeamsBlueprintLibrary.generated.h"

class AController;
class APlayerStart;
class APlayerState;
class AMTPSCombatPlayerStart;
class AMTPSCombatPlayerStateBase;

UCLASS()
class MTPSCOMBAT_API UMTPSCombatTeamsBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Returns all `AMTPSCombatPlayerStart` in the world that match TeamId (or TeamId==0 for "any"). */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Team", meta = (WorldContext = "WorldContextObject"))
	static void GetTeamPlayerStarts(const UObject* WorldContextObject, uint8 TeamId, TArray<AMTPSCombatPlayerStart*>& OutStarts);

	/** Picks a random team player start (TeamId match, or falls back to TeamId=0, else nullptr). */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Team", meta = (WorldContext = "WorldContextObject"))
	static APlayerStart* PickPlayerStartForTeam(const UObject* WorldContextObject, uint8 TeamId);

	/** Balanced team assignment (teams are 1..NumTeams). Returns assigned team id. Server-only. */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Team", meta = (WorldContext = "WorldContextObject"))
	static uint8 AssignBalancedTeam_Server(const UObject* WorldContextObject, AMTPSCombatPlayerStateBase* PlayerState, uint8 NumTeams);

	/** Get team id from PlayerState (supports MTPSCombatPlayerStateBase or any class implementing MTPSCombatTeamInterface). */
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Team")
	static uint8 GetTeamIdFromPlayerState(const APlayerState* PlayerState);
};

