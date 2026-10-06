#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "FPSCompetitiveRulesTypes.h"

#include "FPSCompetitiveBuyMenuTypes.generated.h"

/**
 * One row in a DataTable used to populate the buy menu.
 * Row Name in the DataTable editor is the purchase id (FName) used with RequestPurchase.
 */
USTRUCT(BlueprintType)
struct FFPSCompetitiveBuyMenuItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buy Menu")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buy Menu", meta = (ClampMin = "0"))
	int32 Cost = 0;

	/** If None, both teams may purchase (subject to your own Blueprint rules). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buy Menu")
	EFPSCompetitiveTeam AllowedTeam = EFPSCompetitiveTeam::None;

	/** Optional actor to spawn / attach when purchase succeeds (rifle pickup, weapon actor, etc.). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buy Menu")
	TSubclassOf<AActor> WeaponActorClass;

	/** Optional slot id for inventory systems (kept as Name for easy DataTable authoring). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buy Menu")
	FName LoadoutSlotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buy Menu")
	bool bRequiresPreviousRoundWin = false;
};
