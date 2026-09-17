#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Shared/BR_Enums.h"
#include "Shared/BR_Types.h"
#include "DA_BR_CharacterAnims.generated.h"

UCLASS(BlueprintType, meta = (DisplayName = "BR Character Anims"))
class BATTLEROYALEFRAMEWORK_API UDA_BR_CharacterAnims : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FBR_AnimationEntry Idle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FBR_AnimationEntry Walk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FBR_AnimationEntry Run;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FBR_AnimationEntry Death;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	FBR_AnimationEntry Knockdown;
};
