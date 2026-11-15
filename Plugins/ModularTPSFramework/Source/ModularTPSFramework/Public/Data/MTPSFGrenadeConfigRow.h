#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MTPSFGrenadeConfigRow.generated.h"

class UDA_GrenadeDefinition;

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFGrenadeConfigRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade")
	FName GrenadeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grenade")
	TSoftObjectPtr<UDA_GrenadeDefinition> Definition;
};
