#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/MTPSFTypes.h"
#include "DA_WeaponAttachmentDefinition.generated.h"

UCLASS(BlueprintType)
class MODULARTPSFRAMEWORK_API UDA_WeaponAttachmentDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FName AttachmentId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	EMTPSFWeaponAttachmentType AttachmentType = EMTPSFWeaponAttachmentType::Other;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FName TargetSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	TSoftClassPtr<AActor> AttachmentActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FTransform RelativeTransformOffset = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	bool bEnableCollision = false;
};

