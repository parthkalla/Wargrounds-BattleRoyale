#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DA_WeaponAttachmentSet.generated.h"

class UDA_WeaponAttachmentDefinition;

UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_WeaponAttachmentSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachments")
	TArray<TSoftObjectPtr<UDA_WeaponAttachmentDefinition>> Attachments;
};

