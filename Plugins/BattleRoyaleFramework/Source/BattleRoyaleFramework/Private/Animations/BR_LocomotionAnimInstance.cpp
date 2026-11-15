#include "Animations/BR_LocomotionAnimInstance.h"
#include "Components/Player/BR_SkydiveComponent.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AttributesRuntime.h"
#include "AnimationRuntime.h"
#include "BonePose.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Paths.h"
#include "TwoBoneIK.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarBRThrowTwistSign(TEXT("BR.ThrowTwistSign"), 1, TEXT("Direction of the throw torso twist (1 or -1)"));
static TAutoConsoleVariable<int32> CVarBRAimPitchSign(TEXT("BR.AimPitchSign"), 1, TEXT("Direction of the armed spine pitch (1 or -1)"));

namespace BRLoco
{
	/** 2D distance the pelvis travels over the whole clip (these loops carry their motion on the pelvis, not the root). */
	static float ClipTravel(const UAnimSequence* Seq)
	{
		const USkeleton* Skel = Seq ? Seq->GetSkeleton() : nullptr;
		if (!Skel)
		{
			return 0.f;
		}
		const int32 Pelvis = Skel->GetReferenceSkeleton().FindBoneIndex(TEXT("pelvis"));
		if (Pelvis == INDEX_NONE)
		{
			return 0.f;
		}
		auto At = [&](double T)
		{
			FTransform Root;
			FTransform Hip;
			const FAnimExtractContext Ctx(T);
			Seq->GetBoneTransform(Root, FSkeletonPoseBoneIndex(0), Ctx, false);
			Seq->GetBoneTransform(Hip, FSkeletonPoseBoneIndex(Pelvis), Ctx, false);
			return (Hip * Root).GetTranslation();
		};
		return static_cast<float>(FVector::Dist2D(At(0.0), At(Seq->GetPlayLength())));
	}

	static const TCHAR* ClipPaths[(int32)EBR_LocoClip::Count] =
	{
		TEXT("Idle/M_Neutral_Stand_Idle_Loop"), TEXT("Idle/M_Neutral_Crouch_Idle_Loop"),
		TEXT("Walk/M_Neutral_Walk_Loop_F"), TEXT("Walk/M_Neutral_Walk_Loop_F_L_20"), TEXT("Walk/M_Neutral_Walk_Loop_F_R_20"),
		TEXT("Run/M_Neutral_Run_Loop_F"), TEXT("Run/M_Neutral_Run_Loop_F_L_20"), TEXT("Run/M_Neutral_Run_Loop_F_R_20"),
		TEXT("Sprint/M_Neutral_Sprint_Loop_F"), TEXT("Sprint/M_Neutral_Sprint_Loop_F_L_20"), TEXT("Sprint/M_Neutral_Sprint_Loop_F_R_20"),
		TEXT("Crouch/M_Neutral_Crouch_Loop_F"), TEXT("Crouch/M_Neutral_Crouch_Loop_F_L_20"), TEXT("Crouch/M_Neutral_Crouch_Loop_F_R_20"),
		TEXT("Walk/M_Neutral_Walk_Stop_F_Lfoot"), TEXT("Walk/M_Neutral_Walk_Stop_F_Rfoot"),
		TEXT("Run/M_Neutral_Run_Stop_F_Lfoot"), TEXT("Run/M_Neutral_Run_Stop_F_Rfoot"),
		TEXT("Sprint/M_Neutral_Sprint_Stop_F_Lfoot"), TEXT("Sprint/M_Neutral_Sprint_Stop_F_Rfoot"),
		TEXT("Crouch/M_Neutral_Crouch_Stop_F_Lfoot"), TEXT("Crouch/M_Neutral_Crouch_Stop_F_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Start_Stand_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Start_Stand_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Start_Walk_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Start_Walk_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Start_Run_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Start_Run_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Start_Sprint_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Start_Sprint_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_Loop_Fall"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Stand_Light_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Stand_Light_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Stand_Heavy_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Stand_Heavy_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Walk_Light_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Walk_Light_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Walk_Heavy_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Walk_Heavy_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Run_Light_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Run_Light_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Run_Heavy_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Run_Heavy_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Sprint_Light_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Sprint_Light_Rfoot"),
		TEXT("Jump/M_Neutral_Jump_F_Land_Sprint_Heavy_Lfoot"), TEXT("Jump/M_Neutral_Jump_F_Land_Sprint_Heavy_Rfoot"),
		TEXT("Walk/M_Neutral_Walk_Start_F_Lfoot"), TEXT("Walk/M_Neutral_Walk_Start_F_Rfoot"),
		TEXT("Run/M_Neutral_Run_Start_F_Lfoot"), TEXT("Run/M_Neutral_Run_Start_F_Rfoot"),
		TEXT("Crouch/M_Neutral_Crouch_Start_F_Lfoot"), TEXT("Crouch/M_Neutral_Crouch_Start_F_Rfoot"),
		TEXT("Idle/M_Neutral_Stand_Turn_090_L"), TEXT("Idle/M_Neutral_Stand_Turn_090_R"),
		TEXT("Idle/M_Neutral_Stand_Turn_135_L"), TEXT("Idle/M_Neutral_Stand_Turn_135_R"),
		TEXT("Idle/M_Neutral_Stand_Turn_180_L"), TEXT("Idle/M_Neutral_Stand_Turn_180_R"),
		TEXT("Walk/M_Neutral_Walk_Turn_L_180_Lfoot"), TEXT("Walk/M_Neutral_Walk_Turn_R_180_Rfoot"),
		TEXT("Run/M_Neutral_Run_Turn_L_180_Lfoot"), TEXT("Run/M_Neutral_Run_Turn_R_180_Rfoot"),
	};

	static bool IsPivot(int32 Id) { return Id >= (int32)EBR_LocoClip::WalkPivotL && Id <= (int32)EBR_LocoClip::RunPivotR; }

	static const TCHAR* ClipRoot = TEXT("/Game/Characters/UEFN_Mannequin/Animations/");

	enum class EKind : uint8 { Idle, Turn, Start, Move, Stop, Jump, Fall, Land };

	/** Gait loop set: forward loop plus left/right turn arcs. */
	struct FGaitSet { EBR_LocoClip F, L, R; };
	static const FGaitSet StandSets[3] =
	{
		{ EBR_LocoClip::WalkF, EBR_LocoClip::WalkL, EBR_LocoClip::WalkR },
		{ EBR_LocoClip::RunF, EBR_LocoClip::RunL, EBR_LocoClip::RunR },
		{ EBR_LocoClip::SprintF, EBR_LocoClip::SprintL, EBR_LocoClip::SprintR },
	};
	static const FGaitSet CrouchSet = { EBR_LocoClip::CrouchF, EBR_LocoClip::CrouchL, EBR_LocoClip::CrouchR };

	static EBR_LocoClip Offset(EBR_LocoClip Base, int32 Delta) { return (EBR_LocoClip)((int32)Base + Delta); }

	/** 0 = stand, 1 = walk, 2 = run, 3 = sprint */
	static int32 GaitBucket(float Speed)
	{
		return Speed < 60.f ? 0 : (Speed < 320.f ? 1 : (Speed < 610.f ? 2 : 3));
	}

	struct FLayer
	{
		EKind Kind = EKind::Idle;
		bool bCrouch = false;
		EBR_LocoClip Clip = EBR_LocoClip::StandIdle;
		float Time = 0.f;
		float Age = 0.f;
		float Alpha = 0.f;
		float BlendTime = 0.2f;
		float Weight = 0.f;
		float Travel = 0.f;

		// Move-only
		float Phase = 0.f;
		float Lean = 0.f;
		float GaitW[3] = { 0.f, 1.f, 0.f };
		float PhaseRate = 1.f;
		uint8 Cycle[(int32)EBR_LocoClip::Count] = {};
	};

	struct FSample
	{
		EBR_LocoClip Clip;
		float Time;
		float Weight;
		bool bLoop;
	};
}

float FBR_LocoClip::SampleTable(const TArray<float>& Table, float Time) const
{
	if (Table.Num() == 0)
	{
		return 0.f;
	}
	const float F = FMath::Clamp(Time, 0.f, Length) * SampleRate;
	const int32 I0 = FMath::Clamp(FMath::FloorToInt(F), 0, Table.Num() - 1);
	const int32 I1 = FMath::Min(I0 + 1, Table.Num() - 1);
	return FMath::Lerp(Table[I0], Table[I1], F - I0);
}

float FBR_LocoClip::CycleTime(int32 Cycle, float Phase) const
{
	if (Plants.Num() == 0)
	{
		return FMath::Fmod(Phase, 1.f) * Length;
	}
	const int32 N = Plants.Num();
	const int32 K = ((Cycle % N) + N) % N;
	const float Start = Plants[K];
	const float End = (K + 1 < N) ? Plants[K + 1] : Plants[0] + Length;
	float T = Start + Phase * (End - Start);
	if (T >= Length)
	{
		T -= Length;
	}
	return FMath::Clamp(T, 0.f, Length);
}

float FBR_LocoClip::TimeForDistance(float Distance) const
{
	if (Dist.Num() == 0 || Distance <= 0.f)
	{
		return 0.f;
	}
	for (int32 i = 1; i < Dist.Num(); ++i)
	{
		if (Dist[i] >= Distance)
		{
			const float Span = FMath::Max(Dist[i] - Dist[i - 1], KINDA_SMALL_NUMBER);
			const float A = FMath::Clamp((Distance - Dist[i - 1]) / Span, 0.f, 1.f);
			return FMath::Min((i - 1 + A) / SampleRate, Length);
		}
	}
	// Past the last moving frame: return the time the root stops travelling.
	for (int32 i = Dist.Num() - 1; i > 0; --i)
	{
		if (Dist[i] - Dist[i - 1] > 0.05f)
		{
			return FMath::Min(i / SampleRate, Length);
		}
	}
	return 0.f;
}

// ---------------------------------------------------------------------------------------------

struct FBR_LocoProxy : public FAnimInstanceProxy
{
	using EKind = BRLoco::EKind;
	using FLayer = BRLoco::FLayer;

	FBR_LocoProxy() = default;
	explicit FBR_LocoProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	TSharedPtr<FBR_LocoDatabase, ESPMode::ThreadSafe> DB;
	FBR_LocoInputs In;
	FName SlotName = TEXT("DefaultSlot");
	float FullLeanYawRate = 110.f;

	TArray<FLayer> Layers;
	TArray<BRLoco::FSample> Samples;
	float Lean = 0.f;
	float AirMinVz = 0.f;
	float CurContactL = 1.f;
	float CurContactR = 1.f;
	bool bNextLandLeft = true;

	FGraphTraversalCounter SlotCounter;
	float SlotNodeWeight = 0.f;
	float SourceWeight = 1.f;
	float TotalNodeWeight = 0.f;

	TSharedPtr<FBR_ArmedDatabase, ESPMode::ThreadSafe> ArmedDB;
	FName UpperSlotName = TEXT("UpperBody");
	float UpperSlotWeight = 0.f;
	float UpperSourceWeight = 1.f;
	float UpperTotalWeight = 0.f;
	float StrafePhase = 0.f;
	float AimIdleTime = 0.f;
	TSharedPtr<FBR_HandIKOut, ESPMode::ThreadSafe> HandOut;

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
		if (const UBR_LocomotionAnimInstance* Loco = Cast<UBR_LocomotionAnimInstance>(InAnimInstance))
		{
			DB = Loco->Database;
			In = Loco->PendingInputs;
			SlotName = Loco->MontageSlotName;
			FullLeanYawRate = FMath::Max(Loco->FullLeanYawRate, 1.f);
			ArmedDB = Loco->ArmedDatabase;
			UpperSlotName = Loco->UpperBodySlotName;
			HandOut = Loco->HandIKOut;
		}
	}

