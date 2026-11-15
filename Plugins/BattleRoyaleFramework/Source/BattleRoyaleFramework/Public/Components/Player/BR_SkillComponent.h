#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_SkillComponent.generated.h"

class UDA_BR_Skill;

USTRUCT(BlueprintType)
struct FBRSkillRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skill")
	FName SkillId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skill")
	int32 Charges = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skill")
	float CooldownEndServerTime = 0.0f;
};

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_SkillComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_SkillComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skills")
	bool ActivateSelectedSkill();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skills")
	bool ActivateSkill(EBR_SkillSlot Slot);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerActivateSkill(EBR_SkillSlot Slot);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skills")
	void SelectSkillSlot(EBR_SkillSlot Slot);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skills")
	bool HasSkillLoadout() const { return SkillDefinitions.Num() > 0; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skills")
	float GetCooldownRemaining(EBR_SkillSlot Slot) const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skills")
	int32 GetCharges(EBR_SkillSlot Slot) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Skills")
	TArray<TSoftObjectPtr<UDA_BR_Skill>> SkillDefinitions;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Skills")
	EBR_SkillSlot SelectedSlot = EBR_SkillSlot::Primary;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Skills")
	TArray<FBRSkillRuntimeState> RuntimeStates;

private:
	void InitializeRuntimeStates();
	int32 FindSkillIndex(EBR_SkillSlot Slot) const;
	UDA_BR_Skill* LoadSkill(int32 Index) const;
	void ActivateSkillServer(EBR_SkillSlot Slot);
};
