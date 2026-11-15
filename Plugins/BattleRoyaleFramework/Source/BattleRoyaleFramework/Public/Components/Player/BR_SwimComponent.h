#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_SwimComponent.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UMaterialInterface;
class UPostProcessComponent;

/**
 * Ocean swimming for characters: floats at the surface, dives with full 3D control
 * (Space up, Ctrl/C down, or look up/down while moving underwater), breath and drowning,
 * swim animations and an underwater camera effect.
 */
UCLASS(ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_SwimComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_SwimComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Ocean surface height. Taken from the Oceanology ocean actor at BeginPlay when one exists. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float WaterSurfaceZ = -5508.87f;

	/** Start swimming once the feet are this deep. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float EnterDepth = 125.f;

	/** Stop swimming (and walk) once the feet are shallower than this and there is ground below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float ExitDepth = 95.f;

	/** Capsule centre sits this far below the surface while floating (head and shoulders out of the water). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float SurfaceOffset = 22.f;

	/** Float depth while stroking forward at the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float SurfaceSwimOffset = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float SwimSpeed = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float SwimSprintSpeed = 560.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float VerticalSpeed = 280.f;

	/** Slow rise towards the surface when underwater without vertical input. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float IdleRiseSpeed = 45.f;

	/** Rise towards the surface while stroking forward underwater with the camera near level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float SwimRiseSpeed = 150.f;

	/** Camera pitch (degrees) that forward input underwater ignores before it starts diving or climbing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim")
	float SteerPitchDeadzone = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Breath")
	float BreathSeconds = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Breath")
	float DrownDamagePerSecond = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> SurfaceIdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> SurfaceSlowAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> SurfaceFastAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> UnderwaterIdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> UnderwaterForwardAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> UnderwaterUpAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	TSoftObjectPtr<UAnimSequenceBase> UnderwaterDownAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Animation")
	FName AnimSlotName = TEXT("DefaultSlot");

	/** Post-process used when the camera goes below the surface. */
	/** How far above the calm surface the follow camera is held while swimming, so ocean waves don't swallow it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Camera")
	float CameraWaveClearance = 130.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Swim|Camera")
	TSoftObjectPtr<UMaterialInterface> UnderwaterMaterial;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Swim")
	bool IsSwimming() const { return bSwimming; }

	/** Head below the surface. */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Swim")
	bool IsUnderwater() const { return bUnderwater; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Swim")
	bool IsCameraUnderwater() const { return bCameraUnderwater; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Swim")
	float GetBreathFraction() const { return BreathSeconds > 0.f ? FMath::Clamp(Breath / BreathSeconds, 0.f, 1.f) : 1.f; }

	/** Scripted captures: overrides the vertical swim input (-1 down, 0 none, 1 up). NaN = use keys. */
	float DebugVerticalInput = TNumericLimits<float>::Lowest();

protected:
	UFUNCTION(Server, Unreliable)
	void ServerSetVerticalInput(float Value);

	UFUNCTION()
	void OnRep_Swimming();

	void ResolveWaterSurface();
	void StartSwimming();
	void StopSwimming();
	bool HasGroundBelow(float Distance) const;
	void UpdateSwimMovement(float DeltaTime);
	void UpdateAnimation();
	void UpdateBreath(float DeltaTime);
	void UpdateCameraEffect();
	float ReadVerticalInput() const;
	void PlayLoop(UAnimSequenceBase* Seq, float PlayRate);
	void StopLoop();

	UPROPERTY(ReplicatedUsing = OnRep_Swimming, BlueprintReadOnly, Category = "BattleRoyale|Swim")
	bool bSwimming = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Swim")
	bool bUnderwater = false;

	bool bCameraUnderwater = false;
	float VerticalInput = 0.f;
	float Breath = 30.f;
	float DrownAccum = 0.f;
	bool bSurfaceResolved = false;
	double LastSplashTime = -100.0;
	bool bOceanUnderwaterBoxFound = false;

	float SavedMaxFlySpeed = 600.f;
	float SavedBrakingFlying = 0.f;
	bool bSavedOrientToMovement = true;
	TEnumAsByte<ERootMotionMode::Type> SavedRootMotionMode = ERootMotionMode::RootMotionFromMontagesOnly;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveMontage;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ActiveAnim;

	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> UnderwaterPP;
};