	virtual void Update(float DeltaSeconds) override
	{
		if (!SlotCounter.IsSynchronized_Counter(GetSlotNodeInitializationCounter()))
		{
			SlotCounter.SynchronizeWith(GetSlotNodeInitializationCounter());
			RegisterSlotNodeWithAnimInstance(SlotName);
			RegisterSlotNodeWithAnimInstance(UpperSlotName);
		}
		GetSlotWeight(SlotName, SlotNodeWeight, SourceWeight, TotalNodeWeight);
		UpdateSlotNodeWeight(SlotName, SlotNodeWeight, 1.f);
		GetSlotWeight(UpperSlotName, UpperSlotWeight, UpperSourceWeight, UpperTotalWeight);
		UpdateSlotNodeWeight(UpperSlotName, UpperSlotWeight, 1.f);

		AimIdleTime = FMath::Fmod(AimIdleTime + FMath::Clamp(DeltaSeconds, 0.f, 0.1f), 3600.f);
		if (In.StrafeAlpha > 0.f)
		{
			const float Speed = static_cast<float>(In.LocalVelocity.Size());
			const float CycleDist = StrafeCycleDistance(Speed);
			const float Rate = CycleDist > 1.f ? Speed / CycleDist : FMath::Clamp(Speed / 170.f, 0.f, 1.8f) / 1.5f;
			StrafePhase = FMath::Fmod(StrafePhase + FMath::Clamp(DeltaSeconds, 0.f, 0.1f) * Rate, 1.f);
		}

		if (!DB.IsValid())
		{
			Samples.Reset();
			return;
		}

		const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
		TickStateMachine(Dt);
		AdvanceLayers(Dt);
		BuildSamples();
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		if (SlotNodeWeight > ZERO_ANIMWEIGHT_THRESH)
		{
			FPoseContext SourceContext(Output);
			if (SourceWeight > ZERO_ANIMWEIGHT_THRESH)
			{
				EvaluateBase(SourceContext);
			}
			else
			{
				SourceContext.ResetToRefPose();
			}
			FAnimationPoseData SourceData(SourceContext);
			FAnimationPoseData OutData(Output);
			SlotEvaluatePose(SlotName, SourceData, SourceWeight, OutData, SlotNodeWeight, TotalNodeWeight);
		}
		else
		{
			EvaluateBase(Output);
		}
		ApplyAirLayer(Output);
		ApplyArmedLayer(Output);
		ApplyHandIK(Output);
		ApplyThrow(Output);
		ApplyFootIK(Output);
		return true;
	}

	static FVector SampleKeys(const FVector* Keys, const float* Times, int32 Num, float T)
	{
		for (int32 i = 1; i < Num; ++i)
		{
			if (T <= Times[i])
			{
				const float A = FMath::SmoothStep(0.f, 1.f, (T - Times[i - 1]) / FMath::Max(Times[i] - Times[i - 1], 0.001f));
				return FMath::Lerp(Keys[i - 1], Keys[i], A);
			}
		}
		return Keys[Num - 1];
	}

	/** Rotates the spine chain about a component-space axis, spread evenly over the bones. */
	static void RotateSpine(FPoseContext& Out, const FVector& AxisCS, float Degrees)
	{
		if (FMath::Abs(Degrees) < 0.1f)
		{
			return;
		}
		const FBoneContainer& Bones = Out.Pose.GetBoneContainer();
		static const TCHAR* Names[] = { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") };
		TArray<FCompactPoseBoneIndex, TInlineAllocator<5>> Chain;
		for (const TCHAR* Name : Names)
		{
			const FCompactPoseBoneIndex Index = FindBone(Bones, Name);
			if (Index.GetInt() != INDEX_NONE)
			{
				Chain.Add(Index);
			}
		}
		if (Chain.Num() == 0)
		{
			return;
		}
		const float Step = FMath::DegreesToRadians(Degrees) / Chain.Num();
		for (const FCompactPoseBoneIndex Index : Chain)
		{
			FQuat ParentCS = FQuat::Identity;
			for (FCompactPoseBoneIndex P = Bones.GetParentBoneIndex(Index); P.GetInt() != INDEX_NONE; P = Bones.GetParentBoneIndex(P))
			{
				ParentCS = Out.Pose[P].GetRotation() * ParentCS;
			}
			const FVector AxisLocal = ParentCS.Inverse().RotateVector(AxisCS);
			Out.Pose[Index].SetRotation((FQuat(AxisLocal, Step) * Out.Pose[Index].GetRotation()).GetNormalized());
		}
	}

	/** Two-bone arm IK towards Target; the wrist keeps its animated bend relative to the forearm. */
	static void SolveArm(FCSPose<FCompactPose>& CS, FCompactPoseBoneIndex Upper, FCompactPoseBoneIndex Lower, FCompactPoseBoneIndex Hand,
		const FVector& Target, const FVector& PoleOffset, float Alpha, TArray<FBoneTransform, TInlineAllocator<6>>& Out)
	{
		FTransform U = CS.GetComponentSpaceTransform(Upper);
		FTransform L = CS.GetComponentSpaceTransform(Lower);
		FTransform H = CS.GetComponentSpaceTransform(Hand);
		const FQuat WristLocal = L.GetRotation().Inverse() * H.GetRotation();
		const FVector Effector = FMath::Lerp(H.GetLocation(), Target, Alpha);
		const FVector Joint = FMath::Lerp(L.GetLocation(), (U.GetLocation() + Effector) * 0.5f + PoleOffset, Alpha);
		AnimationCore::SolveTwoBoneIK(U, L, H, Joint, Effector, false, 1.0, 1.02);
		H.SetRotation((L.GetRotation() * WristLocal).GetNormalized());
		Out.Add(FBoneTransform(Upper, U));
		Out.Add(FBoneTransform(Lower, L));
		Out.Add(FBoneTransform(Hand, H));
	}

	/**
	 * Procedural throw (component space: +X = character left, +Y = forward, +Z = up). Right hand
	 * holds the throwable in front of the chest, winds up behind the head (or low for an underhand
	 * lob) once the pin is pulled, then swings through with a torso twist; the left arm points at
	 * the target during an overhand wind-up.
	 */
	void ApplyThrow(FPoseContext& Output) const
	{
		const float Alpha = FMath::Clamp(In.ThrowAlpha, 0.f, 1.f);
		if (Alpha <= 0.01f)
		{
			return;
		}
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const FCompactPoseBoneIndex UpperR = FindBone(Bones, TEXT("upperarm_r"));
		const FCompactPoseBoneIndex LowerR = FindBone(Bones, TEXT("lowerarm_r"));
		const FCompactPoseBoneIndex HandR = FindBone(Bones, TEXT("hand_r"));
		const FCompactPoseBoneIndex UpperL = FindBone(Bones, TEXT("upperarm_l"));
		const FCompactPoseBoneIndex LowerL = FindBone(Bones, TEXT("lowerarm_l"));
		const FCompactPoseBoneIndex HandL = FindBone(Bones, TEXT("hand_l"));
		if (!UpperR.IsValid() || !LowerR.IsValid() || !HandR.IsValid() || !UpperL.IsValid() || !LowerL.IsValid() || !HandL.IsValid())
		{
			return;
		}

		const float Under = FMath::Clamp(In.ThrowUnder, 0.f, 1.f);
		const float Cock = FMath::Clamp(In.ThrowCock, 0.f, 1.f);
		const bool bSwing = In.ThrowSwing >= 0.f;
		const float S = FMath::Clamp(In.ThrowSwing, 0.f, 1.f);

		const FVector Ready(12.f, 28.f, -16.f);
		const FVector OverCock(-10.f, -16.f, 26.f);
		const FVector UnderCock(-8.f, -24.f, -36.f);
		static const float Times[4] = { 0.f, 0.3f, 0.6f, 1.f };
		const FVector OverKeys[4] = { OverCock, FVector(-4.f, 40.f, 22.f), FVector(16.f, 34.f, -20.f), Ready };
		const FVector UnderKeys[4] = { UnderCock, FVector(-2.f, 42.f, -6.f), FVector(2.f, 38.f, 18.f), Ready };

		FVector HandOffset;
		float Twist;
		float LeftW;
		if (bSwing)
		{
			HandOffset = FMath::Lerp(SampleKeys(OverKeys, Times, 4, S), SampleKeys(UnderKeys, Times, 4, S), Under);
			static const float TwistOver[4] = { 25.f, -5.f, -20.f, 0.f };
			static const float TwistUnder[4] = { 10.f, -5.f, -8.f, 0.f };
			const FVector TwistKeys[4] = {
				FVector(FMath::Lerp(TwistOver[0], TwistUnder[0], Under)), FVector(FMath::Lerp(TwistOver[1], TwistUnder[1], Under)),
				FVector(FMath::Lerp(TwistOver[2], TwistUnder[2], Under)), FVector(FMath::Lerp(TwistOver[3], TwistUnder[3], Under)) };
			Twist = static_cast<float>(SampleKeys(TwistKeys, Times, 4, S).X);
			LeftW = (1.f - Under) * FMath::Clamp(1.f - S * 1.6f, 0.f, 1.f);
		}
		else
		{
			HandOffset = FMath::Lerp(Ready, FMath::Lerp(OverCock, UnderCock, Under), Cock);
			Twist = Cock * FMath::Lerp(25.f, 10.f, Under);
			LeftW = Cock * (1.f - Under);
		}
		const float TwistSign = CVarBRThrowTwistSign.GetValueOnAnyThread() >= 0 ? 1.f : -1.f;
		RotateSpine(Output, FVector::UpVector, Twist * TwistSign * Alpha);

		FCSPose<FCompactPose> CS;
		CS.InitPose(Output.Pose);
		const float Raise = bSwing ? 1.f - FMath::Abs(S - 0.3f) / 0.7f : Cock * (1.f - Under);
		const FVector PoleR = FMath::Lerp(FVector(-35.f, -5.f, -30.f), FVector(-45.f, 0.f, 5.f), FMath::Clamp(Raise, 0.f, 1.f));
		TArray<FBoneTransform, TInlineAllocator<6>> Arms;
		SolveArm(CS, UpperR, LowerR, HandR, CS.GetComponentSpaceTransform(UpperR).GetLocation() + HandOffset, PoleR, Alpha, Arms);
		if (LeftW * Alpha > 0.01f)
		{
			SolveArm(CS, UpperL, LowerL, HandL, CS.GetComponentSpaceTransform(UpperL).GetLocation() + FVector(-4.f, 42.f, 14.f), FVector(35.f, 0.f, -25.f), LeftW * Alpha, Arms);
		}
		Arms.Sort([](const FBoneTransform& A, const FBoneTransform& B) { return A.BoneIndex < B.BoneIndex; });
		CS.SafeSetCSBoneTransforms(Arms);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(CS, Output.Pose);
	}

	/**
	 * Procedural skydive layer over the near-static air clips (component space: +X = character left, +Y = forward,
	 * +Z = up; the body frame comes from the pose since the clips lay the body flat). Freefall: arms and legs
	 * flutter in the wind, tuck into a streamlined dive and bank into turns. Parachute: hands up on the toggles,
	 * pulling the turn side down (both when braking), knees bent with a slow pendulum swing.
	 */
	void ApplyAirLayer(FPoseContext& Output) const
	{
		const float Alpha = FMath::Clamp(In.AirAlpha, 0.f, 1.f);
		if (In.AirMode == 0 || Alpha <= 0.01f)
		{
			return;
		}
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const FCompactPoseBoneIndex Pelvis = FindBone(Bones, TEXT("pelvis"));
		const FCompactPoseBoneIndex Neck = FindBone(Bones, TEXT("neck_01"));
		const FCompactPoseBoneIndex ArmU[2] = { FindBone(Bones, TEXT("upperarm_l")), FindBone(Bones, TEXT("upperarm_r")) };
		const FCompactPoseBoneIndex ArmL[2] = { FindBone(Bones, TEXT("lowerarm_l")), FindBone(Bones, TEXT("lowerarm_r")) };
		const FCompactPoseBoneIndex ArmH[2] = { FindBone(Bones, TEXT("hand_l")), FindBone(Bones, TEXT("hand_r")) };
		const FCompactPoseBoneIndex LegU[2] = { FindBone(Bones, TEXT("thigh_l")), FindBone(Bones, TEXT("thigh_r")) };
		const FCompactPoseBoneIndex LegL[2] = { FindBone(Bones, TEXT("calf_l")), FindBone(Bones, TEXT("calf_r")) };
		const FCompactPoseBoneIndex LegF[2] = { FindBone(Bones, TEXT("foot_l")), FindBone(Bones, TEXT("foot_r")) };
		if (!Pelvis.IsValid() || !Neck.IsValid())
		{
			return;
		}
		for (int32 i = 0; i < 2; ++i)
		{
			if (!ArmU[i].IsValid() || !ArmL[i].IsValid() || !ArmH[i].IsValid() || !LegU[i].IsValid() || !LegL[i].IsValid() || !LegF[i].IsValid())
			{
				return;
			}
		}

		FCSPose<FCompactPose> CS;
		CS.InitPose(Output.Pose);
		const FVector Up = (CS.GetComponentSpaceTransform(Neck).GetLocation() - CS.GetComponentSpaceTransform(Pelvis).GetLocation()).GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector);
		FVector Left = CS.GetComponentSpaceTransform(ArmU[0]).GetLocation() - CS.GetComponentSpaceTransform(ArmU[1]).GetLocation();
		Left = (Left - Up * (Left | Up)).GetSafeNormal(KINDA_SMALL_NUMBER, FVector(1.f, 0.f, 0.f));
		const FVector Fwd = Up ^ Left;

		const float T = In.AirTime;
		const float Tau = 2.f * PI;
		const float Turn = FMath::Clamp(In.AirTurn, -1.f, 1.f);
		const float Forward = FMath::Clamp(In.AirForward, -1.f, 1.f);
		const float Dive = In.AirMode == 1 ? FMath::Clamp(In.AirDive, 0.f, 1.f) : 0.f;
		const float Speed = FMath::Clamp(In.AirSpeed, 0.f, 1.f);

		TArray<FBoneTransform, TInlineAllocator<6>> Out;
		for (int32 i = 0; i < 2; ++i)
		{
			const float S = i == 0 ? 1.f : -1.f;
			const float Ph = i * 1.7f;
			const FVector U = CS.GetComponentSpaceTransform(ArmU[i]).GetLocation();
			const FVector L = CS.GetComponentSpaceTransform(ArmL[i]).GetLocation();
			const FVector H = CS.GetComponentSpaceTransform(ArmH[i]).GetLocation();
			const FVector AnimPole = (L - (U + H) * 0.5f).GetSafeNormal(KINDA_SMALL_NUMBER, Left * S) * 25.f;
			FVector Target;
			FVector Pole;
			if (In.AirMode == 1)
			{
				const float A = FMath::Lerp(2.5f, 6.f, Speed);
				const FVector Flutter = Fwd * (FMath::Sin(T * Tau * 2.3f + Ph) * A + FMath::Sin(T * Tau * 3.7f + Ph * 2.f) * A * 0.4f)
					+ Up * FMath::Sin(T * Tau * 0.55f + Ph) * 5.f
					+ Left * S * FMath::Sin(T * Tau * 0.4f + Ph * 0.5f) * 4.f;
				const FVector Glide = H + Flutter - Fwd * S * Turn * 10.f + Up * Forward * 6.f;
				const FVector Streamline = U - Up * 52.f + Left * S * 16.f - Fwd * 6.f + Flutter * 0.4f;
				Target = FMath::Lerp(Glide, Streamline, Dive);
				Pole = FMath::Lerp(AnimPole, Left * S * 20.f - Fwd * 10.f, Dive);
			}
			else
			{
				const float Pull = FMath::Clamp(FMath::Max(0.f, -S * Turn) + FMath::Max(0.f, -Forward) * 0.7f, 0.f, 1.f);
				const FVector Grip = U + Up * 36.f + Fwd * 4.f + Left * S * 3.f;
				const FVector Toggle = U + Up * 4.f + Fwd * 14.f + Left * S * 8.f;
				const FVector Sway = Up * FMath::Sin(T * Tau * 0.5f + Ph) * 1.5f + Fwd * FMath::Sin(T * Tau * 0.35f + Ph) * 1.5f;
				Target = FMath::Lerp(Grip, Toggle, Pull) + Sway;
				Pole = Left * S * 30.f - Fwd * 10.f;
			}
			SolveArm(CS, ArmU[i], ArmL[i], ArmH[i], Target, Pole, Alpha, Out);
		}
		for (int32 i = 0; i < 2; ++i)
		{
			const float S = i == 0 ? 1.f : -1.f;
			const float Ph = i * PI;
			const FVector Hip = CS.GetComponentSpaceTransform(LegU[i]).GetLocation();
			const FVector Knee = CS.GetComponentSpaceTransform(LegL[i]).GetLocation();
			const FVector Foot = CS.GetComponentSpaceTransform(LegF[i]).GetLocation();
			const float LegLen = FVector::Dist(Hip, Knee) + FVector::Dist(Knee, Foot);
			const FVector AnimPole = (Knee - (Hip + Foot) * 0.5f).GetSafeNormal(KINDA_SMALL_NUMBER, Fwd) * 40.f;
			FVector Target;
			FVector Pole;
			if (In.AirMode == 1)
			{
				const float A = FMath::Lerp(3.f, 7.f, Speed);
				const FVector Kick = Fwd * (FMath::Sin(T * Tau * 1.6f + Ph) * A + FMath::Sin(T * Tau * 2.9f + Ph) * A * 0.3f)
					+ Left * S * FMath::Sin(T * Tau * 0.45f + Ph) * 3.f;
				const FVector Glide = Foot + Kick + Fwd * S * Turn * 8.f;
				const FVector Streamline = Hip - Left * S * 4.f - Up * LegLen * 0.96f + Kick * 0.3f;
				Target = FMath::Lerp(Glide, Streamline, Dive);
				Pole = FMath::Lerp(AnimPole, Fwd * 40.f, Dive);
			}
			else
			{
				const float Swing = FMath::Sin(T * Tau * 0.55f + i * 0.6f) * 7.f + FMath::Sin(T * Tau * 0.9f + Ph) * 2.5f;
				Target = Hip - Up * LegLen * 0.86f + Fwd * (16.f + Swing - FMath::Max(0.f, Forward) * 12.f) + Left * (Turn * 10.f + S * 3.f);
				Pole = Fwd * 35.f;
			}
			SolveArm(CS, LegU[i], LegL[i], LegF[i], Target, Pole, Alpha, Out);
		}
		Out.Sort([](const FBoneTransform& A, const FBoneTransform& B) { return A.BoneIndex < B.BoneIndex; });
		CS.SafeSetCSBoneTransforms(Out);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(CS, Output.Pose);
	}

