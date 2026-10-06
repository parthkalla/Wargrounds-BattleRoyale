#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_SkydiveComponent.generated.h"

class UAnimSequenceBase;
class UAnimMontage;
class UCharacterMovementComponent;
class UMaterialInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRSkydiveStateChangedSignature, EBR_SkydiveState, NewState);

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_SkydiveComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_SkydiveComponent(const FObjectInitializer& ObjectInitializer);

	/** Server: returns the pawn's skydive component, adding a replicated one if the pawn class has none (e.g. ALS pawns). */
	static UBR_SkydiveComponent* FindOrAdd(APawn* Pawn);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skydive")
	void BeginSkydive();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skydive")
	void DeployParachute();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skydive")
	void EndSkydive();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skydive")
	EBR_SkydiveState GetSkydiveState() const { return SkydiveState; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skydive")
	bool IsParachuteOpen() const { return SkydiveState == EBR_SkydiveState::Parachute; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skydive")
	bool CanDeployParachute() const;

	/** Distance to the ground below the owner (capped at trace length). */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skydive")
	float GetHeightAboveGround() const { return HeightAboveGround; }

	/** Steering input in actor space (X = forward, Y = right). */
	FVector2D GetFlightInput() const { return FlightInput; }
	float GetYawRate() const { return YawRate; }
	/** Seconds since the current skydive state began. */
	float GetStateAge() const;
	float GetParachuteOpenLength() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive")
	float GravityScale = 1.0f;

	/** Belly-down fall speed when looking level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Freefall")
	float FreefallFallSpeed = 1800.0f;

	/** Fall speed when looking straight down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Freefall")
	float FreefallDiveFallSpeed = 6000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Freefall")
	float FreefallHorizontalSpeed = 3000.0f;

	/** Horizontal speed while in a full head-down dive. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Freefall")
	float FreefallDiveHorizontalSpeed = 1400.0f;

	/** Pitch (degrees below horizon) where the dive starts / is full. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Freefall")
	FVector2D DivePitchRange = FVector2D(10.0f, 70.0f);

	/** Speed multiplier when moving backwards in the air. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Freefall")
	float BackwardSpeedScale = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float ParachuteFallSpeed = 420.0f;

	/** Fall speed holding back (flare) / forward (fast glide). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	FVector2D ParachuteFallRange = FVector2D(330.0f, 1300.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float ParachuteGlideSpeed = 1500.0f;

	/** Holding forward gives the best glide ratio (~5:1), so players can reach far drop spots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	FVector2D ParachuteGlideRange = FVector2D(600.0f, 2300.0f);

	/** Hands-off gliding under the canopy lasts this long per jump; after that it only drifts and sinks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float ParachuteIdleGlideTime = 10.0f;

	/** Forward lean of the body (degrees) under the canopy while holding forward. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float ParachuteLeanAngle = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	TSoftObjectPtr<UMaterialInterface> ParachuteMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	FRotator ParachuteRotation = FRotator(0.f, -90.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	FVector ParachuteScale = FVector(1.35f, 1.2f, 1.1f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float ParachuteOpenTime = 0.7f;

	/** Bank (degrees) of the canopy when steering left / right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float ParachuteTiltAngle = 24.0f;

	/** The landing pose starts this many seconds before touchdown so the legs are already tucked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float LandFoldLeadTime = 0.45f;

	/** Movement input is ignored and the slide is killed for this long after touchdown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float LandingLockTime = 0.55f;

	/** Played on the canopy's skeletal mesh when it is released at touchdown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	TSoftObjectPtr<UAnimSequenceBase> CanopyLandAnim;

	/** Current fall speed (cm/s, positive down). */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skydive")
	float GetFallSpeed() const;

	/** Parachute opens automatically below this height above ground. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float AutoDeployHeight = 25000.0f;

	/** Manual deploy is blocked for this long after leaving the plane. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	float MinFreefallTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	TSoftClassPtr<AActor> ParachuteActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Parachute")
	FVector ParachuteOffset = FVector(0.f, 0.f, -96.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> FreefallLoopAnim;

	/** Head-down dive (looking down). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> DiveLoopAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> DiveLeftAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> DiveRightAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> ParachuteOpenAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> ParachuteLoopAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimSequenceBase> LandAnim;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	TSoftObjectPtr<UAnimMontage> LandMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive|Anim")
	FName AnimSlotName = TEXT("DefaultSlot");

	UPROPERTY(ReplicatedUsing = OnRep_SkydiveState, BlueprintReadOnly, Category = "BattleRoyale|Skydive")
	EBR_SkydiveState SkydiveState = EBR_SkydiveState::None;

	/** Kept for AnimBP / legacy callers: true while freefalling or under canopy. */
	UPROPERTY(ReplicatedUsing = OnRep_IsSkydiving, BlueprintReadOnly, Category = "BattleRoyale|Skydive")
	bool bIsSkydiving = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Skydive")
	bool bFollowLeader = false;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Skydive")
	FBRSkydiveStateChangedSignature OnSkydiveStateChanged;

	UFUNCTION(Server, Reliable)
	void ServerRequestPlaneJump();

	UFUNCTION(Server, Reliable)
	void ServerRequestDeploy();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skydive")
	void ToggleFollowLeader();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Skydive")
	bool IsFollowingLeader() const { return bFollowLeader; }

	UFUNCTION(Server, Reliable)
	void ServerSetFollowLeader(bool bEnabled);

protected:
	/** F / Space: jump from plane or open parachute. Works with any pawn / controller class. */
	void EnsureInputBound();
	void HandleActionKey();
	void HandleFollowKey();

	void SetState(EBR_SkydiveState NewState);
	void ApplyStateLocally(EBR_SkydiveState PreviousState);
	void UpdateHeightAboveGround();
	void PlayLoop(const TSoftObjectPtr<UAnimSequenceBase>& Anim, float BlendIn = 0.25f, int32 LoopCount = 1000);
	void StopLoop();
	void UpdateAirPose();
	void UpdateFlight(float DeltaTime, ACharacter* Character, UCharacterMovementComponent* Move);
	void UpdateParachuteVisual(float DeltaTime, const ACharacter* Character);
	/** Freefall: body pitches into dives and banks into turns and strafes. */
	void UpdateFreefallPose(float DeltaTime, const ACharacter* Character);
	/** Tilts the body mesh around an actor-space pivot height (all zero restores the rest pose). */
	void ApplyBodyLean(const ACharacter* Character, float Degrees, float RollDegrees = 0.0f, float PivotZ = 60.0f);
	void PlayLandPose(ACharacter* Character);
	void ReleaseCanopy(const ACharacter* Character);
	/** Runs while not skydiving: landing lock and the released canopy settling. */
	void TickAfterLanding(float DeltaTime, ACharacter* Character);

	UFUNCTION()
	void OnRep_SkydiveState(EBR_SkydiveState PreviousState);

	UFUNCTION()
	void OnRep_IsSkydiving();

	UPROPERTY(Transient)
	TObjectPtr<AActor> ParachuteActor;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveLoopMontage;

	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> SkydiveInput;

	TWeakObjectPtr<APlayerController> BoundController;

	/** Sequence currently looping in the slot, used to switch freefall variants without restarting. */
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> ActiveLoopAnim;

	bool bSavedOrientToMovement = true;
	bool bSavedUseControllerYaw = false;
	bool bSavedUseDesiredRotation = false;
	FRotator SavedRotationRate = FRotator::ZeroRotator;
	float LastYaw = 0.0f;
	float YawRate = 0.0f;
	float BodyRoll = 0.0f;
	float HeightAboveGround = 0.0f;
	float StateStartTime = 0.0f;
	float SavedAirControl = 0.35f;
	float SavedMaxWalkSpeed = 500.0f;
	float SavedBrakingDecelFalling = 0.0f;
	float SavedGravityScale = 1.0f;
	FVector2D FlightInput = FVector2D::ZeroVector;
	FRotator ChuteSway = FRotator::ZeroRotator;
	float IdleGlideUsed = 0.0f;
	float BodyLean = 0.0f;
	bool bMeshLeanApplied = false;
	FTransform SavedMeshRelative = FTransform::Identity;
	float LandPoseTime = -1.0f;
	float LandLockUntil = 0.0f;
	bool bLandLocked = false;
	TWeakObjectPtr<AController> LandLockController;
	TWeakObjectPtr<AActor> ReleasedCanopy;
	FVector ReleasedCanopyVelocity = FVector::ZeroVector;
};
