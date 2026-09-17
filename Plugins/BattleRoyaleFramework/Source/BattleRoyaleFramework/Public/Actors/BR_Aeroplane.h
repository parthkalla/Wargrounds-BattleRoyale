#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_Aeroplane.generated.h"

class APawn;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_Aeroplane : public AActor
{
	GENERATED_BODY()

public:
	ABR_Aeroplane();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void StartFlight(const FVector& InStart, const FVector& InEnd);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void SeatPlayer(APawn* PlayerPawn);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void ForceJumpAll();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void RequestJump(APawn* PlayerPawn);

	UFUNCTION(Server, Reliable, WithValidation, Category = "BattleRoyale|Plane")
	void ServerRequestJump(APawn* PlayerPawn);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float FlightSpeed = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float ForceJumpTime = 55.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	float FlightProgress = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	FVector FlightStart = FVector(-50000.f, 0.f, 15000.f);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Plane")
	FVector FlightEnd = FVector(50000.f, 0.f, 15000.f);

protected:
	void JumpPlayerInternal(APawn* PlayerPawn);

	UPROPERTY(Replicated)
	TArray<TObjectPtr<APawn>> SeatedPlayers;

	FTimerHandle ForceJumpHandle;
};