	/** Two-bone left-arm IK so the support hand sits on the weapon's foregrip. */
	void ApplyHandIK(FPoseContext& Output) const
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const FCompactPoseBoneIndex Upper = FindBone(Bones, TEXT("upperarm_l"));
		const FCompactPoseBoneIndex Lower = FindBone(Bones, TEXT("lowerarm_l"));
		const FCompactPoseBoneIndex HandL = FindBone(Bones, TEXT("hand_l"));
		const FCompactPoseBoneIndex HandR = FindBone(Bones, TEXT("hand_r"));
		if (!Upper.IsValid() || !Lower.IsValid() || !HandL.IsValid() || !HandR.IsValid())
		{
			return;
		}
		FCSPose<FCompactPose> CS;
		CS.InitPose(Output.Pose);
		FTransform Hand = CS.GetComponentSpaceTransform(HandL);
		if (HandOut.IsValid())
		{
			HandOut->PreHandL = Hand;
			HandOut->bValid = true;
		}
		if (In.HandIKAlpha <= 0.01f)
		{
			return;
		}
		FTransform UpperT = CS.GetComponentSpaceTransform(Upper);
		FTransform LowerT = CS.GetComponentSpaceTransform(Lower);
		const FVector Target = CS.GetComponentSpaceTransform(HandR).TransformPosition(In.HandIKTarget) - Hand.GetRotation().RotateVector(In.HandIKOffset);
		const FVector Effector = FMath::Lerp(Hand.GetLocation(), Target, In.HandIKAlpha);
		const FVector ElbowDir = LowerT.GetLocation() - (UpperT.GetLocation() + Hand.GetLocation()) * 0.5f;
		const FVector JointTarget = ElbowDir.SizeSquared() > 4.f ? LowerT.GetLocation() + ElbowDir.GetSafeNormal() * 60.f : LowerT.GetLocation() + FVector(0.f, 0.f, -60.f);
		const FQuat HandRot = Hand.GetRotation();
		AnimationCore::SolveTwoBoneIK(UpperT, LowerT, Hand, JointTarget, Effector, false, 1.0, 1.05);
		Hand.SetRotation(HandRot);
		TArray<FBoneTransform, TInlineAllocator<3>> ArmOut;
		ArmOut.Add(FBoneTransform(Upper, UpperT));
		ArmOut.Add(FBoneTransform(Lower, LowerT));
		ArmOut.Add(FBoneTransform(HandL, Hand));
		ArmOut.Sort([](const FBoneTransform& A, const FBoneTransform& B) { return A.BoneIndex < B.BoneIndex; });
		CS.SafeSetCSBoneTransforms(ArmOut);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(CS, Output.Pose);
	}

	const FBR_ArmedSet* ArmedSet() const
	{
		if (!ArmedDB.IsValid() || In.ArmedType <= 0 || In.ArmedType > 2)
		{
			return nullptr;
		}
		const FBR_ArmedSet& Set = ArmedDB->Sets[In.ArmedType];
		return Set.IsValid() ? &Set : nullptr;
	}

	const FBR_ArmedSet* StrafeSetPtr() const
	{
		if (!ArmedDB.IsValid() || In.StrafeSet < 0 || In.StrafeSet > 3)
		{
			return nullptr;
		}
		const FBR_ArmedSet& Set = ArmedDB->Sets[In.StrafeSet];
		return Set.IsValid() ? &Set : nullptr;
	}

	/** Ground distance covered by one normalised strafe cycle at the current blend. */
	float StrafeCycleDistance(float Speed) const
	{
		const FBR_ArmedSet* Set = StrafeSetPtr();
		if (!Set || Speed < 1.f)
		{
			return 0.f;
		}
		float Angle = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(In.LocalVelocity.Y), static_cast<float>(In.LocalVelocity.X)));
		if (Angle < 0.f)
		{
			Angle += 360.f;
		}
		const int32 I0 = FMath::FloorToInt(Angle / 45.f) % 8;
		const int32 I1 = (I0 + 1) % 8;
		const float F = FMath::Clamp((Angle - I0 * 45.f) / 45.f, 0.f, 1.f);
		const float JogMix = FMath::Clamp((Speed - 220.f) / 160.f, 0.f, 1.f);
		const float Walk = FMath::Lerp(Set->WalkDist[I0], Set->WalkDist[I1], F);
		const float Jog = FMath::Lerp(Set->JogDist[I0], Set->JogDist[I1], F);
		return FMath::Lerp(Walk, Jog, JogMix);
	}

	static void SampleSeq(const UAnimSequence* Seq, float Time, FPoseContext& Out)
	{
		FAnimationPoseData Data(Out);
		Seq->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time), false, FDeltaTimeRecord(), true));
	}

	static void PinRoot(FPoseContext& Out)
	{
		const FCompactPoseBoneIndex RootIndex(0);
		if (Out.Pose.IsValidIndex(RootIndex))
		{
			Out.Pose[RootIndex] = Out.Pose.GetRefPose(RootIndex);
		}
	}

	void EvaluateBase(FPoseContext& Output) const
	{
		EvaluateLocomotion(Output);
		const FBR_ArmedSet* Set = StrafeSetPtr();
		if (Set && In.StrafeAlpha > 0.01f)
		{
			FPoseContext Strafe(Output);
			EvaluateStrafe(*Set, Strafe);
			for (const FCompactPoseBoneIndex I : Output.Pose.ForEachBoneIndex())
			{
				Output.Pose[I].BlendWith(Strafe.Pose[I], In.StrafeAlpha);
			}
		}
	}

	/** Directional walk / jog blend in actor space, phase-synced by normalised time. */
	void EvaluateStrafe(const FBR_ArmedSet& Set, FPoseContext& Out) const
	{
		struct FItem { const UAnimSequence* Seq; float Weight; float Time; };
		TArray<FItem, TInlineAllocator<6>> Items;
		const float Speed = static_cast<float>(In.LocalVelocity.Size());
		const float IdleW = 1.f - FMath::Clamp(Speed / 80.f, 0.f, 1.f);
		if (IdleW > 0.01f)
		{
			Items.Add({ Set.Aim[1], IdleW, 0.f });
		}
		if (IdleW < 0.99f)
		{
			float Angle = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(In.LocalVelocity.Y), static_cast<float>(In.LocalVelocity.X)));
			if (Angle < 0.f)
			{
				Angle += 360.f;
			}
			const int32 I0 = FMath::FloorToInt(Angle / 45.f) % 8;
			const int32 I1 = (I0 + 1) % 8;
			const float F = FMath::Clamp((Angle - I0 * 45.f) / 45.f, 0.f, 1.f);
			const float JogMix = FMath::Clamp((Speed - 220.f) / 160.f, 0.f, 1.f);
			const float MoveW = 1.f - IdleW;
			auto Add = [&](const UAnimSequence* Seq, float W)
			{
				if (Seq && W > 0.01f)
				{
					Items.Add({ Seq, W, StrafePhase * Seq->GetPlayLength() });
				}
			};
			Add(Set.Walk[I0], MoveW * (1.f - F) * (1.f - JogMix));
			Add(Set.Walk[I1], MoveW * F * (1.f - JogMix));
			Add(Set.Jog[I0], MoveW * (1.f - F) * JogMix);
			Add(Set.Jog[I1], MoveW * F * JogMix);
		}
		if (Items.Num() == 0)
		{
			Items.Add({ Set.Aim[1], 1.f, 0.f });
		}
		if (Items.Num() == 1)
		{
			SampleSeq(Items[0].Seq, Items[0].Time, Out);
		}
		else
		{
			float Total = 0.f;
			for (const FItem& It : Items)
			{
				Total += It.Weight;
			}
			const int32 N = Items.Num();
			TArray<FCompactPose, TInlineAllocator<6>> Poses;
			TArray<FBlendedCurve, TInlineAllocator<6>> Curves;
			TArray<UE::Anim::FStackAttributeContainer, TInlineAllocator<6>> Attributes;
			TArray<float, TInlineAllocator<6>> Weights;
			Poses.SetNum(N, EAllowShrinking::No);
			Curves.SetNum(N, EAllowShrinking::No);
			Attributes.SetNum(N, EAllowShrinking::No);
			Weights.SetNum(N, EAllowShrinking::No);
			for (int32 i = 0; i < N; ++i)
			{
				FPoseContext Ctx(Out);
				SampleSeq(Items[i].Seq, Items[i].Time, Ctx);
				Poses[i].MoveBonesFrom(Ctx.Pose);
				Curves[i].MoveFrom(Ctx.Curve);
				Attributes[i].MoveFrom(Ctx.CustomAttributes);
				Weights[i] = Items[i].Weight / Total;
			}
			FAnimationPoseData OutData(Out);
			FAnimationRuntime::BlendPosesTogether(Poses, Curves, Attributes, Weights, OutData);
		}
		PinRoot(Out);
	}

	/** Looping weapon hold pose. */
	void EvaluateAim(const FBR_ArmedSet& Set, FPoseContext& Out) const
	{
		const float Len = Set.Aim[1]->GetPlayLength();
		SampleSeq(Set.Aim[1], Len > KINDA_SMALL_NUMBER ? FMath::Fmod(AimIdleTime, Len) : 0.f, Out);
		PinRoot(Out);
	}

	/** Bends the spine chain about the mesh's lateral axis so the weapon follows the aim pitch. */
	static void ApplyAimPitch(FPoseContext& Out, float PitchDegrees)
	{
		if (FMath::Abs(PitchDegrees) < 0.1f)
		{
			return;
		}
		const FBoneContainer& Bones = Out.Pose.GetBoneContainer();
		static const TCHAR* Names[] = { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") };
		TArray<FCompactPoseBoneIndex, TInlineAllocator<5>> Chain;
		for (const TCHAR* Name : Names)
		{
			const FCompactPoseBoneIndex Index = FindBone(Bones, Name);
			if (Index.GetInt() != INDEX_NONE)
			{
				Chain.Add(Index);
			}
		}
		if (Chain.Num() == 0)
		{
			return;
		}
		const float Sign = CVarBRAimPitchSign.GetValueOnAnyThread() >= 0 ? 1.f : -1.f;
		const float Step = FMath::DegreesToRadians(PitchDegrees) * Sign / Chain.Num();
		const FVector AxisCS(1.f, 0.f, 0.f);
		for (const FCompactPoseBoneIndex Index : Chain)
		{
			FQuat ParentCS = FQuat::Identity;
			for (FCompactPoseBoneIndex P = Bones.GetParentBoneIndex(Index); P.GetInt() != INDEX_NONE; P = Bones.GetParentBoneIndex(P))
			{
				ParentCS = Out.Pose[P].GetRotation() * ParentCS;
			}
			const FVector AxisLocal = ParentCS.Inverse().RotateVector(AxisCS);
			Out.Pose[Index].SetRotation((FQuat(AxisLocal, Step) * Out.Pose[Index].GetRotation()).GetNormalized());
		}
	}

	/** Weapon hold pose (plus the UpperBody montage slot) over everything from spine_01 up. */
	void ApplyArmedLayer(FPoseContext& Output)
	{
		const FBR_ArmedSet* Set = ArmedSet();
		if (!Set || In.ArmedAlpha <= 0.01f)
		{
			return;
		}
		FPoseContext Upper(Output);
		EvaluateAim(*Set, Upper);
		if (UpperSlotWeight > ZERO_ANIMWEIGHT_THRESH)
		{
			FPoseContext Slotted(Output);
			FAnimationPoseData Src(Upper);
			FAnimationPoseData Dst(Slotted);
			SlotEvaluatePose(UpperSlotName, Src, UpperSourceWeight, Dst, UpperSlotWeight, UpperTotalWeight);
			Upper.Pose.CopyBonesFrom(Slotted.Pose);
		}

		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const FCompactPoseBoneIndex Spine1 = FindBone(Bones, TEXT("spine_01"));
		const FCompactPoseBoneIndex Spine2 = FindBone(Bones, TEXT("spine_02"));
		if (Spine1.GetInt() == INDEX_NONE)
		{
			return;
		}
		TArray<float, TInlineAllocator<160>> Mask;
		Mask.SetNumZeroed(Output.Pose.GetNumBones());
		for (const FCompactPoseBoneIndex I : Output.Pose.ForEachBoneIndex())
		{
			float W = 0.f;
			if (I == Spine1)
			{
				W = 0.5f;
			}
			else if (I == Spine2)
			{
				W = 0.8f;
			}
			else if (I.GetInt() > 0)
			{
				const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(I);
				W = (Parent.GetInt() != INDEX_NONE && Mask[Parent.GetInt()] > 0.f) ? 1.f : 0.f;
			}
			Mask[I.GetInt()] = W;
			if (W > 0.f)
			{
				Output.Pose[I].BlendWith(Upper.Pose[I], W * In.ArmedAlpha);
			}
		}
		ApplyAimPitch(Output, FMath::Clamp(In.AimPitch, -70.f, 70.f) * In.ArmedAlpha);
	}

	// ---------------------------------------------------------------------------------------

	const FBR_LocoClip& Clip(EBR_LocoClip Id) const { return DB->Get(Id); }

	FLayer* Top() { return Layers.Num() ? &Layers.Last() : nullptr; }

	FLayer& Push(EKind Kind, bool bCrouch, EBR_LocoClip ClipId, float BlendTime)
	{
		if (Layers.Num() >= 6)
		{
			Layers.RemoveAt(0);
		}
		FLayer& L = Layers.AddDefaulted_GetRef();
		L.Kind = Kind;
		L.bCrouch = bCrouch;
		L.Clip = ClipId;
		L.BlendTime = FMath::Max(BlendTime, 0.01f);
		L.Alpha = Layers.Num() == 1 ? 1.f : 0.f;
		L.Lean = Lean;
		return L;
	}

	void ComputeGaitWeights(float Speed, bool bCrouch, float OutW[3]) const
	{
		OutW[0] = OutW[1] = OutW[2] = 0.f;
		if (bCrouch)
		{
			OutW[0] = 1.f;
			return;
		}
		const float SW = FMath::Max(Clip(EBR_LocoClip::WalkF).Speed, 1.f);
		const float SR = FMath::Max(Clip(EBR_LocoClip::RunF).Speed, SW + 1.f);
		const float SS = FMath::Max(Clip(EBR_LocoClip::SprintF).Speed, SR + 1.f);
		if (Speed <= SW)
		{
			OutW[0] = 1.f;
		}
		else if (Speed <= SR)
		{
			const float A = (Speed - SW) / (SR - SW);
			OutW[0] = 1.f - A;
			OutW[1] = A;
		}
		else if (Speed <= SS)
		{
			const float A = (Speed - SR) / (SS - SR);
			OutW[1] = 1.f - A;
			OutW[2] = A;
		}
		else
		{
			OutW[2] = 1.f;
		}
	}

	const BRLoco::FGaitSet& SetFor(const FLayer& L, int32 Index) const
	{
		return L.bCrouch ? BRLoco::CrouchSet : BRLoco::StandSets[Index];
	}

	/** Phase in the dominant loop whose foot contacts best match the current pose. */
	float MatchPhase(EBR_LocoClip LoopId) const
	{
		const FBR_LocoClip& C = Clip(LoopId);
		if (!C.IsValid())
		{
			return 0.f;
		}
		float Best = 0.f;
		float BestScore = TNumericLimits<float>::Max();
		for (int32 i = 0; i < 48; ++i)
		{
			const float P = i / 48.f;
			const float T = C.CycleTime(0, P);
			const float Score = FMath::Abs(C.SampleTable(C.ContactL, T) - CurContactL) + FMath::Abs(C.SampleTable(C.ContactR, T) - CurContactR);
			if (Score < BestScore - 0.01f)
			{
				BestScore = Score;
				Best = P;
			}
		}
		return Best;
	}

	void PushMove(bool bCrouch, float BlendTime, const FLayer* CopyFrom = nullptr)
	{
		FLayer& L = Push(EKind::Move, bCrouch, EBR_LocoClip::RunF, BlendTime);
		ComputeGaitWeights(FMath::Max(In.Speed, 150.f), bCrouch, L.GaitW);
		if (CopyFrom && CopyFrom->Kind == EKind::Move)
		{
			L.Phase = CopyFrom->Phase;
			FMemory::Memcpy(L.Cycle, CopyFrom->Cycle, sizeof(L.Cycle));
		}
		else
		{
			int32 Dom = 0;
			for (int32 i = 1; i < 3; ++i)
			{
				if (L.GaitW[i] > L.GaitW[Dom])
				{
					Dom = i;
				}
			}
			L.Phase = MatchPhase(SetFor(L, Dom).F);
		}
	}

	/** Pick the L/R variant whose contacts at the given time best match the current pose. */
	EBR_LocoClip PickFoot(EBR_LocoClip LeftId, float TimeL, float TimeR) const
	{
		const EBR_LocoClip RightId = BRLoco::Offset(LeftId, 1);
		const FBR_LocoClip& A = Clip(LeftId);
		const FBR_LocoClip& B = Clip(RightId);
		if (!B.IsValid())
		{
			return LeftId;
		}
		if (!A.IsValid())
		{
			return RightId;
		}
		const float SA = FMath::Abs(A.SampleTable(A.ContactL, TimeL) - CurContactL) + FMath::Abs(A.SampleTable(A.ContactR, TimeL) - CurContactR);
		const float SB = FMath::Abs(B.SampleTable(B.ContactL, TimeR) - CurContactL) + FMath::Abs(B.SampleTable(B.ContactR, TimeR) - CurContactR);
		return SB < SA ? RightId : LeftId;
	}

	float StopStartTime(const FBR_LocoClip& C) const
	{
		return C.TimeForDistance(FMath::Max(C.TotalDist - In.StopDistance, 0.f));
	}

	void PushIdle(bool bCrouch, float BlendTime)
	{
		Push(EKind::Idle, bCrouch, bCrouch ? EBR_LocoClip::CrouchIdle : EBR_LocoClip::StandIdle, BlendTime);
	}

	void PushStop(bool bCrouch)
	{
		EBR_LocoClip Base = EBR_LocoClip::RunStopL;
		if (bCrouch)
		{
			Base = EBR_LocoClip::CrouchStopL;
		}
		else
		{
			const int32 G = BRLoco::GaitBucket(In.Speed);
			Base = G <= 1 ? EBR_LocoClip::WalkStopL : (G == 2 ? EBR_LocoClip::RunStopL : EBR_LocoClip::SprintStopL);
		}
		const float TL = StopStartTime(Clip(Base));
		const float TR = StopStartTime(Clip(BRLoco::Offset(Base, 1)));
		const EBR_LocoClip Chosen = PickFoot(Base, TL, TR);
		if (!Clip(Chosen).IsValid())
		{
			PushIdle(bCrouch, 0.3f);
			return;
		}
		FLayer& L = Push(EKind::Stop, bCrouch, Chosen, 0.2f);
		L.Time = Chosen == Base ? TL : TR;
	}

	void PushStart(bool bCrouch)
	{
		EBR_LocoClip Base = bCrouch ? EBR_LocoClip::CrouchStartL : (In.MaxSpeed < 320.f ? EBR_LocoClip::WalkStartL : EBR_LocoClip::RunStartL);
		const EBR_LocoClip Chosen = BRLoco::Offset(Base, In.StartAngle >= 0.f ? 1 : 0);
		if (!Clip(Chosen).IsValid())
		{
			PushMove(bCrouch, 0.22f);
			return;
		}
		Push(EKind::Start, bCrouch, Chosen, 0.15f);
	}

	void PushTurn(EBR_LocoClip Id)
	{
		FLayer& L = Push(EKind::Turn, false, Id, 0.15f);
		L.Time = In.TurnTime;
	}

	void PushJump()
	{
		const int32 G = BRLoco::GaitBucket(In.Speed);
		const EBR_LocoClip Base = BRLoco::Offset(EBR_LocoClip::JumpStandL, G * 2);
		const EBR_LocoClip Chosen = PickFoot(Base, 0.f, 0.f);
		if (Clip(Chosen).IsValid())
		{
			Push(EKind::Jump, false, Chosen, 0.12f);
			bNextLandLeft = Chosen != Base;
		}
		else
		{
			Push(EKind::Fall, false, EBR_LocoClip::Fall, 0.3f);
		}
	}

	void PushLand()
	{
		const int32 G = BRLoco::GaitBucket(In.bHasAccel ? In.Speed : 0.f);
		const bool bHeavy = AirMinVz < -1100.f;
		const EBR_LocoClip Id = BRLoco::Offset(EBR_LocoClip::LandStandLightL, G * 4 + (bHeavy ? 2 : 0) + (bNextLandLeft ? 0 : 1));
		bNextLandLeft = !bNextLandLeft;
		if (!Clip(Id).IsValid())
		{
			if (In.bHasAccel)
			{
				PushMove(In.bCrouch, 0.15f);
			}
			else
			{
				PushIdle(In.bCrouch, 0.15f);
			}
			return;
		}
		Push(EKind::Land, false, Id, 0.08f);
	}

	void TickStateMachine(float Dt)
	{
		const float LeanTarget = (In.bGrounded && In.Speed > 50.f) ? FMath::Clamp(In.YawRate / FullLeanYawRate, -1.f, 1.f) : 0.f;
		Lean = FMath::FInterpTo(Lean, LeanTarget, Dt, 6.f);

		if (Layers.Num() == 0)
		{
			if (!In.bGrounded)
			{
				Push(EKind::Fall, false, EBR_LocoClip::Fall, 0.01f);
			}
			else if (In.bHasAccel && In.Speed > 3.f)
			{
				PushMove(In.bCrouch, 0.01f);
			}
			else
			{
				PushIdle(In.bCrouch, 0.01f);
			}
			return;
		}

		FLayer& T = *Top();
		const bool bMoving = In.bHasAccel && In.Speed > 3.f;

		if (!In.bGrounded)
		{
			AirMinVz = FMath::Min(AirMinVz, In.Vz);
			if (T.Kind != EKind::Jump && T.Kind != EKind::Fall)
			{
				AirMinVz = FMath::Min(0.f, In.Vz);
				if (In.Vz > 150.f)
				{
					PushJump();
				}
				else
				{
					Push(EKind::Fall, false, EBR_LocoClip::Fall, 0.35f);
				}
			}
			else if (T.Kind == EKind::Jump)
			{
				const float Len = Clip(T.Clip).Length;
				if (T.Time >= Len - 0.15f || (In.Vz < -300.f && T.Time > Len * 0.5f))
				{
					Push(EKind::Fall, false, EBR_LocoClip::Fall, 0.3f);
				}
			}
			return;
		}

		switch (T.Kind)
		{
		case EKind::Jump:
		case EKind::Fall:
			if (In.bCrouch)
			{
				PushIdle(true, 0.2f);
			}
			else
			{
				PushLand();
			}
			AirMinVz = 0.f;
			break;

		case EKind::Land:
		{
			const float Len = Clip(T.Clip).Length;
			if (In.bCrouch)
			{
				if (bMoving)
				{
					PushMove(true, 0.25f);
				}
				else
				{
					PushIdle(true, 0.25f);
				}
			}
			else if (bMoving && T.Age > FMath::Min(0.3f, Len * 0.4f))
			{
				PushMove(false, 0.3f);
			}
			else if (!bMoving && T.Time >= Len - 0.35f)
			{
				PushIdle(false, 0.35f);
			}
			break;
		}

		case EKind::Idle:
			if (bMoving)
			{
				if (In.bCrouch != T.bCrouch)
				{
					PushMove(In.bCrouch, 0.3f);
				}
				else
				{
					PushStart(In.bCrouch);
				}
			}
			else if (In.bCrouch != T.bCrouch)
			{
				PushIdle(In.bCrouch, 0.3f);
			}
			else if (In.TurnClip >= 0 && !In.bCrouch)
			{
				PushTurn((EBR_LocoClip)In.TurnClip);
			}
			break;

		case EKind::Turn:
			if (BRLoco::IsPivot((int32)T.Clip))
			{
				if (In.TurnClip != (int32)T.Clip)
				{
					if (bMoving)
					{
						PushMove(In.bCrouch, 0.25f);
					}
					else if (In.Speed > 60.f)
					{
						PushStop(In.bCrouch);
					}
					else
					{
						PushIdle(In.bCrouch, 0.3f);
					}
				}
			}
			else if (bMoving)
			{
				PushStart(In.bCrouch);
			}
			else if (In.bCrouch)
			{
				PushIdle(true, 0.3f);
			}
			else if (In.TurnClip < 0)
			{
				PushIdle(false, 0.3f);
			}
			else if (In.TurnClip != (int32)T.Clip)
			{
				PushTurn((EBR_LocoClip)In.TurnClip);
			}
			break;

		case EKind::Start:
		{
			const FBR_LocoClip& C = Clip(T.Clip);
			if (!bMoving)
			{
				if (In.Speed > 60.f)
				{
					PushStop(T.bCrouch);
				}
				else
				{
					PushIdle(T.bCrouch, 0.25f);
				}
			}
			else if (In.bCrouch != T.bCrouch)
			{
				PushMove(In.bCrouch, 0.3f);
			}
			else if (T.Time >= C.Length * 0.75f || T.Travel >= C.TotalDist * 0.8f || (T.Age > 0.4f && In.Speed > In.MaxSpeed * 0.92f))
			{
				PushMove(T.bCrouch, 0.3f);
			}
			break;
		}

		case EKind::Move:
			if (In.bCrouch != T.bCrouch)
			{
				if (bMoving)
				{
					FLayer Copy = T;
					PushMove(In.bCrouch, 0.3f, &Copy);
				}
				else
				{
					PushIdle(In.bCrouch, 0.3f);
				}
			}
			else if (BRLoco::IsPivot(In.TurnClip))
			{
				PushTurn((EBR_LocoClip)In.TurnClip);
			}
			else if (!In.bHasAccel)
			{
				if (In.Speed > 60.f)
				{
					PushStop(T.bCrouch);
				}
				else if (In.Speed < 10.f)
				{
					PushIdle(T.bCrouch, 0.3f);
				}
			}
			break;

		case EKind::Stop:
		{
			const float Len = Clip(T.Clip).Length;
			if (bMoving && T.Age > 0.05f)
			{
				PushMove(In.bCrouch, 0.25f);
			}
			else if (In.bCrouch != T.bCrouch || T.Time >= Len - 0.35f)
			{
				PushIdle(In.bCrouch, 0.4f);
			}
			break;
		}
		}
	}

	void AdvanceMove(FLayer& L, float Dt, bool bIsTop)
	{
		if (bIsTop)
		{
			ComputeGaitWeights(In.Speed, L.bCrouch, L.GaitW);
			L.Lean = Lean;

			float Stride = 0.f;
			float NominalRate = 0.f;
			for (int32 i = 0; i < 3; ++i)
			{
				if (L.GaitW[i] <= 0.f)
				{
					continue;
				}
				const FBR_LocoClip& F = Clip(SetFor(L, i).F);
				if (!F.IsValid())
				{
					continue;
				}
				Stride += L.GaitW[i] * F.Speed * F.AvgCycle();
				NominalRate += L.GaitW[i] / F.AvgCycle();
			}
			if (NominalRate > 0.f)
			{
				const float Wanted = Stride > 1.f ? In.Speed / Stride : NominalRate;
				L.PhaseRate = FMath::Clamp(Wanted, NominalRate * 0.55f, NominalRate * 1.5f);
			}
		}

		L.Phase += Dt * L.PhaseRate;
		while (L.Phase >= 1.f)
		{
			L.Phase -= 1.f;
			for (int32 c = 0; c < (int32)EBR_LocoClip::Count; ++c)
			{
				const int32 N = DB->Clips[c].NumCycles();
				L.Cycle[c] = (uint8)((L.Cycle[c] + 1) % N);
			}
		}
	}

	void AdvanceLayers(float Dt)
	{
		const int32 TopIndex = Layers.Num() - 1;
		for (int32 i = 0; i < Layers.Num(); ++i)
		{
			FLayer& L = Layers[i];
			const bool bIsTop = i == TopIndex;
			L.Age += Dt;
			L.Alpha = FMath::Min(1.f, L.Alpha + Dt / L.BlendTime);

			const FBR_LocoClip& C = Clip(L.Clip);
			switch (L.Kind)
			{
			case EKind::Idle:
			case EKind::Fall:
				if (C.IsValid())
				{
					L.Time = FMath::Fmod(L.Time + Dt, C.Length);
				}
				break;
			case EKind::Jump:
			case EKind::Land:
				L.Time = FMath::Min(L.Time + Dt, C.Length);
				break;
			case EKind::Turn:
				L.Time = (bIsTop && In.TurnClip == (int32)L.Clip) ? In.TurnTime : L.Time + Dt;
				L.Time = FMath::Min(L.Time, C.Length);
				break;
			case EKind::Start:
			{
				float Next = L.Time + Dt;
				if (bIsTop)
				{
					L.Travel += In.Speed * Dt;
					Next = FMath::Clamp(C.TimeForDistance(L.Travel), L.Time + Dt * 0.6f, L.Time + Dt * 1.8f);
				}
				L.Time = FMath::Min(Next, C.Length);
				break;
			}
			case EKind::Stop:
			{
				float Next = L.Time + Dt;
				if (bIsTop && In.Speed > 20.f)
				{
					Next = FMath::Clamp(StopStartTime(C), L.Time + Dt * 0.5f, L.Time + Dt * 2.5f);
				}
				L.Time = FMath::Min(Next, C.Length);
				break;
			}
			case EKind::Move:
				AdvanceMove(L, Dt, bIsTop);
				break;
			}
		}

		// Top-down weights: each layer takes its eased alpha of whatever the layers above left over.
		float Remaining = 1.f;
		int32 FirstAlive = 0;
		for (int32 i = Layers.Num() - 1; i >= 0; --i)
		{
			const float A = (i == 0) ? 1.f : FMath::SmoothStep(0.f, 1.f, Layers[i].Alpha);
			Layers[i].Weight = A * Remaining;
			Remaining *= (1.f - A);
			if (Remaining <= KINDA_SMALL_NUMBER)
			{
				FirstAlive = i;
				break;
			}
		}
		if (FirstAlive > 0)
		{
			Layers.RemoveAt(0, FirstAlive);
		}
	}

	void AddSample(EBR_LocoClip Id, float Time, float Weight, bool bLoop)
	{
		if (Weight <= ZERO_ANIMWEIGHT_THRESH || !Clip(Id).IsValid())
		{
			return;
		}
		Samples.Add({ Id, Time, Weight, bLoop });
	}

	void BuildSamples()
	{
		Samples.Reset();
		for (const FLayer& L : Layers)
		{
			if (L.Weight <= ZERO_ANIMWEIGHT_THRESH)
			{
				continue;
			}
			if (L.Kind != EKind::Move)
			{
				AddSample(L.Clip, L.Time, L.Weight, L.Kind == EKind::Idle || L.Kind == EKind::Fall);
				continue;
			}
			for (int32 g = 0; g < 3; ++g)
			{
				const float GW = L.GaitW[g] * L.Weight;
				if (GW <= ZERO_ANIMWEIGHT_THRESH)
				{
					continue;
				}
				const BRLoco::FGaitSet& S = SetFor(L, g);
				const float A = FMath::Abs(L.Lean);
				const EBR_LocoClip Arc = L.Lean >= 0.f ? S.R : S.L;
				const bool bArcValid = Clip(Arc).IsValid();
				const float ArcW = bArcValid ? A : 0.f;
				AddSample(S.F, Clip(S.F).CycleTime(L.Cycle[(int32)S.F], L.Phase), GW * (1.f - ArcW), true);
				if (bArcValid)
				{
					AddSample(Arc, Clip(Arc).CycleTime(L.Cycle[(int32)Arc], L.Phase), GW * ArcW, true);
				}
			}
		}

		float Total = 0.f;
		float CL = 0.f;
		float CR = 0.f;
		for (const BRLoco::FSample& S : Samples)
		{
			const FBR_LocoClip& C = Clip(S.Clip);
			Total += S.Weight;
			CL += S.Weight * C.SampleTable(C.ContactL, S.Time);
			CR += S.Weight * C.SampleTable(C.ContactR, S.Time);
		}
		if (Total > KINDA_SMALL_NUMBER)
		{
			for (BRLoco::FSample& S : Samples)
			{
				S.Weight /= Total;
			}
			CurContactL = CL / Total;
			CurContactR = CR / Total;
		}
	}

	void SampleClip(const BRLoco::FSample& S, FPoseContext& Out) const
	{
		FAnimationPoseData Data(Out);
		Clip(S.Clip).Seq->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(S.Time), false, FDeltaTimeRecord(), S.bLoop));
	}

	void EvaluateLocomotion(FPoseContext& Output) const
	{
		if (!DB.IsValid() || Samples.Num() == 0)
		{
			Output.ResetToRefPose();
			return;
		}

		if (Samples.Num() == 1)
		{
			SampleClip(Samples[0], Output);
		}
		else
		{
			const int32 N = Samples.Num();
			TArray<FCompactPose, TInlineAllocator<8>> Poses;
			TArray<FBlendedCurve, TInlineAllocator<8>> Curves;
			TArray<UE::Anim::FStackAttributeContainer, TInlineAllocator<8>> Attributes;
			TArray<float, TInlineAllocator<8>> Weights;
			Poses.SetNum(N, EAllowShrinking::No);
			Curves.SetNum(N, EAllowShrinking::No);
			Attributes.SetNum(N, EAllowShrinking::No);
			Weights.SetNum(N, EAllowShrinking::No);

			for (int32 i = 0; i < N; ++i)
			{
				FPoseContext Ctx(Output);
				SampleClip(Samples[i], Ctx);
				Poses[i].MoveBonesFrom(Ctx.Pose);
				Curves[i].MoveFrom(Ctx.Curve);
				Attributes[i].MoveFrom(Ctx.CustomAttributes);
				Weights[i] = Samples[i].Weight;
			}

			FAnimationPoseData OutData(Output);
			FAnimationRuntime::BlendPosesTogether(Poses, Curves, Attributes, Weights, OutData);
		}

		// Clips are authored with root motion; the capsule drives translation, so pin the root.
		const FCompactPoseBoneIndex RootIndex(0);
		if (Output.Pose.IsValidIndex(RootIndex))
		{
			Output.Pose[RootIndex] = Output.Pose.GetRefPose(RootIndex);
		}
	}

	static FCompactPoseBoneIndex FindBone(const FBoneContainer& Bones, const TCHAR* Name)
	{
		const int32 MeshIndex = Bones.GetPoseBoneIndexForBoneName(FName(Name));
		return MeshIndex == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
	}

	/** Pelvis drop + two-bone leg IK so feet sit on uneven ground (offsets traced on the game thread). */
	void ApplyFootIK(FPoseContext& Output) const
	{
		if (In.IKAlpha <= 0.01f)
		{
			return;
		}
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const FCompactPoseBoneIndex Pelvis = FindBone(Bones, TEXT("pelvis"));
		const FCompactPoseBoneIndex Thigh[2] = { FindBone(Bones, TEXT("thigh_l")), FindBone(Bones, TEXT("thigh_r")) };
		const FCompactPoseBoneIndex Calf[2] = { FindBone(Bones, TEXT("calf_l")), FindBone(Bones, TEXT("calf_r")) };
		const FCompactPoseBoneIndex Foot[2] = { FindBone(Bones, TEXT("foot_l")), FindBone(Bones, TEXT("foot_r")) };
		if (!Pelvis.IsValid() || !Thigh[0].IsValid() || !Thigh[1].IsValid() || !Calf[0].IsValid() || !Calf[1].IsValid() || !Foot[0].IsValid() || !Foot[1].IsValid())
		{
			return;
		}

		FCSPose<FCompactPose> CS;
		CS.InitPose(Output.Pose);

		const float P = In.PelvisOffset * In.IKAlpha;
		if (FMath::Abs(P) > 0.01f)
		{
			FTransform T = CS.GetComponentSpaceTransform(Pelvis);
			T.AddToTranslation(FVector(0.f, 0.f, P));
			TArray<FBoneTransform, TInlineAllocator<1>> PelvisOut;
			PelvisOut.Add(FBoneTransform(Pelvis, T));
			CS.SafeSetCSBoneTransforms(PelvisOut);
		}

		TArray<FBoneTransform, TInlineAllocator<6>> LegOut;
		for (int32 i = 0; i < 2; ++i)
		{
			FTransform Hip = CS.GetComponentSpaceTransform(Thigh[i]);
			FTransform Knee = CS.GetComponentSpaceTransform(Calf[i]);
			FTransform Ankle = CS.GetComponentSpaceTransform(Foot[i]);

			const float Delta = In.FootOffset[i] * In.IKAlpha - P;
			FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, In.FootNormal[i].GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector));
			const float MaxTilt = FMath::DegreesToRadians(30.f);
			if (Tilt.GetAngle() > MaxTilt)
			{
				Tilt = FQuat::Slerp(FQuat::Identity, Tilt, MaxTilt / Tilt.GetAngle());
			}
			Tilt = FQuat::Slerp(FQuat::Identity, Tilt, In.IKAlpha);
			if (FMath::Abs(Delta) < 0.05f && Tilt.GetAngle() < 0.01f)
			{
				continue;
			}

			const FVector Effector = Ankle.GetLocation() + FVector(0.f, 0.f, Delta);
			const FVector KneeDir = Knee.GetLocation() - (Hip.GetLocation() + Ankle.GetLocation()) * 0.5f;
			const FVector JointTarget = KneeDir.SizeSquared() > 4.f ? Knee.GetLocation() + KneeDir.GetSafeNormal() * 100.f : Knee.GetLocation() + FVector(0.f, 100.f, 0.f);
			const FQuat AnkleRot = Ankle.GetRotation();
			AnimationCore::SolveTwoBoneIK(Hip, Knee, Ankle, JointTarget, Effector, false, 1.0, 1.2);
			Ankle.SetRotation(Tilt * AnkleRot);

			LegOut.Add(FBoneTransform(Thigh[i], Hip));
			LegOut.Add(FBoneTransform(Calf[i], Knee));
			LegOut.Add(FBoneTransform(Foot[i], Ankle));
		}
		if (LegOut.Num() > 0)
		{
			LegOut.Sort([](const FBoneTransform& A, const FBoneTransform& B) { return A.BoneIndex < B.BoneIndex; });
			CS.SafeSetCSBoneTransforms(LegOut);
		}
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(CS, Output.Pose);
	}
};

