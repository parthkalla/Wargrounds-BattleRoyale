#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSCompetitiveRulesTypes.h"

class APlayerState;

#include "FPSCompetitivePlayerStateRulesComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFPSCompetitiveOnPlayerMoneyChanged, int32, OldMoney, int32, NewMoney);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FFPSCompetitiveOnPlayerTeamChanged, EFPSCompetitiveTeam, OldTeam, EFPSCompetitiveTeam, NewTeam);

/**
 * Lives on PlayerState (recommended). Replicates money, team, loss streak, and round-alive flag for economy + CS-style bookkeeping.
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitivePlayerStateRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitivePlayerStateRulesComponent();

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Player")
	FFPSCompetitiveOnPlayerMoneyChanged OnMoneyChanged;

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Player")
	FFPSCompetitiveOnPlayerTeamChanged OnTeamChanged;

	UFUNCTION(BlueprintPure, Category = "Competitive|Player")
	EFPSCompetitiveTeam GetTeam() const { return RulesRep.Team; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Player")
	int32 GetMoney() const { return RulesRep.Money; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Player")
	int32 GetConsecutiveRoundLosses() const { return RulesRep.ConsecutiveRoundLosses; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Player")
	bool IsAliveThisRound() const { return RulesRep.bIsAliveThisRound; }

	/** Server only: sets replicated team. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerSetTeam(EFPSCompetitiveTeam NewTeam);

	/** Server only: absolute money set (clamped >= 0). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerSetMoney(int32 NewMoney);

	/** Server only: adds delta (can be negative; clamps result >= 0). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerAddMoney(int32 DeltaMoney);

	/**
	 * Server only: spends money if affordable.
	 * @return true if deducted.
	 */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	bool ServerTrySpendMoney(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerSetAliveThisRound(bool bAlive);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerSetConsecutiveLosses(int32 Count);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerIncrementConsecutiveLosses();

	UFUNCTION(BlueprintCallable, Category = "Competitive|Player")
	void ServerResetConsecutiveLosses();

	/** Approximate CS-style loss bonus given current streak (configurable curve). */
	UFUNCTION(BlueprintPure, Category = "Competitive|Player")
	int32 GetLossBonusMoneyForStreak() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Economy")
	TArray<int32> LossBonusCurve = { 1400, 1900, 2400, 2900, 3400 };

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_RulesRep();

	UPROPERTY(ReplicatedUsing = OnRep_RulesRep, BlueprintReadOnly, Category = "Competitive|Player", meta = (AllowPrivateAccess = "true"))
	FFPSCompetitivePlayerRulesRepState RulesRep;

	bool HasAuthorityOwner() const;

	FFPSCompetitivePlayerRulesRepState ClientPreviousRulesRep;
};
