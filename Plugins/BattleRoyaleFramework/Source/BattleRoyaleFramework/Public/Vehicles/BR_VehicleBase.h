#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Shared/BR_Enums.h"
#include "BR_VehicleBase.generated.h"

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_VehicleBase : public APawn
{
	GENERATED_BODY()

public:
	ABR_VehicleBase();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Vehicle")
	bool TryEnter(APawn* Passenger, int32 SeatIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Vehicle")
	void ExitSeat(APawn* Passenger);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerTryEnter(APawn* Passenger, int32 SeatIndex);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerExit(APawn* Passenger);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Vehicle")
	void ApplyVehicleDamage(float Amount);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	EBR_VehicleType VehicleType = EBR_VehicleType::Car;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	int32 MaxSeats = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	float MaxHealth = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	float MoveSpeed = 1200.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	float Health = 1000.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	TArray<TObjectPtr<APawn>> Occupants;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Vehicle")
	FRotator TurretRotation = FRotator::ZeroRotator;

protected:
	UFUNCTION()
	void OnRep_Health();

	/** Server, after a passenger was attached (and possibly possessed this vehicle). */
	virtual void OnPassengerEntered(APawn* Passenger) {}
	/** Server, after a passenger was detached and placed at GetExitLocation. */
	virtual void OnPassengerExited(APawn* Passenger) {}
	virtual FVector GetExitLocation(const APawn* Passenger) const { return GetActorLocation() + GetActorRightVector() * 150.f; }

	FVector PendingMoveInput = FVector::ZeroVector;
};