// ---------------------------------------------------------------------------------------------

void UBR_LocomotionAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	if (!Database.IsValid())
	{
		BuildDatabase();
	}
	if (!ArmedDatabase.IsValid())
	{
		BuildArmedDatabase();
	}
}

void UBR_LocomotionAnimInstance::BuildArmedDatabase()
{
	TSharedPtr<FBR_ArmedDatabase, ESPMode::ThreadSafe> NewDB = MakeShared<FBR_ArmedDatabase, ESPMode::ThreadSafe>();
	auto Load = [this](const FString& Dir, const FString& Name) -> const UAnimSequence*
	{
		const FString Path = FString::Printf(TEXT("/Game/BR_Anims/%s/%s_UEFN.%s_UEFN"), *Dir, *Name, *Name);
		UAnimSequence* Seq = LoadObject<UAnimSequence>(nullptr, *Path);
		// The restored project does not contain the old /Game/BR_Anims package,
		// but it does contain full-body third-person rifle clips.  Use those as
		// the native BR fallback so the character remains animated in PIE.
		if (!Seq && (Dir == TEXT("Rifle") || Dir == TEXT("RifleLoco") || Dir == TEXT("Pistol") || Dir == TEXT("PistolLoco")))
		{
			FString FallbackName;
			if (Dir == TEXT("Rifle") || Dir == TEXT("Pistol"))
			{
				FallbackName = TEXT("AS_Rifle_Aim_Stand_Idle");
			}
			else
			{
				const bool bJog = Name.Contains(TEXT("Jog"));
				const FString Direction = Name.RightChop(Name.Find(TEXT("_"), ESearchCase::IgnoreCase, ESearchDir::FromEnd) + 1);
				FallbackName = FString::Printf(TEXT("AS_Rifle_Stand_%s_%s"), bJog ? TEXT("Jog") : TEXT("Walk"), *Direction);
			}
			const FString FallbackPath = FString::Printf(TEXT("/Game/Assets/Animations/Humans/Female/Rifle/%s.%s"), *FallbackName, *FallbackName);
			Seq = LoadObject<UAnimSequence>(nullptr, *FallbackPath);
			if (Seq)
			{
				UE_LOG(LogTemp, Log, TEXT("BR Loco: using third-person fallback %s for %s"), *FallbackPath, *Path);
			}
		}
		if (Seq)
		{
			LoadedClips.Add(Seq);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("BR Loco: missing armed clip %s"), *Path);
		}
		return Seq;
	};
	static const TCHAR* Dirs[8] = { TEXT("Fwd"), TEXT("Fwd_Right"), TEXT("Right"), TEXT("Bwd_Right"), TEXT("Bwd"), TEXT("Bwd_Left"), TEXT("Left"), TEXT("Fwd_Left") };

	FBR_ArmedSet& Rifle = NewDB->Sets[1];
	Rifle.Aim[1] = Load(TEXT("Rifle"), TEXT("MF_Rifle_Idle_ADS"));
	FBR_ArmedSet& Pistol = NewDB->Sets[2];
	Pistol.Aim[1] = Load(TEXT("Pistol"), TEXT("MF_Pistol_Idle_ADS"));
	for (int32 i = 0; i < 8; ++i)
	{
		Rifle.Walk[i] = Load(TEXT("RifleLoco"), FString(TEXT("MF_Rifle_Walk_")) + Dirs[i]);
		Rifle.Jog[i] = Load(TEXT("RifleLoco"), FString(TEXT("MF_Rifle_Jog_")) + Dirs[i]);
		Pistol.Walk[i] = Load(TEXT("PistolLoco"), FString(TEXT("MF_Pistol_Walk_")) + Dirs[i]);
		Pistol.Jog[i] = Load(TEXT("PistolLoco"), FString(TEXT("MF_Pistol_Jog_")) + Dirs[i]);
	}

	auto LoadUnarmed = [this](const FString& Rel) -> const UAnimSequence*
	{
		const FString Name = FPaths::GetBaseFilename(Rel);
		const FString Path = FString(BRLoco::ClipRoot) + Rel + TEXT(".") + Name;
		UAnimSequence* Seq = LoadObject<UAnimSequence>(nullptr, *Path);
		if (!Seq)
		{
			// The restored project has a compact directional set rather than the
			// optional UEFN strafe package. Reuse the correct gait family for all
			// directional slots instead of leaving the unarmed layer empty.
			const bool bCrouch = Rel.Contains(TEXT("Crouch"));
			const bool bRun = Rel.StartsWith(TEXT("Run/"));
			const FString FallbackName = bCrouch
				? TEXT("AS_Normal_Crouch_Walk_Fwd")
				: (bRun ? TEXT("AS_Normal_Stand_Jog_Fwd") : TEXT("AS_Normal_Stand_Walk_Fwd"));
			const FString FallbackPath = FString::Printf(TEXT("/Game/Assets/Animations/Humans/Female/Normal/%s.%s"), *FallbackName, *FallbackName);
			Seq = LoadObject<UAnimSequence>(nullptr, *FallbackPath);
			if (Seq)
			{
				UE_LOG(LogTemp, Log, TEXT("BR Loco: using project unarmed fallback %s for %s"), *FallbackPath, *Path);
			}
		}
		if (Seq)
		{
			LoadedClips.Add(Seq);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("BR Loco: missing strafe clip %s"), *Path);
		}
		return Seq;
	};
	static const TCHAR* UnarmedDirs[8] = { TEXT("F"), TEXT("FR"), TEXT("RR"), TEXT("BR"), TEXT("B"), TEXT("BL"), TEXT("LL"), TEXT("FL") };
	FBR_ArmedSet& Stand = NewDB->Sets[0];
	FBR_ArmedSet& Crouch = NewDB->Sets[3];
	Stand.Aim[1] = LoadUnarmed(TEXT("Idle/M_Neutral_Stand_Idle_Loop"));
	Crouch.Aim[1] = LoadUnarmed(TEXT("Idle/M_Neutral_Crouch_Idle_Loop"));
	for (int32 i = 0; i < 8; ++i)
	{
		Stand.Walk[i] = LoadUnarmed(FString(TEXT("Walk/M_Neutral_Walk_Loop_")) + UnarmedDirs[i]);
		Stand.Jog[i] = LoadUnarmed(FString(TEXT("Run/M_Neutral_Run_Loop_")) + UnarmedDirs[i]);
		Crouch.Walk[i] = LoadUnarmed(FString(TEXT("Crouch/M_Neutral_Crouch_Loop_")) + UnarmedDirs[i]);
		Crouch.Jog[i] = Crouch.Walk[i];
	}
	for (FBR_ArmedSet& Set : NewDB->Sets)
	{
		for (int32 i = 0; i < 8; ++i)
		{
			Set.WalkDist[i] = BRLoco::ClipTravel(Set.Walk[i]);
			Set.JogDist[i] = BRLoco::ClipTravel(Set.Jog[i]);
		}
	}
	ArmedDatabase = NewDB;
}

