#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "BR_Car.generated.h"

class UAudioComponent;
class UCameraComponent;
class USpringArmComponent;
class APlayerController;
class UPostProcessComponent;

/** Drivable Chaos-physics car: F to enter/exit, WASD to drive, Space handbrake. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_Car : public AWheeledVehiclePawn
{
	GENERATED_BODY()

public:
	ABR_Car(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Nearest free car the pawn can get into with the use key, or null. */
	static ABR_Car* FindEnterable(const APawn* Pawn);

	/** Server only. */
	void Enter(APawn* Pawn);
	void Exit();

	APawn* GetDriver() const { return Driver; }
	bool IsInWater() const { return bInWater; }
	bool IsEngineDead() const { return bEngineDead; }
	/** Seconds until a floating car starts to sink, or 0 once it is going down. */
	float GetFloatTimeLeft() const;
	/** True when the local player is driving a car and its camera is below the water line. */
	static bool IsViewUnderwater(const APlayerController* PC);
	float GetSpeedKmh() const;
	int32 GetGear() const;

	/** Scripted captures: fixed (throttle, steer) instead of the keyboard. */
	static FVector2D DebugInput;
	static bool bDebugInput;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Car")
	TObjectPtr<USpringArmComponent> Boom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Car")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Car")
	TObjectPtr<UAudioComponent> EngineSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Car")
	float EnterRange = 480.f;

	/** Seconds a car floats after driving into water before it floods and sinks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Car")
	float FloatTime = 10.f;

protected:
	UFUNCTION(Server, Reliable)
	void ServerExit();

	UPROPERTY(Replicated)
	TObjectPtr<APawn> Driver;

	UPROPERTY(Replicated)
	bool bInWater = false;

	UPROPERTY(Replicated)
	bool bEngineDead = false;

	UPROPERTY(Replicated)
	float WaterEnterTime = 0.f;

private:
	void TickDriver(float DeltaSeconds, APlayerController* PC);
	void UpdateDriverState();
	FVector FindExitLocation() const;
	void TickWater(float DeltaSeconds);
	void UpdateUnderwaterView(APlayerController* PC);
	float GetWaterZ() const;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> UnderwaterPP;

	/** Enter and exit share the use key; ignore it briefly after either so one press is not read twice. */
	double LastSeatChangeTime = -10.0;
	bool bCameraUnderwater = false;

	TWeakObjectPtr<APawn> SeatedLocally;
	float LookIdleTime = 10.f;
	float FlippedTime = 0.f;
};
