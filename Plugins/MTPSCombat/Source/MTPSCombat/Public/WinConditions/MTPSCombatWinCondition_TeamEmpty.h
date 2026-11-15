#pragma once

#include "CoreMinimal.h"
#include "WinConditions/MTPSCombatWinConditionBase.h"
#include "MTPSCombatWinCondition_TeamEmpty.generated.h"

/**
 * Ends match if all players from a team leave (0 active players).
 * Requires team ids via MTPSCombatTeamInterface on PlayerState or Pawn.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API UMTPSCombatWinCondition_TeamEmpty : public UMTPSCombatWinConditionBase
{
	GENERATED_BODY()

public:
	/** Teams to consider. If empty, will consider any team ids encountered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	TArray<uint8> TrackedTeams;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	FName Reason = FName(TEXT("TeamEmpty"));

	/** Whether to ignore spectators when counting players. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|WinCondition")
	bool bIgnoreSpectators = true;

	virtual bool EvaluateCondition_Implementation(
		UMTPSCombatMatchComponent* Match,
		UMTPSCombatScoringComponent* Scoring,
		FMTPSCombatMatchResult& Result) const override;
};