void UBR_LocomotionAnimInstance::BuildDatabase()
{
	static const FName ContactLName(TEXT("contact_l"));
	static const FName ContactRName(TEXT("contact_r"));

	TSharedPtr<FBR_LocoDatabase, ESPMode::ThreadSafe> NewDB = MakeShared<FBR_LocoDatabase, ESPMode::ThreadSafe>();
	LoadedClips.Reset();

	for (int32 Index = 0; Index < (int32)EBR_LocoClip::Count; ++Index)
	{
		const FString Name = FPaths::GetBaseFilename(BRLoco::ClipPaths[Index]);
		const FString Path = FString(BRLoco::ClipRoot) + BRLoco::ClipPaths[Index] + TEXT(".") + Name;
		UAnimSequence* Seq = LoadObject<UAnimSequence>(nullptr, *Path);
		if (!Seq)
		{
			// The restored project contains the playable female character set,
			// while the original native database points at an optional UEFN
			// mannequin package. Resolve every locomotion state to the real
			// project assets so the third-person body cannot fall back to a bind
			// pose just because that optional package is absent.
			FString FallbackName;
			switch (static_cast<EBR_LocoClip>(Index))
			{
			case EBR_LocoClip::StandIdle: FallbackName = TEXT("AS_Normal_Stand_Idle"); break;
			case EBR_LocoClip::CrouchIdle: FallbackName = TEXT("AS_Normal_Crouch_Idle"); break;
			case EBR_LocoClip::WalkF: FallbackName = TEXT("AS_Normal_Stand_Walk_Fwd"); break;
			case EBR_LocoClip::WalkL: FallbackName = TEXT("AS_Normal_Stand_Walk_Left"); break;
			case EBR_LocoClip::WalkR: FallbackName = TEXT("AS_Normal_Stand_Walk_Right"); break;
			case EBR_LocoClip::RunF: FallbackName = TEXT("AS_Normal_Stand_Run_Fwd"); break;
			case EBR_LocoClip::RunL: FallbackName = TEXT("AS_Normal_Stand_Run_LeftFwd"); break;
			case EBR_LocoClip::RunR: FallbackName = TEXT("AS_Normal_Stand_Run_RightFwd"); break;
			case EBR_LocoClip::SprintF: FallbackName = TEXT("AS_Normal_Stand_Jog_Fwd"); break;
			case EBR_LocoClip::SprintL: FallbackName = TEXT("AS_Normal_Stand_Jog_LeftFwd"); break;
			case EBR_LocoClip::SprintR: FallbackName = TEXT("AS_Normal_Stand_Jog_RightFwd"); break;
			case EBR_LocoClip::CrouchF: FallbackName = TEXT("AS_Normal_Crouch_Walk_Fwd"); break;
			case EBR_LocoClip::CrouchL: FallbackName = TEXT("AS_Normal_Crouch_Walk_LeftFwd"); break;
			case EBR_LocoClip::CrouchR: FallbackName = TEXT("AS_Normal_Crouch_Walk_RightFwd"); break;
			case EBR_LocoClip::JumpStandL:
			case EBR_LocoClip::JumpStandR:
			case EBR_LocoClip::JumpWalkL:
			case EBR_LocoClip::JumpWalkR:
			case EBR_LocoClip::JumpRunL:
			case EBR_LocoClip::JumpRunR:
			case EBR_LocoClip::JumpSprintL:
			case EBR_LocoClip::JumpSprintR: FallbackName = TEXT("AS_Normal_Stand_Jump_Start"); break;
			case EBR_LocoClip::Fall: FallbackName = TEXT("AS_Normal_Stand_Jump_Loop"); break;
			case EBR_LocoClip::LandStandLightL:
			case EBR_LocoClip::LandStandLightR:
			case EBR_LocoClip::LandStandHeavyL:
			case EBR_LocoClip::LandStandHeavyR:
			case EBR_LocoClip::LandWalkLightL:
			case EBR_LocoClip::LandWalkLightR:
			case EBR_LocoClip::LandWalkHeavyL:
			case EBR_LocoClip::LandWalkHeavyR:
			case EBR_LocoClip::LandRunLightL:
			case EBR_LocoClip::LandRunLightR:
			case EBR_LocoClip::LandRunHeavyL:
			case EBR_LocoClip::LandRunHeavyR:
			case EBR_LocoClip::LandSprintLightL:
			case EBR_LocoClip::LandSprintLightR:
			case EBR_LocoClip::LandSprintHeavyL:
			case EBR_LocoClip::LandSprintHeavyR: FallbackName = TEXT("AS_Normal_Stand_Jump_End"); break;
			case EBR_LocoClip::WalkStartL:
			case EBR_LocoClip::WalkStartR: FallbackName = TEXT("AS_Normal_Stand_Walk_Fwd"); break;
			case EBR_LocoClip::RunStartL:
			case EBR_LocoClip::RunStartR: FallbackName = TEXT("AS_Normal_Stand_Run_Fwd"); break;
			case EBR_LocoClip::CrouchStartL:
			case EBR_LocoClip::CrouchStartR: FallbackName = TEXT("AS_Normal_Crouch_Walk_Fwd"); break;
			case EBR_LocoClip::Turn090L:
			case EBR_LocoClip::Turn090R:
			case EBR_LocoClip::Turn135L:
			case EBR_LocoClip::Turn135R:
			case EBR_LocoClip::Turn180L:
			case EBR_LocoClip::Turn180R: FallbackName = TEXT("AS_Normal_Stand_Idle"); break;
			case EBR_LocoClip::WalkPivotL:
			case EBR_LocoClip::WalkPivotR: FallbackName = TEXT("AS_Normal_Stand_Walk_Fwd"); break;
			case EBR_LocoClip::RunPivotL:
			case EBR_LocoClip::RunPivotR: FallbackName = TEXT("AS_Normal_Stand_Run_Fwd"); break;
			case EBR_LocoClip::WalkStopL:
			case EBR_LocoClip::WalkStopR:
			case EBR_LocoClip::RunStopL:
			case EBR_LocoClip::RunStopR:
			case EBR_LocoClip::SprintStopL:
			case EBR_LocoClip::SprintStopR:
			case EBR_LocoClip::CrouchStopL:
			case EBR_LocoClip::CrouchStopR: FallbackName = TEXT("AS_Normal_Stand_Idle"); break;
			default: break;
			}
			if (!FallbackName.IsEmpty())
			{
				const FString FallbackPath = FString::Printf(TEXT("/Game/Assets/Animations/Humans/Female/Normal/%s.%s"), *FallbackName, *FallbackName);
				Seq = LoadObject<UAnimSequence>(nullptr, *FallbackPath);
				if (Seq)
				{
					UE_LOG(LogTemp, Log, TEXT("BR Loco: using project fallback %s for %s"), *FallbackPath, *Path);
				}
			}
			if (!Seq)
			{
				UE_LOG(LogTemp, Warning, TEXT("BR Loco: missing clip %s"), *Path);
				continue;
			}
		}
		LoadedClips.Add(Seq);

		FBR_LocoClip& C = NewDB->Clips[Index];
		C.Seq = Seq;
		C.Length = Seq->GetPlayLength();
		const int32 NumSamples = FMath::Max(2, FMath::CeilToInt(C.Length * C.SampleRate) + 1);
		C.ContactL.SetNumUninitialized(NumSamples);
		C.ContactR.SetNumUninitialized(NumSamples);
		C.Dist.SetNumUninitialized(NumSamples);
		C.RootYaw.SetNumUninitialized(NumSamples);

		FVector Prev = FVector::ZeroVector;
		float PrevYaw = 0.f;
		float Travel = 0.f;
		float YawAcc = 0.f;
		for (int32 i = 0; i < NumSamples; ++i)
		{
			const double T = FMath::Min(static_cast<double>(i) / C.SampleRate, static_cast<double>(C.Length));
			const FAnimExtractContext Ctx(T);
			C.ContactL[i] = Seq->EvaluateCurveData(ContactLName, Ctx);
			C.ContactR[i] = Seq->EvaluateCurveData(ContactRName, Ctx);
			const FTransform RootT = Seq->ExtractRootTrackTransform(Ctx, nullptr);
			const FVector Root = RootT.GetTranslation();
			const float Yaw = RootT.GetRotation().Rotator().Yaw;
			if (i > 0)
			{
				Travel += FVector::Dist2D(Root, Prev);
				const float DYaw = FMath::FindDeltaAngleDegrees(PrevYaw, Yaw);
				YawAcc += DYaw;
				if (FMath::Abs(DYaw) > 0.02f)
				{
					C.YawEndTime = static_cast<float>(T);
				}
			}
			Prev = Root;
			PrevYaw = Yaw;
			C.Dist[i] = Travel;
			C.RootYaw[i] = YawAcc;

			if (i > 0 && C.ContactL[i - 1] < 0.5f && C.ContactL[i] >= 0.5f)
			{
				C.Plants.Add(static_cast<float>(T));
			}
		}
		C.TotalDist = Travel;
		C.TotalYaw = YawAcc;
		C.Speed = Travel / FMath::Max(C.Length, KINDA_SMALL_NUMBER);
	}

	Database = NewDB;
}

