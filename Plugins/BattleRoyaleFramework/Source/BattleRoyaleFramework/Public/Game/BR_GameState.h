#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Shared/BR_Enums.h"
#include "Shared/BR_Types.h"
#include "BR_GameState.generated.h"

class UBR_MatchFlowComponent;
class UBR_MatchTimerComponent;
class UBR_TeamManagerComponent;
class UBR_ZoneManagerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRKillFeedSignature, FBR_KillEvent, KillEvent);

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_GameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ABR_GameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "BattleRoyale|GameState")
	void MulticastKillFeed(FBR_KillEvent KillEvent);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	TObjectPtr<UBR_MatchFlowComponent> MatchFlowComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	TObjectPtr<UBR_MatchTimerComponent> MatchTimerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	TObjectPtr<UBR_TeamManagerComponent> TeamManagerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	TObjectPtr<UBR_ZoneManagerComponent> ZoneManagerComponent;

	UPROPERTY(ReplicatedUsing = OnRep_AlivePlayerCount, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	int32 AlivePlayerCount = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	EBR_TeamSize TeamSize = EBR_TeamSize::Squad;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GameState")
	EBR_GameModeType GameModeType = EBR_GameModeType::Classic;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|GameState")
	FBRKillFeedSignature OnKillFeed;

protected:
	UFUNCTION()
	void OnRep_AlivePlayerCount();
};
