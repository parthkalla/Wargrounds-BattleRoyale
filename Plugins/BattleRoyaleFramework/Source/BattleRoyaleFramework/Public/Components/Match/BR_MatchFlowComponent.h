#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_MatchFlowComponent.generated.h"

class UDA_BR_MatchRules;
class UBR_MatchTimerComponent;
class UBR_TeamManagerComponent;
class ABR_Aeroplane;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRMatchPhaseChangedSignature, EBR_MatchPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRMatchEndedSignature, APlayerState*, Winner);

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_MatchFlowComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_MatchFlowComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Match")
	void StartLobby();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Match")
	void AdvancePhase();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Match")
	void EndMatch(APlayerState* Winner);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Match")
	EBR_MatchPhase GetMatchPhase() const { return MatchPhase; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TSoftObjectPtr<UDA_BR_MatchRules> MatchRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TSubclassOf<ABR_Aeroplane> AeroplaneClass;

	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase, BlueprintReadOnly, Category = "BattleRoyale|Match")
	EBR_MatchPhase MatchPhase = EBR_MatchPhase::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TObjectPtr<APlayerState> MatchWinner = nullptr;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Match")
	FBRMatchPhaseChangedSignature OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Match")
	FBRMatchEndedSignature OnMatchEnded;

protected:
	void SetPhase(EBR_MatchPhase NewPhase);
	void HandlePhaseEntered(EBR_MatchPhase Phase);
	void OnPhaseTimerExpired();

	UFUNCTION()
	void OnRep_MatchPhase();

	UBR_MatchTimerComponent* GetTimerComponent() const;
	UBR_TeamManagerComponent* GetTeamManager() const;
	const UDA_BR_MatchRules* GetRules() const;

	FTimerHandle PhaseTimerHandle;
	TWeakObjectPtr<ABR_Aeroplane> ActivePlane;
};
