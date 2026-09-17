#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSCombatTypes.h"
#include "MTPSCombatDeathReportComponent.generated.h"

/**
 * Pawn/Character-side helper to report death events to the server scoring component.
 * Call this from your Character BP death function.
 */
UCLASS(ClassGroup = (MTPSCombat), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatDeathReportComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatDeathReportComponent();

	/**
	 * Call on owning pawn when they die. Safe to call on client; will route to server RPC.
	 *
	 * - KillerActor: pawn/character/actor that caused death (optional)
	 * - KillInstigator: controller responsible (optional). If null, will be resolved from KillerActor if possible.
	 * - Assistants: list of assistant actors (pawns/controllers) (optional)
	 */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Score")
	void ReportDeath(
		AActor* KillerActor,
		AController* KillInstigator,
		FName WeaponId,
		FName DamageTypeId,
		bool bHeadshot,
		const TArray<AActor*>& Assistants);

	/** Resolve PlayerState for an arbitrary actor (Pawn/Controller/PlayerState). */
	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score")
	static APlayerState* ResolvePlayerStateFromActor(const AActor* Actor);

	/** When true (default), server restarts the victim's PlayerController after RespawnDelaySeconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Respawn")
	bool bEnableAutoRespawn = true;

	/** Delay before GameMode RestartPlayer runs on the server (HUD can mirror via RespawnFeedback on PlayerController). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Respawn", meta = (ClampMin = "0.0"))
	float RespawnDelaySeconds = 3.0f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Server, Reliable)
	void Server_ReportDeath(
		AActor* KillerActor,
		AController* KillInstigator,
		FName WeaponId,
		FName DamageTypeId,
		bool bHeadshot,
		const TArray<AActor*>& Assistants);

private:
	void BuildKillEvent(
		FMTPSCombatKillEvent& OutEvent,
		AActor* KillerActor,
		AController* KillInstigator,
		FName WeaponId,
		FName DamageTypeId,
		bool bHeadshot,
		const TArray<AActor*>& Assistants) const;

	FTimerHandle PendingRespawnTimerHandle;
};

