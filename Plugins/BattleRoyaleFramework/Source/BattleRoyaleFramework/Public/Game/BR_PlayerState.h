#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Shared/BR_Enums.h"
#include "BR_PlayerState.generated.h"

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_PlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ABR_PlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|PlayerState")
	void SetTeamId(int32 NewTeamId);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|PlayerState")
	void AddKill();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|PlayerState")
	void MarkEliminated(int32 InPlacement);

	UPROPERTY(ReplicatedUsing = OnRep_TeamId, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	int32 TeamId = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_KillCount, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	int32 KillCount = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Placement, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	int32 Placement = 0;

	UPROPERTY(ReplicatedUsing = OnRep_IsEliminated, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	bool bIsEliminated = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	bool bIsSpectating = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	bool bHasLanded = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|PlayerState")
	EBR_PowerType EquippedPower = EBR_PowerType::None;

protected:
	UFUNCTION() void OnRep_TeamId();
	UFUNCTION() void OnRep_KillCount();
	UFUNCTION() void OnRep_Placement();
	UFUNCTION() void OnRep_IsEliminated();
};
