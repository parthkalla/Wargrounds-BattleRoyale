#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSFCoreComponentBase.h"
#include "Data/MTPSFTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "MTPSFMantleComponent.generated.h"

class ACharacter;
class UDA_MantleConfig;
class UAnimMontage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnMantleStart, const FMTPSFMantleDetection&, Detection);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnMantleEnd, bool, bSuccess, bool, bLowMantle);

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFMantleComponent : public UMTPSFCoreComponentBase
{
	GENERATED_BODY()

public:
	UMTPSFMantleComponent();

	virtual void InitializeCoreComponent() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category = "Mantle")
	FMTPSFOnMantleStart OnMantleStarted;

	UPROPERTY(BlueprintAssignable, Category = "Mantle")
	FMTPSFOnMantleEnd OnMantleEnded;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Data")
	TSoftObjectPtr<UDA_MantleConfig> MantleConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Runtime", meta = (ClampMin = "0.0"))
	float DefaultLowMantleHeight = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Runtime", meta = (ClampMin = "0.01"))
	float DefaultLowMantleDurationSeconds = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Runtime", meta = (ClampMin = "0.01"))
	float DefaultHighMantleDurationSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Runtime", meta = (ClampMin = "0.0"))
	float DefaultMantleCooldownSeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Runtime")
	bool bAutoMantleWithoutBlueprintSetup = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Runtime")
	bool bDisableMovementDuringMantle = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mantle|Debug")
	bool bDrawDebugTraces = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mantle|State")
	bool bIsMantling = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mantle|State")
	FMTPSFMantleDetection ActiveMantleDetection;

	UFUNCTION(BlueprintCallable, Category = "Mantle")
	bool EvaluateMantle(FMTPSFMantleDetection& OutDetection) const;

	UFUNCTION(BlueprintCallable, Category = "Mantle")
	bool TryMantle();

	UFUNCTION(BlueprintCallable, Category = "Mantle")
	bool TryMantleOrJump();

	UFUNCTION(BlueprintCallable, Category = "Mantle")
	void CancelMantle();

	UFUNCTION(BlueprintCallable, Category = "Mantle")
	void SetAutoMantleEnabled(bool bEnabled);

	UFUNCTION(BlueprintImplementableEvent, Category = "Mantle")
	void BP_OnMantleFinished(bool bSuccess);

	UFUNCTION(BlueprintImplementableEvent, Category = "Mantle")
	void BP_OnMantleStarted(const FMTPSFMantleDetection& Detection);

protected:
	bool EvaluateMantleInternal(FMTPSFMantleDetection& OutDetection, ACharacter* CharacterOwner, UCharacterMovementComponent* MovementComp) const;
	bool CheckApproachAngle(const FVector& ForwardDirection, const FVector& SurfaceNormal, float MaxApproachAngleDegrees) const;
	void StartMantle(const FMTPSFMantleDetection& Detection, ACharacter* CharacterOwner, UCharacterMovementComponent* MovementComp);
	void FinishMantle(bool bSuccess);
	void AutoMantleTick();
	float GetMantleCooldownSeconds() const;
	float GetLowMantleHeightThreshold() const;
	float GetMantleDurationSeconds(bool bLowMantle) const;
	void ResolveMantleConfigRuntime();
	UAnimMontage* ResolveMantleMontage(bool bLowMantle) const;

	UPROPERTY(Transient)
	TObjectPtr<UDA_MantleConfig> ResolvedMantleConfig = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> CachedCharacter = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> CachedMovementComponent = nullptr;

	UPROPERTY(Transient)
	float MantleElapsedSeconds = 0.0f;

	UPROPERTY(Transient)
	float MantleDurationSeconds = 0.0f;

	UPROPERTY(Transient)
	FVector MantleStartLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	TEnumAsByte<EMovementMode> MovementModeBeforeMantle = MOVE_Walking;

	UPROPERTY(Transient)
	uint8 CustomMovementModeBeforeMantle = 0;

	UPROPERTY(Transient)
	float LastMantleTimestamp = -1000.0f;

	FTimerHandle AutoMantleTimerHandle;
};
