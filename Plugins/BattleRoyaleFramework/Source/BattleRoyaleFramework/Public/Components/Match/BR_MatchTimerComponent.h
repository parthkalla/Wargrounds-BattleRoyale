#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_MatchTimerComponent.generated.h"

class UDA_BR_MatchRules;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBRTimerUpdatedSignature, float, LobbyTimeRemaining, float, MatchTimeRemaining);

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_MatchTimerComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_MatchTimerComponent(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Timers")
	void StartLobbyTimer(float DurationSeconds);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Timers")
	void StartMatchTimer(float DurationSeconds);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Timers")
	void ClearTimers();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Timers")
	float GetLobbyTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Timers")
	float GetMatchTimeRemaining() const;

	UPROPERTY(ReplicatedUsing = OnRep_LobbyEndTime, BlueprintReadOnly, Category = "BattleRoyale|Timers")
	float LobbyEndServerTime = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_MatchEndTime, BlueprintReadOnly, Category = "BattleRoyale|Timers")
	float MatchEndServerTime = 0.0f;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Timers")
	FBRTimerUpdatedSignature OnTimersUpdated;

protected:
	UFUNCTION()
	void OnRep_LobbyEndTime();

	UFUNCTION()
	void OnRep_MatchEndTime();

	float GetServerTime() const;
};