void UBR_LocomotionAnimInstance::UpdateTurnInPlace(float DeltaSeconds, FBR_LocoInputs& Inputs)
{
	ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	const bool bCanDrive = Character && Move && Database.IsValid() && Character->GetController()
		&& (Character->IsLocallyControlled() || Character->HasAuthority())
		&& Inputs.bGrounded && !Inputs.bCrouch && !bIsSkydiving && !bWantsStrafe && !bBackpedal;

	auto EndPivot = [&]()
	{
		if (bTurnIsPivot && Move)
		{
			Move->bOrientRotationToMovement = bSavedOrientToMovement;
		}
		bTurnIsPivot = false;
	};

	// Pivot: running, then input reverses. Body rotation follows the clip's root yaw.
	if (bTurnIsPivot)
	{
		if (!bCanDrive || !Inputs.bHasAccel)
		{
			EndPivot();
			TurnClip = -1;
		}
		else
		{
			const FBR_LocoClip& Clip = Database->Clips[TurnClip];
			TurnTime += DeltaSeconds;
			const float Alpha = FMath::Abs(Clip.TotalYaw) > 1.f
				? FMath::Clamp(FMath::Abs(Clip.SampleTable(Clip.RootYaw, TurnTime)) / FMath::Abs(Clip.TotalYaw), 0.f, 1.f)
				: FMath::Clamp(TurnTime / 0.4f, 0.f, 1.f);
			Character->SetActorRotation(FRotator(0.f, TurnStartYaw + FMath::FindDeltaAngleDegrees(TurnStartYaw, TurnTargetYaw) * Alpha, 0.f));
			if (TurnTime >= FMath::Min(Clip.Length - 0.1f, FMath::Max(Clip.YawEndTime, 0.3f) + 0.1f))
			{
				EndPivot();
				TurnClip = -1;
			}
		}
		Inputs.TurnClip = TurnClip;
		Inputs.TurnTime = TurnTime;
		return;
	}
	if (bCanDrive && TurnClip < 0 && Inputs.bHasAccel && Inputs.Speed > PivotMinSpeed)
	{
		const float ActorYaw = Character->GetActorRotation().Yaw;
		const float Diff = FMath::FindDeltaAngleDegrees(ActorYaw, Move->GetCurrentAcceleration().Rotation().Yaw);
		const int32 Id = (int32)(Inputs.MaxSpeed < 320.f ? EBR_LocoClip::WalkPivotL : EBR_LocoClip::RunPivotL) + (Diff < 0.f ? 0 : 1);
		if (FMath::Abs(Diff) > PivotAngleThreshold && Database->Clips[Id].IsValid())
		{
			TurnClip = Id;
			TurnTime = 0.f;
			TurnStartYaw = ActorYaw;
			TurnTargetYaw = ActorYaw + Diff;
			bTurnIsPivot = true;
			bSavedOrientToMovement = Move->bOrientRotationToMovement;
			Move->bOrientRotationToMovement = false;
			Inputs.TurnClip = TurnClip;
			Inputs.TurnTime = 0.f;
			return;
		}
	}

	const bool bCanTurn = bCanDrive && !Inputs.bHasAccel && Inputs.Speed < 10.f;
	if (!bCanTurn)
	{
		TurnClip = -1;
		IdleTime = 0.f;
		Inputs.TurnClip = -1;
		return;
	}

	IdleTime += DeltaSeconds;
	const float ActorYaw = Character->GetActorRotation().Yaw;

	if (TurnClip >= 0)
	{
		const FBR_LocoClip& Clip = Database->Clips[TurnClip];
		TurnTime += DeltaSeconds;
		const float YawTime = FMath::Max(Clip.YawEndTime, 0.1f);
		float Alpha = FMath::Abs(Clip.TotalYaw) > 1.f
			? FMath::Abs(Clip.SampleTable(Clip.RootYaw, TurnTime)) / FMath::Abs(Clip.TotalYaw)
			: TurnTime / YawTime;
		Alpha = FMath::Clamp(Alpha, 0.f, 1.f);
		const float Yaw = TurnStartYaw + FMath::FindDeltaAngleDegrees(TurnStartYaw, TurnTargetYaw) * Alpha;
		Character->SetActorRotation(FRotator(0.f, Yaw, 0.f));
		if (TurnTime >= Clip.Length - 0.2f)
		{
			TurnClip = -1;
			IdleTime = 0.f;
		}
	}
	else if (IdleTime > 0.25f)
	{
		const float Diff = FMath::FindDeltaAngleDegrees(ActorYaw, Character->GetControlRotation().Yaw);
		const float Abs = FMath::Abs(Diff);
		if (Abs > TurnInPlaceThreshold)
		{
			const EBR_LocoClip Base = Abs < 112.f ? EBR_LocoClip::Turn090L : (Abs < 157.f ? EBR_LocoClip::Turn135L : EBR_LocoClip::Turn180L);
			const int32 Id = (int32)Base + (Diff < 0.f ? 0 : 1);
			if (Database->Clips[Id].IsValid())
			{
				TurnClip = Id;
				TurnTime = 0.f;
				TurnStartYaw = ActorYaw;
				TurnTargetYaw = ActorYaw + Diff;
			}
		}
	}

	Inputs.TurnClip = TurnClip;
	Inputs.TurnTime = TurnTime;
}

