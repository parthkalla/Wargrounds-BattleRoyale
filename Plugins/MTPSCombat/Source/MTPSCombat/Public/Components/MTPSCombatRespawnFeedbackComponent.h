#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSCombatRespawnFeedbackComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSCombatOnRespawnCountdown, float, SecondsRemaining, float, TotalSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMTPSCombatOnRespawnCountdownFinished);

/**
 * Attach to PlayerController (same as HUD owner). Server tells this component to run a client-only countdown
 * while MTPSCombatDeathReportComponent schedules respawn on the server.
 */
UCLASS(ClassGroup = (MTPSCombat), BlueprintType, meta = (BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatRespawnFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatRespawnFeedbackComponent();

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Respawn")
	FMTPSCombatOnRespawnCountdown OnRespawnCountdown;

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Respawn")
	FMTPSCombatOnRespawnCountdownFinished OnRespawnCountdownFinished;

	/** Server -> owning client: start HUD countdown (matches DeathReport respawn delay). */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Respawn")
	void NotifyRespawnCountdownFromServer(float TotalSeconds);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Client, Reliable)
	void Client_BeginRespawnCountdown(float TotalSeconds);

private:
	void ClearCountdownTimers();
	void HandleCountdownSecondTick();

	UPROPERTY(Transient)
	float ActiveTotalSeconds = 0.0f;

	UPROPERTY(Transient)
	float ActiveRemainingSeconds = 0.0f;

	FTimerHandle CountdownSecondTimerHandle;
};
