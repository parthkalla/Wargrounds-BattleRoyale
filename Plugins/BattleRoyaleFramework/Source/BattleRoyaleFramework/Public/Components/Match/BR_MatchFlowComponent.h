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

	/** Seats a pawn that spawned while the plane is still boarding. */
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Match")
	void HandlePawnJoined(APawn* Pawn);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Match")
	EBR_MatchPhase GetMatchPhase() const { return MatchPhase; }

	/** Seconds left in the current phase, or -1 when the phase has no countdown (e.g. waiting for players). */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Match")
	float GetPhaseTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Match")
	ABR_Aeroplane* GetActivePlane() const { return ActivePlane.Get(); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TSoftObjectPtr<UDA_BR_MatchRules> MatchRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TSubclassOf<ABR_Aeroplane> AeroplaneClass;

	/** Lets a single player test the full flow in PIE. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match")
	bool bSinglePlayerStartInPIE = true;

	/** Lobby countdown once the lobby is full (when MatchRules.bAutoStartWhenFull). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match")
	float FullLobbyCountdown = 10.0f;

	/** Pick a random straight route across the play area each match. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	bool bRandomPlaneRoute = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	float PlaneAltitude = 70000.0f;

	/** Route start/end distance from the play-area centre, as a fraction of its half size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	float RouteRadiusScale = 1.05f;

	/** Max sideways offset of the route from the centre, as a fraction of the half size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	float RouteMaxOffset = 0.3f;

	/** Play area used for the random route. Auto-detected from the landscape when invalid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	FBox PlayArea = FBox(ForceInit);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	FVector PlaneFlightStart = FVector(-20000.f, 0.f, 8000.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	FVector PlaneFlightEnd = FVector(20000.f, 0.f, 8000.f);

	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase, BlueprintReadOnly, Category = "BattleRoyale|Match")
	EBR_MatchPhase MatchPhase = EBR_MatchPhase::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TObjectPtr<APlayerState> MatchWinner = nullptr;

	/** Server time when the current phase ends; 0 when there is no countdown. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	float PhaseEndServerTime = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	bool bWaitingForPlayers = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	int32 ConnectedPlayers = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	int32 RequiredPlayers = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	int32 MaxPlayers = 100;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	TObjectPtr<ABR_Aeroplane> ReplicatedPlane = nullptr;

	/** This match's route, picked when PreMatch starts so the intro cinematic and map can show it. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	FVector PlaneRouteStart = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	FVector PlaneRouteEnd = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match|Plane")
	bool bPlaneRouteValid = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	bool bIntroCinematicActive = false;

	/** Length of the current phase in seconds (0 when it has no countdown). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Match")
	float PhaseDuration = 0.0f;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Match")
	FBRMatchPhaseChangedSignature OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Match")
	FBRMatchEndedSignature OnMatchEnded;

protected:
	void SetPhase(EBR_MatchPhase NewPhase);
	void HandlePhaseEntered(EBR_MatchPhase Phase);
	void OnPhaseTimerExpired();
	void LobbyTick();
	void StartPhaseCountdown(float Duration);
	void BuildPlaneRoute(FVector& OutStart, FVector& OutEnd);
	void RestartMatch();
	int32 GetRequiredPlayerCount() const;
	float GetServerTime() const;

	UFUNCTION()
	void OnRep_MatchPhase();

	UBR_MatchTimerComponent* GetTimerComponent() const;
	UBR_TeamManagerComponent* GetTeamManager() const;
	const UDA_BR_MatchRules* GetRules() const;

	FTimerHandle PhaseTimerHandle;
	FTimerHandle LobbyTickHandle;
	TWeakObjectPtr<ABR_Aeroplane> ActivePlane;
};
