#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSCombatPlayerScoreComponent.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/MTPSCombatTeamInterface.h"
#include "MTPSCombatPlayerStateBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSCombatOnTeamChanged, uint8, NewTeamId);

/**
 * Minimal PlayerState that stores a replicated TeamId for MTPSCombat.
 * Use this as your PlayerState parent to make team logic automatic.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API AMTPSCombatPlayerStateBase : public APlayerState, public IMTPSCombatTeamInterface
{
	GENERATED_BODY()

public:
	AMTPSCombatPlayerStateBase();

	UPROPERTY(BlueprintAssignable, Category = "MTPSCombat|Team")
	FMTPSCombatOnTeamChanged OnTeamChanged;

	/** Returns replicated TeamId. */
	virtual uint8 GetMTPSCombatTeamId_Implementation() const override { return TeamId; }

	/** Server-only. Prefer calling this from GameMode/team assignment. */
	UFUNCTION(BlueprintCallable, Category = "MTPSCombat|Team")
	void ServerSetTeamId(uint8 NewTeamId);

	UFUNCTION(BlueprintPure, Category = "MTPSCombat|Team")
	uint8 GetTeamId() const { return TeamId; }

	/** Per-player replicated kills/deaths/assists/score (used by MTPSCombatScoringComponent). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMTPSCombatPlayerScoreComponent> PlayerScoreComponent;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_TeamId(uint8 OldTeamId);

private:
	UPROPERTY(ReplicatedUsing = OnRep_TeamId, EditAnywhere, Category = "MTPSCombat|Team", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 TeamId = 0;
};