void UBR_LocomotionAnimInstance::UpdateFootIK(float DeltaSeconds, FBR_LocoInputs& Inputs)
{
	static const FName FootNames[2] = { FName(TEXT("foot_l")), FName(TEXT("foot_r")) };

	ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner());
	USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	UWorld* World = GetWorld();
	const UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	const bool bActive = bEnableFootIK && Character && Mesh && World && Move && Inputs.bGrounded && !bIsSkydiving;

	const float TargetAlpha = bActive ? FMath::GetMappedRangeValueClamped(FVector2f(150.f, 450.f), FVector2f(1.f, 0.35f), Inputs.Speed) : 0.f;
	IKAlpha = FMath::FInterpTo(IKAlpha, TargetAlpha, DeltaSeconds, 8.f);

	float Target[2] = { 0.f, 0.f };
	FVector Normal[2] = { FVector::UpVector, FVector::UpVector };
	if (bActive)
	{
		const float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const float FloorDist = Move->CurrentFloor.bBlockingHit ? Move->CurrentFloor.GetDistanceToFloor() : 0.f;
		const float BaseZ = Character->GetActorLocation().Z - HalfHeight - FloorDist;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRFootIK), false, Character);
		for (int32 i = 0; i < 2; ++i)
		{
			const FVector FootWS = Mesh->GetSocketLocation(FootNames[i]);
			const FVector Start(FootWS.X, FootWS.Y, BaseZ + FootTraceUp);
			const FVector End(FootWS.X, FootWS.Y, BaseZ - FootTraceDown);
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && Hit.ImpactNormal.Z > 0.5f)
			{
				Target[i] = FMath::Clamp(static_cast<float>(Hit.ImpactPoint.Z - BaseZ), -MaxFootOffset, MaxFootOffset);
				Normal[i] = Hit.ImpactNormal;
			}
		}
	}

	for (int32 i = 0; i < 2; ++i)
	{
		FootOffset[i] = FMath::FInterpTo(FootOffset[i], Target[i], DeltaSeconds, 15.f);
		FootNormalWS[i] = FMath::VInterpTo(FootNormalWS[i], Normal[i], DeltaSeconds, 10.f).GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector);
	}
	PelvisOffset = FMath::FInterpTo(PelvisOffset, FMath::Min(0.f, FMath::Min(FootOffset[0], FootOffset[1])), DeltaSeconds, 10.f);

	Inputs.IKAlpha = IKAlpha;
	Inputs.PelvisOffset = PelvisOffset;
	for (int32 i = 0; i < 2; ++i)
	{
		Inputs.FootOffset[i] = FootOffset[i];
		Inputs.FootNormal[i] = Mesh ? Mesh->GetComponentTransform().InverseTransformVectorNoScale(FootNormalWS[i]) : FVector::UpVector;
	}
}

