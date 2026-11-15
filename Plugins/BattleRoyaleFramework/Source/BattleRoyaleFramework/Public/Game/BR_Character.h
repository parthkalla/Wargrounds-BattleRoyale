#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Shared/BR_Enums.h"
#include "BR_Character.generated.h"

class UBR_DamageReceiverComponent;
class UBR_WeaponComponent;
class UBR_AmmoComponent;
class UBR_FireComponent;
class UBR_InventoryComponent;
class UBR_SkydiveComponent;
class UBR_SwimComponent;
class UBR_ArsenalComponent;
class UBR_BackpackComponent;
class UBR_ThrowableComponent;
class UBR_SpectatorComponent;
class UBR_PowerComponent;
class UBR_SkillComponent;
class UBR_AnimationComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_Character : public ACharacter
{
	GENERATED_BODY()

public:
	ABR_Character(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, struct FMinimalViewInfo& OutResult) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Landed(const FHitResult& Hit) override;

	UFUNCTION()
	void HandleEliminated(APlayerState* EliminatedPlayer);

	/** Locomotion queries for AnimBP / GASP. */
	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	FVector2D GetMoveInput() const { return MoveInput; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	FVector GetAcceleration() const { return Acceleration; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	bool IsSprinting() const { return bIsSprinting; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	bool WantsToWalk() const { return bWantsToWalk; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	EBR_Gait GetGait() const { return Gait; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	EBR_Stance GetStance() const { return Stance; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|GASP")
	EBR_LocoState GetLocoState() const { return LocoState; }

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|GASP")
	void SetTraversalActive(bool bActive);

	/** Scripted captures drive sprint without Enhanced Input. */
	void DebugSetSprint(bool bSprint);

	/** Camera boom length on foot / in freefall / under canopy. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Camera")
	float GroundArmLength = 350.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Camera")
	float FreefallArmLength = 420.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Camera")
	float ParachuteArmLength = 560.f;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Combat")
	void RequestFirePressed();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Combat")
	void RequestFireReleased();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Combat")
	void RequestReload();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Combat")
	void RequestActivatePower();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skills")
	void RequestActivateSkill(EBR_SkillSlot Slot);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Combat")
	void RequestInteract();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void RequestJumpFromPlane();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Plane")
	void RequestDeployParachute();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Plane")
	bool IsInPlane() const;

	UFUNCTION(Server, Reliable)
	void ServerJumpFromPlane();

	UFUNCTION(Server, Reliable)
	void ServerDeployParachute();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_DamageReceiverComponent> DamageReceiverComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_WeaponComponent> WeaponComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_AmmoComponent> AmmoComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_FireComponent> FireComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_InventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_SkydiveComponent> SkydiveComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_SwimComponent> SwimComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<class UBR_TraversalComponent> VaultComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_ArsenalComponent> ArsenalComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_BackpackComponent> BackpackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_ThrowableComponent> ThrowableComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_SpectatorComponent> SpectatorComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_PowerComponent> PowerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skills")
	TObjectPtr<UBR_SkillComponent> SkillComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<UBR_AnimationComponent> AnimationComponent;

	/** Optional Soft Class for AC_TraceTraversal Blueprint component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|GASP")
	TSoftClassPtr<UActorComponent> TraversalComponentClass;

	/** Native locomotion anim instance forced on the body mesh at BeginPlay (unless the mesh already uses a subclass). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Animation")
	TSubclassOf<UAnimInstance> LocomotionAnimClass;

	void SetMeshBaseZ(float Z);

	/** Mesh relative Z while standing (captured after the runtime mannequin setup). */
	float StandingMeshZ = -96.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	int32 MappingPriority = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> WalkAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Input")
	TSoftObjectPtr<UInputAction> TraverseAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float WalkSpeed = 200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float RunSpeed = 500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float SprintSpeed = 700.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float CrouchSpeed = 200.f;

	/** Speed cap while moving backwards relative to the camera (character keeps facing forward). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float BackpedalSpeed = 185.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float CrouchBackpedalSpeed = 150.f;

	/** Backpedal cap while the walk key is held. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float WalkBackpedalSpeed = 125.f;

	/** Speed cap while strafing sideways with the body locked to the camera. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float StrafeSideSpeed = 330.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Movement")
	float WalkStrafeSideSpeed = 150.f;

	bool IsRagdolled() const { return bRagdolled; }
	void SetBackpedal(bool bNew);
	void SetStrafeSide(bool bNew);
	bool IsBackpedaling() const { return bBackpedal; }

	/** Cancel sprint when firing (plan Phase 5). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BattleRoyale|Combat")
	bool bCancelSprintOnFire = true;

protected:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void JumpStarted(const FInputActionValue& Value);
	void JumpStopped(const FInputActionValue& Value);
	void CrouchKeyPressed();
	void CrouchKeyReleased();
	void CrouchStarted(const FInputActionValue& Value);
	void CrouchStopped(const FInputActionValue& Value);
	void SprintStarted(const FInputActionValue& Value);
	void SprintStopped(const FInputActionValue& Value);
	void WalkStarted(const FInputActionValue& Value);
	void WalkStopped(const FInputActionValue& Value);
	void TraverseStarted(const FInputActionValue& Value);
	void FireStarted(const FInputActionValue& Value);
	void FireStopped(const FInputActionValue& Value);
	void ReloadStarted(const FInputActionValue& Value);
	void PowerStarted(const FInputActionValue& Value);
	void InteractStarted(const FInputActionValue& Value);
	void JumpPlaneStarted(const FInputActionValue& Value);

	void StartRagdoll();
	bool bRagdolled = false;

	/** Player skin: the gameplay mannequin keeps animating unseen and this mesh shows its pose, retargeted. */
	void UpdateSkin();

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> SkinMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> SkinExtra;

	int32 SkinIndex = 0;

	void RefreshMovementSpeeds();
	void UpdateLocoState();
	void AddMappingContext();
	void EnsureTraversalComponent();
	bool TryCallTraversalOnComponent();

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FVector2D MoveInput = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	FVector Acceleration = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsSprinting = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bWantsToWalk = false;

	bool bBackpedal = false;
	bool bStrafeSide = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GASP")
	bool bIsTraversing = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GASP")
	EBR_Gait Gait = EBR_Gait::Run;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|GASP")
	EBR_Stance Stance = EBR_Stance::Standing;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|GASP")
	EBR_LocoState LocoState = EBR_LocoState::Ground;

	UPROPERTY()
	TObjectPtr<UActorComponent> TraversalComponent;

	/** Runtime combat actions (created if Content IA_* not assigned). */
	UPROPERTY()
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY()
	TObjectPtr<UInputAction> PowerAction;

	UPROPERTY()
	TObjectPtr<UInputAction> InteractCombatAction;

	UPROPERTY()
	TObjectPtr<UInputAction> JumpPlaneAction;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> CombatMappingContext;
};
