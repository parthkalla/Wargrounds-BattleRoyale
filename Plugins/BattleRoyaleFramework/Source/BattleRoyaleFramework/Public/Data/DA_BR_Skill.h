#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Shared/BR_Enums.h"
#include "DA_BR_Skill.generated.h"

UCLASS(BlueprintType, meta = (DisplayName = "BR Player Skill"))
class BATTLEROYALEFRAMEWORK_API UDA_BR_Skill : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Identity")
	FName SkillId = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Identity")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Identity", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Rules")
	EBR_SkillSlot Slot = EBR_SkillSlot::Primary;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Rules")
	EBR_SkillEffect Effect = EBR_SkillEffect::Dash;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Rules", meta = (ClampMin = "0.0"))
	float CooldownSeconds = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Rules", meta = (ClampMin = "1"))
	int32 MaxCharges = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Rules", meta = (ClampMin = "0"))
	int32 StartingCharges = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Effect", meta = (ClampMin = "0.0"))
	float Magnitude = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Effect", meta = (ClampMin = "0.0"))
	float DurationSeconds = 0.0f;
};
