#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSCombatTypes.h"
#include "MTPSCombatPlayerScoreComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSCombatOnPlayerStatsChanged, const FMTPSCombatPlayerMatchStats&, NewStats);

/**
 * Per-player replicated match stats, meant to live on PlayerState.
 * Keeps replication cheap vs. replicating large maps from GameState.
 */
UCLASS(ClassGroup = (MTPSCombat), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MTPSCOMBAT_API UMTPSCombatPlayerScoreComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSCombatPlayerScoreComponent();

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Score")
	FMTPSCombatOnPlayerStatsChanged OnPlayerStatsChanged;

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Score")
	const FMTPSCombatPlayerMatchStats& GetStats() const { return Stats; }

	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Score")
	void ResetStats();

	/** Server-only mutation helpers used by scoring component. */
	void ServerAddKill(int32 ScoreDelta);
	void ServerAddDeath();
	void ServerAddAssist(int32 ScoreDelta);
	void ServerAddScore(int32 ScoreDelta);

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_Stats();

private:
	UPROPERTY(ReplicatedUsing = OnRep_Stats)
	FMTPSCombatPlayerMatchStats Stats;
};

