#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSCompetitiveRulesTypes.h"

class APlayerState;

#include "FPSCompetitiveBombRulesComponent.generated.h"

/**
 * Lives on GameState (recommended). Server-authoritative bomb phases with replicated state for UI / logic.
 * Plant/defuse validation is intentionally Blueprint-extensible (native events).
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitiveBombRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitiveBombRulesComponent();

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Bomb")
	FFPSCompetitiveOnBombPhaseChanged OnBombPhaseChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Bomb", meta = (ClampMin = "0.1"))
	float FuseDurationSeconds = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Bomb", meta = (ClampMin = "0.1"))
	float DefaultDefuseDurationSeconds = 10.0f;

	UFUNCTION(BlueprintPure, Category = "Competitive|Bomb")
	EFPSCompetitiveBombPhase GetBombPhase() const { return BombRep.BombPhase; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Bomb")
	APlayerState* GetCarrierPlayerState() const { return BombRep.CarrierPlayerState; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Bomb")
	FVector GetPlantLocation() const { return BombRep.PlantLocation; }

	UFUNCTION(BlueprintPure, Category = "Competitive|Bomb")
	float GetRemainingFuseSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Competitive|Bomb")
	float GetRemainingDefuseSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Competitive|Bomb")
	bool HasActiveDefuseTimer() const;

	/** Server: reset to inactive (new round). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerResetBombForNewRound();

	/** Server: spawn bomb in world / at origin for pickup flows. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerSpawnBombInWorld(FVector WorldLocation);

	/** Server: give bomb to a living T player (or any player if you override rules in Blueprint). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerGiveBombToPlayer(APlayerState* PlayerState);

	/** Server: attempt plant at location (calls CanPlantAtLocation). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	bool ServerTryPlantBomb(APlayerState* Planter, FVector WorldLocation);

	/** Server: mark defused (CT win). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerMarkDefused(APlayerState* Defuser);

	/** Server: mark detonated (T win). Call from explosion effect / timer. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerMarkDetonated();

	/** Server: drop bomb at location (carrier cleared). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerDropBombAt(FVector WorldLocation);

	/** Server: begin defuse timer (does not auto-complete; poll GetRemainingDefuseSeconds or use a timer then call ServerMarkDefused). */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerBeginDefuse(APlayerState* Defuser, float OptionalDefuseDurationSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Competitive|Bomb")
	void ServerCancelDefuse();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_BombRep();

	UPROPERTY(ReplicatedUsing = OnRep_BombRep, BlueprintReadOnly, Category = "Competitive|Bomb", meta = (AllowPrivateAccess = "true"))
	FFPSCompetitiveBombRepState BombRep;

	UFUNCTION(BlueprintNativeEvent, Category = "Competitive|Bomb")
	bool CanPlantAtLocation(APlayerState* Planter, FVector WorldLocation) const;

	/** Optional native filter for who may plant (default: planter is valid and bomb is carried). */
	UFUNCTION(BlueprintNativeEvent, Category = "Competitive|Bomb")
	bool CanPlayerPlant(APlayerState* Planter) const;

	bool HasAuthorityOwner() const;

	void NotifyBombPhaseFromAuthority(EFPSCompetitiveBombPhase OldPhase, EFPSCompetitiveBombPhase NewPhase);

	EFPSCompetitiveBombPhase ClientSideLastKnownBombPhase = EFPSCompetitiveBombPhase::Inactive;
};