void UBR_LocomotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	FBR_LocoInputs Inputs;
	APawn* Pawn = TryGetPawnOwner();
	if (!Pawn)
	{
		PendingInputs = Inputs;
		return;
	}

	Inputs.Speed = GroundSpeed;
	Inputs.Vz = Velocity.Z;
	Inputs.bCrouch = bIsCrouching;

	const ACharacter* Character = Cast<ACharacter>(Pawn);
	const UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	Inputs.bGrounded = Move ? Move->IsMovingOnGround() : true;
	Inputs.MaxSpeed = Move ? Move->GetMaxSpeed() : 500.f;

	FVector Accel = Acceleration;
	if (Pawn->GetLocalRole() == ROLE_SimulatedProxy)
	{
		Inputs.bHasAccel = GroundSpeed > 5.f && GroundSpeed >= LastSpeed - 2.f;
		Accel = Velocity;
	}
	else
	{
		Accel = Move ? Move->GetCurrentAcceleration() : Acceleration;
		Inputs.bHasAccel = Accel.SizeSquared2D() > 1.f;
	}
	LastSpeed = GroundSpeed;
	if (Accel.SizeSquared2D() > 1.f)
	{
		Inputs.StartAngle = FMath::FindDeltaAngleDegrees(Pawn->GetActorRotation().Yaw, Accel.Rotation().Yaw);
	}

	if (GroundSpeed > 30.f && DeltaSeconds > KINDA_SMALL_NUMBER)
	{
		const float Yaw = Velocity.Rotation().Yaw;
		const float Rate = bHasLastVelYaw ? FMath::FindDeltaAngleDegrees(LastVelYaw, Yaw) / DeltaSeconds : 0.f;
		SmoothedYawRate = FMath::FInterpTo(SmoothedYawRate, FMath::Clamp(Rate, -720.f, 720.f), DeltaSeconds, 10.f);
		LastVelYaw = Yaw;
		bHasLastVelYaw = true;
	}
	else
	{
		SmoothedYawRate = FMath::FInterpTo(SmoothedYawRate, 0.f, DeltaSeconds, 10.f);
		bHasLastVelYaw = false;
	}
	Inputs.YawRate = SmoothedYawRate;

	if (Move)
	{
		const float Friction = (Move->bUseSeparateBrakingFriction ? Move->BrakingFriction : Move->GroundFriction) * FMath::Max(Move->BrakingFrictionFactor, 0.f);
		const float Decel = FMath::Max(Move->GetMaxBrakingDeceleration(), 1.f);
		const float V = GroundSpeed;
		Inputs.StopDistance = Friction > 0.01f
			? FMath::Max(0.f, V / Friction - (Decel / (Friction * Friction)) * FMath::Loge(1.f + Friction * V / Decel))
			: (V * V) / (2.f * Decel);
	}

	ArmedAlpha = FMath::FInterpConstantTo(ArmedAlpha, ArmedType > 0 ? 1.f : 0.f, DeltaSeconds, 5.f);
	if (ArmedType > 0)
	{
		LastArmedType = ArmedType;
	}
	const bool bStrafeTarget = Inputs.bGrounded && ((bWantsStrafe && ArmedType > 0) || bBackpedal);
	if (bStrafeTarget)
	{
		LastStrafeSet = Inputs.bCrouch ? 3 : 0;
	}
	StrafeAlpha = FMath::FInterpTo(StrafeAlpha, bStrafeTarget ? 1.f : 0.f, DeltaSeconds, 8.f);
	Inputs.StrafeSet = LastStrafeSet;
	Inputs.ArmedType = LastArmedType;
	Inputs.ArmedAlpha = ArmedAlpha;
	Inputs.StrafeAlpha = StrafeAlpha;
	Inputs.AimPitch = FRotator::NormalizeAxis(Pawn->GetBaseAimRotation().Pitch) + FireKick * FireKickDegrees;
	const FVector LocalVel = Pawn->GetActorRotation().UnrotateVector(Velocity);
	Inputs.LocalVelocity = FVector2D(LocalVel.X, LocalVel.Y);

	Inputs.HandIKAlpha = HandIKAlpha;
	Inputs.HandIKTarget = HandIKTarget;
	Inputs.HandIKOffset = HandIKOffset;
	Inputs.ThrowAlpha = ThrowAlpha;
	Inputs.ThrowCock = ThrowCock;
	Inputs.ThrowUnder = ThrowUnder;
	Inputs.ThrowSwing = ThrowSwing;

	UpdateTurnInPlace(DeltaSeconds, Inputs);
	UpdateFootIK(DeltaSeconds, Inputs);
	UpdateAirInputs(DeltaSeconds, Inputs);

	PendingInputs = Inputs;
}

void UBR_LocomotionAnimInstance::UpdateAirInputs(float DeltaSeconds, FBR_LocoInputs& Inputs)
{
	const APawn* Pawn = TryGetPawnOwner();
	const UBR_SkydiveComponent* Sky = Pawn ? Pawn->FindComponentByClass<UBR_SkydiveComponent>() : nullptr;
	const EBR_SkydiveState State = Sky ? Sky->GetSkydiveState() : EBR_SkydiveState::None;
	const int32 WantMode = State == EBR_SkydiveState::Freefall ? 1 : (State == EBR_SkydiveState::Parachute ? 2 : 0);
	if (WantMode != 0 && WantMode != AirModeShown)
	{
		AirAlpha = FMath::FInterpConstantTo(AirAlpha, 0.f, DeltaSeconds, 6.f);
		if (AirAlpha <= 0.01f || AirModeShown == 0)
		{
			AirModeShown = WantMode;
			AirAlpha = 0.f;
		}
	}
	else
	{
		// Under the canopy the layer waits for the open animation to finish.
		const float Want = WantMode == 1 ? 1.f : (WantMode == 2 && Sky->GetStateAge() > Sky->GetParachuteOpenLength() - 0.3f ? 1.f : 0.f);
		AirAlpha = FMath::FInterpConstantTo(AirAlpha, Want, DeltaSeconds, WantMode == 0 ? 5.f : 2.5f);
	}
	if (Sky && WantMode != 0)
	{
		const float Pitch = FRotator::NormalizeAxis(Pawn->GetBaseAimRotation().Pitch);
		const float Dive = FMath::Clamp(FMath::GetRangePct(Sky->DivePitchRange, -Pitch), 0.f, 1.f);
		const FVector2D Steer = Sky->GetFlightInput();
		AirDive = FMath::FInterpTo(AirDive, Dive, DeltaSeconds, 4.f);
		AirTurn = FMath::FInterpTo(AirTurn, FMath::Clamp(Sky->GetYawRate() / 90.f + Steer.Y * 0.6f, -1.f, 1.f), DeltaSeconds, 4.f);
		AirForward = FMath::FInterpTo(AirForward, Steer.X, DeltaSeconds, 4.f);
	}
	AirTime = FMath::Fmod(AirTime + DeltaSeconds, 3600.f);
	Inputs.AirMode = AirModeShown;
	Inputs.AirAlpha = AirAlpha;
	Inputs.AirDive = AirDive;
	Inputs.AirTurn = AirTurn;
	Inputs.AirForward = AirForward;
	Inputs.AirSpeed = FMath::Clamp(static_cast<float>(Velocity.Size2D()) / 2500.f, 0.f, 1.f);
	Inputs.AirTime = AirTime;
}

FAnimInstanceProxy* UBR_LocomotionAnimInstance::CreateAnimInstanceProxy()
{
	return new FBR_LocoProxy(this);
}

void UBR_LocomotionAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FBR_LocoProxy*>(InProxy);
}
