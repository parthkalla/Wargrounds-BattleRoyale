#pragma once

#include "CoreMinimal.h"
#include "Animations/BR_AnimInstance.h"
#include "BR_LocomotionAnimInstance.generated.h"

class UAnimSequence;

/** Clip ids used by the native locomotion graph. Order must match the path table in the .cpp. */
enum class EBR_LocoClip : uint8
{
	StandIdle, CrouchIdle,
	WalkF, WalkL, WalkR,
	RunF, RunL, RunR,
	SprintF, SprintL, SprintR,
	CrouchF, CrouchL, CrouchR,
	WalkStopL, WalkStopR, RunStopL, RunStopR, SprintStopL, SprintStopR, CrouchStopL, CrouchStopR,
	JumpStandL, JumpStandR, JumpWalkL, JumpWalkR, JumpRunL, JumpRunR, JumpSprintL, JumpSprintR,
	Fall,
	LandStandLightL, LandStandLightR, LandStandHeavyL, LandStandHeavyR,
	LandWalkLightL, LandWalkLightR, LandWalkHeavyL, LandWalkHeavyR,
	LandRunLightL, LandRunLightR, LandRunHeavyL, LandRunHeavyR,
	LandSprintLightL, LandSprintLightR, LandSprintHeavyL, LandSprintHeavyR,
	WalkStartL, WalkStartR, RunStartL, RunStartR, CrouchStartL, CrouchStartR,
	Turn090L, Turn090R, Turn135L, Turn135R, Turn180L, Turn180R,
	WalkPivotL, WalkPivotR, RunPivotL, RunPivotR,
	Count
};

/** Pre-analysed clip: foot contacts, left-foot plant times (gait cycles), root distance and root yaw tables. */
struct FBR_LocoClip
{
	const UAnimSequence* Seq = nullptr;
	float Length = 0.f;
	float SampleRate = 60.f;
	float Speed = 0.f;
	float TotalDist = 0.f;
	TArray<float> Plants;
	TArray<float> ContactL;
	TArray<float> ContactR;
	TArray<float> Dist;
	/** Accumulated root yaw (degrees) since clip start. */
	TArray<float> RootYaw;
	float TotalYaw = 0.f;
	/** Time at which the root stops rotating. */
	float YawEndTime = 0.f;

	bool IsValid() const { return Seq != nullptr && Length > KINDA_SMALL_NUMBER; }
	int32 NumCycles() const { return FMath::Max(1, Plants.Num()); }
	float AvgCycle() const { return Length / NumCycles(); }
	float SampleTable(const TArray<float>& Table, float Time) const;
	float CycleTime(int32 Cycle, float Phase) const;
	float TimeForDistance(float Distance) const;
};

struct FBR_LocoDatabase
{
	FBR_LocoClip Clips[(int32)EBR_LocoClip::Count];
	const FBR_LocoClip& Get(EBR_LocoClip Id) const { return Clips[(int32)Id]; }
};

struct FBR_LocoInputs
{
	float Speed = 0.f;
	float Vz = 0.f;
	float YawRate = 0.f;
	float StopDistance = 0.f;
	float MaxSpeed = 500.f;
	/** Signed angle (deg) between acceleration and actor facing; + = right. */
	float StartAngle = 0.f;
	bool bHasAccel = false;
	bool bGrounded = true;
	bool bCrouch = false;

	/** Turn in place, driven from the game thread (it also rotates the actor). -1 = none. */
	int32 TurnClip = -1;
	float TurnTime = 0.f;

	/** Foot IK, component space. Index 0 = left, 1 = right. */
	float FootOffset[2] = { 0.f, 0.f };
	FVector FootNormal[2] = { FVector::UpVector, FVector::UpVector };
	float PelvisOffset = 0.f;
	float IKAlpha = 0.f;

	/** Weapon layer: 0 = unarmed, 1 = rifle, 2 = pistol. */
	int32 ArmedType = 0;
	float ArmedAlpha = 0.f;
	/** Aim pitch in degrees, + = up. */
	float AimPitch = 0.f;
	float StrafeAlpha = 0.f;
	/** Index into FBR_ArmedDatabase::Sets used for the directional strafe blend. */
	int32 StrafeSet = 0;
	/** Velocity in actor space (X = forward, Y = right). */
	FVector2D LocalVelocity = FVector2D::ZeroVector;

	/** Left hand onto the weapon foregrip; target in hand_r bone space. */
	float HandIKAlpha = 0.f;
	FVector HandIKTarget = FVector::ZeroVector;
	/** Palm socket in hand_l bone space. */
	FVector HandIKOffset = FVector::ZeroVector;

	/** Throwable layer: overall weight, pin-pulled wind-up, underhand blend, swing 0..1 (-1 = none). */
	float ThrowAlpha = 0.f;
	float ThrowCock = 0.f;
	float ThrowUnder = 0.f;
	float ThrowSwing = -1.f;

	/** Skydive layer: 0 = off, 1 = freefall, 2 = parachute. Dive 0..1, Turn -1..1 (+ = right), Forward -1..1. */
	int32 AirMode = 0;
	float AirAlpha = 0.f;
	float AirDive = 0.f;
	float AirTurn = 0.f;
	float AirForward = 0.f;
	float AirSpeed = 0.f;
	float AirTime = 0.f;
};

