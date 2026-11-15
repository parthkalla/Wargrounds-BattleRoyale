#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_Aeroplane.generated.h"

class APawn;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_Aeroplane : public AActor
{
	GENERATED_BODY()

public:
	ABR_Aeroplane();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void StartFlight(const FVector& InStart, const FVector& InEnd);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void SeatPlayer(APawn* PlayerPawn);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void ForceJumpAll();

	/** Server only. Clients go through ABR_Character::ServerJumpFromPlane. */
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void RequestJump(APawn* PlayerPawn);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Plane")
	bool IsSeated(const APawn* PlayerPawn) const { return SeatedPlayers.Contains(PlayerPawn); }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Plane")
	float GetFlightDuration() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Plane")
	FVector GetLocationAtServerTime(float ServerTime) const;

	/** Gear up + turbines spinning on the transport's AnimBP (IL78 variables; ignored when missing). */
	static void ApplyFlightPose(USkeletalMeshComponent* Mesh);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	TObjectPtr<USkeletalMeshComponent> PlaneMesh;

	/** Project-provided aircraft mesh fallback when the optional animated IL-78 asset is absent. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	TObjectPtr<UStaticMeshComponent> ProjectPlaneMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	TObjectPtr<UCameraComponent> PlaneCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float FlightSpeed = 6000.0f;

	/** Seconds before the end of the route when remaining players are pushed out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float ForceJumpBeforeEnd = 3.0f;

	/** Spawn offset below the plane when a player jumps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float JumpDropOffset = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	FVector SeatOffset = FVector(-4500.f, 0.f, 900.f);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float FlightProgress = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	FVector FlightStart = FVector(-20000.f, 0.f, 8000.f);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	FVector FlightEnd = FVector(20000.f, 0.f, 8000.f);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float FlightStartServerTime = 0.0f;

protected:
	void JumpPlayerInternal(APawn* PlayerPawn);
	float GetServerTime() const;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<APawn>> SeatedPlayers;

	FTimerHandle ForceJumpHandle;

};
