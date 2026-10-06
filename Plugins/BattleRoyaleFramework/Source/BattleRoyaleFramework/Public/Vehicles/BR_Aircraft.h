#pragma once

#include "CoreMinimal.h"
#include "Vehicles/BR_VehicleBase.h"
#include "BR_Aircraft.generated.h"

class UBoxComponent;
class UCameraComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class APlayerController;

/**
 * Arcade flying vehicle (helicopter or jet). The pilot's machine simulates the flight and syncs the
 * transform to the server; unpiloted aircraft settle onto the ground on the server.
 */
UCLASS(Abstract)
class BATTLEROYALEFRAMEWORK_API ABR_Aircraft : public ABR_VehicleBase
{
	GENERATED_BODY()

public:
	ABR_Aircraft();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool IsJet() const { return bIsJet; }
	bool IsPiloted() const { return GetController() != nullptr; }
	float GetSpeed() const { return static_cast<float>(Velocity.Size()); }
	float GetAltitude() const { return AltitudeAboveGround; }
	float GetThrottle() const { return Throttle; }
	float GetTakeoffSpeed() const { return TakeoffSpeed; }
	bool IsGrounded() const { return bGrounded; }
	const FString& GetDisplayName() const { return DisplayName; }

	/** Starts the aircraft in flight (spawning mid-air). */
	void LaunchAirborne(float Speed);

	/** Nearest aircraft the pawn can board with the use key, or null. */
	static ABR_Aircraft* FindEnterable(const APawn* Pawn);

	/** Scripted captures: fixed (forward, turn, climb, strafe) input instead of the keyboard. */
	static FVector4 DebugInput;
	static bool bDebugInput;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Aircraft")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Aircraft")
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Aircraft")
	TObjectPtr<USpringArmComponent> Boom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Aircraft")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Aircraft")
	float EnterRange = 900.f;

protected:
	virtual void OnPassengerEntered(APawn* Passenger) override;
	virtual void OnPassengerExited(APawn* Passenger) override;
	virtual FVector GetExitLocation(const APawn* Passenger) const override;

	UFUNCTION(Server, Unreliable)
	void ServerSync(FVector_NetQuantize10 Location, FRotator Rotation, FVector_NetQuantize10 InVelocity, float InThrottle);

	UFUNCTION(Server, Reliable)
	void ServerExitPilot();

	UFUNCTION(Server, Reliable)
	void ServerImpact(float ImpactSpeed);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastExplode(FVector_NetQuantize Location);

	void Configure(bool bJet, const FString& Name, const TCHAR* MeshPath, const TCHAR* AnimPath, const FVector& BoxExtent);

	/** Rotor spin (helicopter) or engine thrust 0..1, replicated for animation on other machines. */
	UPROPERTY(Replicated)
	float Throttle = 0.f;

	bool bIsJet = false;
	FString DisplayName;

	float MaxSpeed = 2800.f;
	float ClimbSpeed = 1200.f;
	float TakeoffSpeed = 2600.f;
	float StallSpeed = 2000.f;
	float CeilingZ = 60000.f;

private:
	void TickPilot(float DeltaSeconds, APlayerController* PC);
	void TickHelicopter(float DeltaSeconds, const FVector4& In, bool bBoost);
	void TickJet(float DeltaSeconds, const FVector4& In, bool bBoost);
	void TickUnpiloted(float DeltaSeconds);
	void Move(float DeltaSeconds);
	void UpdateGround();
	void UpdatePassengers();
	void UpdateAnimation(float DeltaSeconds);
	void SetAnimFloat(FName Name, float Value);
	void HandleImpact(float ImpactSpeed);
	void UpdateFx(float DeltaSeconds);

	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> DustFx;

	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> ExhaustFx;

	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> ExhaustFxR;

	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> SmokeFx;

	float FxTraceTimer = 0.f;
	bool bDustOn = false;
	FVector DustLocation = FVector::ZeroVector;

	FVector Velocity = FVector::ZeroVector;
	FRotator FlightRotation = FRotator::ZeroRotator;
	float Bank = 0.f;
	float TiltPitch = 0.f;
	float AltitudeAboveGround = 0.f;
	float GroundZ = 0.f;
	bool bGrounded = true;
	float BoxHalfHeight = 150.f;
	float SyncTimer = 0.f;
	float SmoothedYawRate = 0.f;
	float GearAlpha = 0.f;
	bool bExploded = false;

	TArray<TWeakObjectPtr<APawn>> SeatedLocally;
};