/** Written by the anim thread: component-space hand_l before the hand IK (one frame old). */
struct FBR_HandIKOut
{
	FTransform PreHandL = FTransform::Identity;
	bool bValid = false;
};

/** Aim poses and strafe cycles for one weapon type. Directions run clockwise: F, FR, R, BR, B, BL, L, FL. */
struct FBR_ArmedSet
{
	/** Aim offset poses: down, center, up. */
	const UAnimSequence* Aim[3] = { nullptr, nullptr, nullptr };
	const UAnimSequence* Walk[8] = {};
	const UAnimSequence* Jog[8] = {};
	/** Ground distance each loop covers over its full length. */
	float WalkDist[8] = {};
	float JogDist[8] = {};
	bool IsValid() const { return Aim[1] != nullptr; }
};

struct FBR_ArmedDatabase
{
	/** 0 = unarmed stand, 1 = rifle, 2 = pistol, 3 = unarmed crouch. */
	FBR_ArmedSet Sets[4];
};

/**
 * Fully native locomotion (no AnimBP): idle, turn in place, distance-matched starts, phase-synced
 * walk/run/sprint/crouch loops with stride-matched play rate and turn arcs, distance-matched
 * foot-aware stops, jump/fall/land, foot IK, plus a DefaultSlot for montages (skydive, weapons, etc.).
 */
UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API UBR_LocomotionAnimInstance : public UBR_AnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion")
	FName MontageSlotName = TEXT("DefaultSlot");

	/** Velocity yaw rate (deg/s) that maps to a full turn arc. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion")
	float FullLeanYawRate = 110.f;

	/** Idle body turns to face the camera once the yaw gap exceeds this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion")
	float TurnInPlaceThreshold = 75.f;

	/** Reversing input by more than this (deg) while moving plays a 180 pivot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion")
	float PivotAngleThreshold = 135.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion")
	float PivotMinSpeed = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion|IK")
	bool bEnableFootIK = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion|IK")
	float FootTraceUp = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion|IK")
	float FootTraceDown = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Locomotion|IK")
	float MaxFootOffset = 50.f;

	/** Slot for upper-body weapon montages (fire, reload, equip). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Weapon")
	FName UpperBodySlotName = TEXT("UpperBody");

	/** Written by the arsenal component every frame. */
	int32 ArmedType = 0;
	bool bWantsStrafe = false;
	/** Facing the camera while moving backwards (armed or not). */
	bool bBackpedal = false;
	float HandIKAlpha = 0.f;
	FVector HandIKTarget = FVector::ZeroVector;
	FVector HandIKOffset = FVector::ZeroVector;
	TSharedPtr<FBR_HandIKOut, ESPMode::ThreadSafe> HandIKOut = MakeShared<FBR_HandIKOut, ESPMode::ThreadSafe>();
	/** Shot recoil: 1 on a shot, decays to 0; pitches the armed upper body up by FireKickDegrees. */
	float FireKick = 0.f;
	float FireKickDegrees = 3.5f;
	/** Written by the throwable component every frame. */
	float ThrowAlpha = 0.f;
	float ThrowCock = 0.f;
	float ThrowUnder = 0.f;
	float ThrowSwing = -1.f;

	TSharedPtr<FBR_LocoDatabase, ESPMode::ThreadSafe> Database;
	TSharedPtr<FBR_ArmedDatabase, ESPMode::ThreadSafe> ArmedDatabase;
	FBR_LocoInputs PendingInputs;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequence>> LoadedClips;

private:
	void BuildDatabase();
	void BuildArmedDatabase();
	float ArmedAlpha = 0.f;
	float StrafeAlpha = 0.f;
	int32 LastArmedType = 1;
	int32 LastStrafeSet = 1;
	void UpdateTurnInPlace(float DeltaSeconds, FBR_LocoInputs& Inputs);
	void UpdateFootIK(float DeltaSeconds, FBR_LocoInputs& Inputs);
	void UpdateAirInputs(float DeltaSeconds, FBR_LocoInputs& Inputs);

	int32 AirModeShown = 0;
	float AirAlpha = 0.f;
	float AirDive = 0.f;
	float AirTurn = 0.f;
	float AirForward = 0.f;
	float AirTime = 0.f;

	int32 TurnClip = -1;
	float TurnTime = 0.f;
	float TurnStartYaw = 0.f;
	float TurnTargetYaw = 0.f;
	float IdleTime = 0.f;
	bool bTurnIsPivot = false;
	bool bSavedOrientToMovement = true;
	float FootOffset[2] = { 0.f, 0.f };
	FVector FootNormalWS[2] = { FVector::UpVector, FVector::UpVector };
	float PelvisOffset = 0.f;
	float IKAlpha = 0.f;

	float LastVelYaw = 0.f;
	float SmoothedYawRate = 0.f;
	float LastSpeed = 0.f;
	bool bHasLastVelYaw = false;
};
