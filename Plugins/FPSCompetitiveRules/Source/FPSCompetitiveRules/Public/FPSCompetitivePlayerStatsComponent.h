#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSCompetitiveRulesTypes.h"

class APlayerState;

#include "FPSCompetitivePlayerStatsComponent.generated.h"

/**
 * Lives on PlayerState. Tracks kills, deaths, assists, and last killer for scoreboards / TDM.
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitivePlayerStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitivePlayerStatsComponent();

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Stats")
	FFPSCompetitiveOnPlayerStatsChanged OnStatsChanged;

	UFUNCTION(BlueprintPure, Category = "Competitive|Stats")
	int32 GetKills() const { return StatsRep.Kills; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Stats")
	int32 GetDeaths() const { return StatsRep.Deaths; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Stats")
	int32 GetAssists() const { return StatsRep.Assists; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Stats")
	APlayerState* GetLastKilledByPlayerState() const { return StatsRep.LastKilledByPlayerState; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Stats")
	FFPSCompetitivePlayerStatsRepState GetStatsState() const { return StatsRep; }

	UFUNCTION(BlueprintCallable, Category = "Competitive|Stats")
	void ServerResetStats();

	UFUNCTION(BlueprintCallable, Category = "Competitive|Stats")
	void ServerAddKill(int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Stats")
	void ServerAddDeath(int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Stats")
	void ServerAddAssist(int32 Count = 1);

	/** Server: increments deaths and stores who eliminated this player. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Stats")
	void ServerRegisterKilledBy(APlayerState* KillerPlayerState);

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_StatsRep();

	UPROPERTY(ReplicatedUsing = OnRep_StatsRep, BlueprintReadOnly, Category = "Competitive|Stats", meta = (AllowPrivateAccess = "true"))
	FFPSCompetitivePlayerStatsRepState StatsRep;

	FFPSCompetitivePlayerStatsRepState ClientPreviousStatsRep;

	bool HasAuthorityOwner() const;

	void BroadcastStatsIfChanged();
};
