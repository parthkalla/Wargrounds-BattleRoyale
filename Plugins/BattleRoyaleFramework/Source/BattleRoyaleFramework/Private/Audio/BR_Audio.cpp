#include "Audio/BR_Audio.h"
#include "Actors/BR_Aeroplane.h"
#include "Vehicles/BR_Car.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "Vehicles/BR_Aircraft.h"

static TAutoConsoleVariable<float> CVarBRFootVolume(TEXT("BR.FootVolume"), 1.f, TEXT("Footstep volume multiplier"));
static TAutoConsoleVariable<float> CVarBREngineVolume(TEXT("BR.EngineVolume"), 1.f, TEXT("Aircraft / plane engine volume multiplier"));

namespace BRAudio
{
	namespace Paths
	{
		const TCHAR* Sneaker = TEXT("/Game/Audio/Foley/SoundWaves/Sneaker/Concrete/Foley_fs_1p_sneaker_concrete_{s}_{n}.Foley_fs_1p_sneaker_concrete_{s}_{n}");
		const TCHAR* GravelRun = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Sound/Physical_Materials/Foot_Sounds/Gravel/step_run_gravel_{s}_{n}.step_run_gravel_{s}_{n}");
		const TCHAR* GravelLand = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Sound/Physical_Materials/Foot_Sounds/Gravel/step_land_gravel_{n}.step_land_gravel_{n}");
		const TCHAR* WoodWalk = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Sound/Physical_Materials/Foot_Sounds/Wood/step_walk_wood_floor_{s}_{n}.step_walk_wood_floor_{s}_{n}");
		const TCHAR* WoodLand = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Sound/Physical_Materials/Foot_Sounds/Wood/step_land_wood_floor_{n}.step_land_wood_floor_{n}");
		const TCHAR* Grass = TEXT("/Game/Audio/BR/BR_Grass_Step_{n}.BR_Grass_Step_{n}");
		const TCHAR* Splash = TEXT("/Oceanology_Plugin/Design/Audio/Wave/Wav_Splash-Jumping.Wav_Splash-Jumping");
		const TCHAR* Stroke = TEXT("/Oceanology_Plugin/Design/Audio/Wave/Wav_Water-Swirl-small.Wav_Water-Swirl-small");
		const TCHAR* Underwater = TEXT("/Oceanology_Plugin/Design/Audio/Wave/Wav_Underwater_Loop.Wav_Underwater_Loop");
		const TCHAR* Whiz = TEXT("/Game/DEFINITIVE_FPS_KIT/Common/Sound/Bullet_Whizby/Variant-1/whizby__{i}_.whizby__{i}_");
		const TCHAR* BodyHit = TEXT("/Game/DEFINITIVE_FPS_KIT/NPC/Zombies/Common_Sounds/Zombie_FX/Hit_Body/Zombie_Hit_Body__{i}_.Zombie_Hit_Body__{i}_");
		const TCHAR* Death = TEXT("/Game/DEFINITIVE_FPS_KIT/NPC/Enemys/Sound/Kill/male_npc_death__{i}_.male_npc_death__{i}_");
		const TCHAR* Kill = TEXT("/Game/DEFINITIVE_FPS_KIT/NPC/Enemys/Sound/Kill/Kill_Enemy.Kill_Enemy");
		const TCHAR* Hitmarker = TEXT("/Game/Audio/BR/BR_Hitmarker.BR_Hitmarker");
		const TCHAR* ChuteOpen = TEXT("/Game/Audio/BR/BR_Chute_Open.BR_Chute_Open");
		const TCHAR* ChuteLoop = TEXT("/Game/Audio/BR/BR_Chute_Loop.BR_Chute_Loop");
		const TCHAR* FreefallLoop = TEXT("/Game/Audio/BR/BR_Freefall_Loop.BR_Freefall_Loop");
		const TCHAR* HeliLoop = TEXT("/Game/Audio/BR/BR_Heli_Loop.BR_Heli_Loop");
		const TCHAR* JetLoop = TEXT("/Game/Audio/BR/BR_Jet_Loop.BR_Jet_Loop");
		const TCHAR* PlaneLoop = TEXT("/Game/Audio/BR/BR_Plane_Loop.BR_Plane_Loop");
		const TCHAR* Jump = TEXT("/FPSAnimationPack/SFX/General/S_Jump.S_Jump");
	}

	USoundBase* Load(const TCHAR* Path)
	{
		static TMap<FString, TWeakObjectPtr<USoundBase>> Cache;
		if (TWeakObjectPtr<USoundBase>* Found = Cache.Find(Path))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}
		USoundBase* Sound = LoadObject<USoundBase>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		Cache.Add(Path, Sound);
		return Sound;
	}

	/** Random member of a numbered family: {n} becomes the two-digit index, {i} the plain index, {s} the side (l/r). */
	static USoundBase* Family(const TCHAR* Pattern, int32 First, int32 Last, const TCHAR* Side = TEXT(""))
	{
		const int32 I = FMath::RandRange(First, Last);
		FString Path(Pattern);
		Path.ReplaceInline(TEXT("{n}"), *FString::Printf(TEXT("%02d"), I));
		Path.ReplaceInline(TEXT("{i}"), *FString::FromInt(I));
		Path.ReplaceInline(TEXT("{s}"), Side);
		return Load(*Path);
	}

	static USoundBase* Pick(const TCHAR* Pattern, int32 First, int32 Last)
	{
		return Family(Pattern, First, Last);
	}

	static USoundBase* PickSided(const TCHAR* Pattern, bool bLeft, int32 First, int32 Last)
	{
		return Family(Pattern, First, Last, bLeft ? TEXT("l") : TEXT("r"));
	}

	static USoundBase* PickSneaker(const TCHAR* Kind, int32 Count)
	{
		return Family(Paths::Sneaker, 1, Count, Kind);
	}

	USoundAttenuation* Attenuation(ECat Cat)
	{
		static USoundAttenuation* Table[(int32)ECat::Num] = {};
		USoundAttenuation*& A = Table[(int32)Cat];
		if (A)
		{
			return A;
		}
		struct FProfile { float Inner, Falloff, LpfStart, LpfEnd, LpfFreq; bool bNatural; };
		static const FProfile Profiles[(int32)ECat::Num] = {
			{ 600.f, 38000.f, 2500.f, 30000.f, 1200.f, true },   // Gun
			{ 1500.f, 30000.f, 4000.f, 25000.f, 900.f, true },   // Explosion
			{ 150.f, 3500.f, 800.f, 3500.f, 3000.f, false },     // Impact
			{ 120.f, 2600.f, 600.f, 2600.f, 2500.f, false },     // Foot
			{ 120.f, 1800.f, 500.f, 1800.f, 3000.f, false },     // Foley
			{ 200.f, 4000.f, 1000.f, 4000.f, 2500.f, false },    // Voice
			{ 150.f, 900.f, 300.f, 900.f, 4000.f, false },       // Whiz
			{ 1800.f, 32000.f, 4000.f, 30000.f, 700.f, true },   // Vehicle
			{ 3000.f, 50000.f, 6000.f, 45000.f, 600.f, true },   // Plane
		};
		const FProfile& P = Profiles[(int32)Cat];
		A = NewObject<USoundAttenuation>(GetTransientPackage());
		A->AddToRoot();
		FSoundAttenuationSettings& S = A->Attenuation;
		S.bAttenuate = true;
		S.bSpatialize = true;
		S.AttenuationShape = EAttenuationShape::Sphere;
		S.AttenuationShapeExtents = FVector(P.Inner, 0.f, 0.f);
		S.FalloffDistance = P.Falloff;
		S.DistanceAlgorithm = P.bNatural ? EAttenuationDistanceModel::NaturalSound : EAttenuationDistanceModel::Logarithmic;
		S.dBAttenuationAtMax = -50.f;
		S.bAttenuateWithLPF = true;
		S.LPFRadiusMin = P.LpfStart;
		S.LPFRadiusMax = P.LpfEnd;
		S.LPFFrequencyAtMin = 20000.f;
		S.LPFFrequencyAtMax = P.LpfFreq;
		S.NonSpatializedRadiusStart = 60.f;
		S.NonSpatializedRadiusEnd = 20.f;
		return A;
	}

	USoundConcurrency* Concurrency(ECat Cat)
	{
		static USoundConcurrency* Table[(int32)ECat::Num] = {};
		USoundConcurrency*& C = Table[(int32)Cat];
		if (C)
		{
			return C;
		}
		static const int32 MaxCounts[(int32)ECat::Num] = { 24, 8, 16, 14, 10, 8, 3, 8, 2 };
		C = NewObject<USoundConcurrency>(GetTransientPackage());
		C->AddToRoot();
		C->Concurrency.MaxCount = MaxCounts[(int32)Cat];
		C->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
		return C;
	}

	void PlayAt(const UObject* Context, USoundBase* Sound, const FVector& Location, ECat Cat, float Volume, float PitchJitter)
	{
		const UWorld* World = Context ? Context->GetWorld() : nullptr;
		if (!Sound || !World || World->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		const float Pitch = 1.f + FMath::FRandRange(-PitchJitter, PitchJitter);
		UGameplayStatics::PlaySoundAtLocation(Context, Sound, Location, Volume, Pitch, 0.f, Attenuation(Cat), Concurrency(Cat));
	}

	bool IsLocalHuman(const APawn* Pawn)
	{
		const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
		return PC && PC->IsLocalController();
	}

	static APlayerController* LocalPC(const UWorld* World)
	{
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	static bool ListenerLocation(const UWorld* World, FVector& Out)
	{
		APlayerController* PC = LocalPC(World);
		if (!PC || !PC->IsLocalController())
		{
			return false;
		}
		FVector Front, Right;
		PC->GetAudioListenerPosition(Out, Front, Right);
		return true;
	}

	void BulletPass(const AActor* Shooter, const FVector& Start, const FVector& End)
	{
		const UWorld* World = Shooter ? Shooter->GetWorld() : nullptr;
		APlayerController* PC = LocalPC(World);
		const APawn* Me = PC ? PC->GetPawn() : nullptr;
		if (!Me || Me == Shooter || World->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		static double LastWhiz = 0.0;
		const double Now = World->GetTimeSeconds();
		if (Now - LastWhiz < 0.07)
		{
			return;
		}
		const FVector Head = Me->GetActorLocation() + FVector(0.f, 0.f, 60.f);
		const FVector Closest = FMath::ClosestPointOnSegment(Head, Start, End);
		const float Dist = static_cast<float>(FVector::Dist(Closest, Head));
		if (Dist > 450.f || FVector::DistSquared(Closest, End) < FMath::Square(60.f) || FVector::DistSquared(Closest, Start) < FMath::Square(400.f))
		{
			return;
		}
		LastWhiz = Now;
		PlayAt(Me, Pick(Paths::Whiz, 1, 15), Closest, ECat::Whiz, FMath::GetMappedRangeValueClamped(FVector2f(80.f, 450.f), FVector2f(1.f, 0.45f), Dist), 0.08f);
	}

	void HitConfirm(const APawn* Shooter, bool bKill)
	{
		if (!IsLocalHuman(Shooter))
		{
			return;
		}
		UGameplayStatics::PlaySound2D(Shooter, Load(Paths::Hitmarker), 0.45f, FMath::FRandRange(0.97f, 1.03f));
		if (bKill)
		{
			UGameplayStatics::PlaySound2D(Shooter, Load(Paths::Kill), 0.8f);
		}
	}
}

bool UBR_AudioSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE) && !IsRunningDedicatedServer();
}

TStatId UBR_AudioSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBR_AudioSubsystem, STATGROUP_Tickables);
}

void UBR_AudioSubsystem::Deinitialize()
{
	for (UAudioComponent* Bed : { FreefallBed.Get(), ChuteBed.Get(), UnderwaterBed.Get() })
	{
		if (Bed)
		{
			Bed->Stop();
		}
	}
	Super::Deinitialize();
}

void UBR_AudioSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	FVector Listener;
	if (!World || !World->HasBegunPlay() || !BRAudio::ListenerLocation(World, Listener))
	{
		return;
	}
	const float Dt = FMath::Min(DeltaTime, 0.1f);
	for (TActorIterator<ACharacter> It(World); It; ++It)
	{
		TickCharacter(*It, Chars.FindOrAdd(*It), Listener, Dt);
	}
	for (auto It = Chars.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	TickLocalBeds(Dt);
	TickEngines(Listener);
}

void UBR_AudioSubsystem::TickCharacter(ACharacter* C, FCharState& S, const FVector& Listener, float Dt)
{
	UCharacterMovementComponent* Move = C->GetCharacterMovement();
	if (!Move)
	{
		return;
	}
	const FVector Vel = C->GetVelocity();
	const float Speed2D = static_cast<float>(Vel.Size2D());
	const bool bNear = FVector::DistSquared(C->GetActorLocation(), Listener) < FMath::Square(6000.f);
	const bool bInPlane = C->IsA<ABR_Character>() && static_cast<ABR_Character*>(C)->IsInPlane();
	const bool bHidden = C->IsHidden() || !C->GetRootComponent() || C->GetRootComponent()->GetAttachParent() != nullptr;
	const bool bGrounded = Move->IsMovingOnGround() && !bInPlane && !bHidden;

	const UBR_DamageReceiverComponent* Damage = C->FindComponentByClass<UBR_DamageReceiverComponent>();
	const UBR_SwimComponent* Swim = C->FindComponentByClass<UBR_SwimComponent>();
	const UBR_SkydiveComponent* Sky = C->FindComponentByClass<UBR_SkydiveComponent>();
	const bool bSwimming = Swim && Swim->IsSwimming();

	if (Damage)
	{
		const float Health = Damage->GetHealth();
		const bool bDead = Health <= 0.f;
		if (S.Health >= 0.f && bNear)
		{
			if (bDead && !S.bDead)
			{
				BRAudio::PlayAt(C, BRAudio::Pick(BRAudio::Paths::Death, 1, 7), C->GetActorLocation() + FVector(0.f, 0.f, 50.f), BRAudio::ECat::Voice, 0.9f, 0.06f);
			}
			else if (!bDead && Health < S.Health - 0.5f)
			{
				const float Vol = BRAudio::IsLocalHuman(C) ? 0.9f : 0.6f;
				BRAudio::PlayAt(C, BRAudio::Pick(BRAudio::Paths::BodyHit, 1, 12), C->GetActorLocation() + FVector(0.f, 0.f, 40.f), BRAudio::ECat::Impact, Vol, 0.08f);
			}
		}
		S.Health = Health;
		S.bDead = bDead;
		if (bDead)
		{
			return;
		}
	}

	if (Sky)
	{
		const uint8 NewSky = static_cast<uint8>(Sky->GetSkydiveState());
		if (NewSky != S.SkyState && Sky->GetSkydiveState() == EBR_SkydiveState::Parachute && bNear)
		{
			BRAudio::PlayAt(C, BRAudio::Load(BRAudio::Paths::ChuteOpen), C->GetActorLocation() + FVector(0.f, 0.f, 300.f), BRAudio::ECat::Voice, 1.f, 0.05f);
		}
		S.SkyState = NewSky;
	}

	if (bNear && !bHidden)
	{
		if (bSwimming)
		{
			if (!S.bSwimming && S.LastVelZ < -350.f)
			{
				BRAudio::PlayAt(C, BRAudio::Load(BRAudio::Paths::Splash), C->GetActorLocation(), BRAudio::ECat::Voice, FMath::GetMappedRangeValueClamped(FVector2f(350.f, 2500.f), FVector2f(0.5f, 1.f), -S.LastVelZ), 0.06f);
			}
			S.SwimAccum += Dt * (Speed2D > 60.f ? 1.f : 0.35f);
			if (S.SwimAccum >= 0.85f)
			{
				S.SwimAccum = 0.f;
				BRAudio::PlayAt(C, BRAudio::Load(BRAudio::Paths::Stroke), C->GetActorLocation(), BRAudio::ECat::Foot, Speed2D > 60.f ? 0.55f : 0.25f, 0.12f);
			}
		}
		else if (bGrounded)
		{
			if (!S.bGrounded && S.LastVelZ < -320.f)
			{
				PlayLand(C, TraceSurface(C), -S.LastVelZ);
				S.StepAccum = 0.f;
			}
			if (Speed2D > 40.f)
			{
				const bool bCrouch = C->bIsCrouched;
				const float StepLen = bCrouch ? 85.f : FMath::GetMappedRangeValueClamped(FVector2f(150.f, 650.f), FVector2f(100.f, 195.f), Speed2D);
				S.StepAccum += Speed2D * Dt;
				if (S.StepAccum >= StepLen)
				{
					S.StepAccum -= StepLen;
					S.bLeftFoot = !S.bLeftFoot;
					const float Vol = bCrouch ? 0.22f : FMath::GetMappedRangeValueClamped(FVector2f(150.f, 620.f), FVector2f(0.4f, 0.85f), Speed2D);
					PlayStep(C, TraceSurface(C), Speed2D, Vol, S.bLeftFoot);
				}
			}
			else
			{
				S.StepAccum = 60.f;
			}
		}
		else if (S.bGrounded && Vel.Z > 250.f && !bInPlane)
		{
			const ESurface Surface = TraceSurface(C);
			if (Surface == ESurface::Hard)
			{
				BRAudio::PlayAt(C, BRAudio::PickSneaker(TEXT("jump"), 17), C->GetActorLocation() - FVector(0.f, 0.f, 80.f), BRAudio::ECat::Foot, 0.7f * CVarBRFootVolume.GetValueOnGameThread());
			}
			BRAudio::PlayAt(C, BRAudio::Load(BRAudio::Paths::Jump), C->GetActorLocation(), BRAudio::ECat::Foley, 0.5f);
		}
	}
	S.bGrounded = bGrounded;
	S.bSwimming = bSwimming;
	S.LastVelZ = static_cast<float>(Vel.Z);
}

UBR_AudioSubsystem::ESurface UBR_AudioSubsystem::TraceSurface(const ACharacter* C) const
{
	const float Half = C->GetCapsuleComponent() ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Start = C->GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRFootstep), false, C);
	Params.bReturnPhysicalMaterial = true;
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, Start - FVector(0.f, 0.f, Half + 60.f), ECC_Visibility, Params))
	{
		return ESurface::Hard;
	}
	if (const UPhysicalMaterial* PM = Hit.PhysMaterial.Get())
	{
		const FString Name = PM->GetName();
		if (Name.Contains(TEXT("Grass")) || Name.Contains(TEXT("Snow")) || Name.Contains(TEXT("Mud")) || Name.Contains(TEXT("Foliage")))
		{
			return ESurface::Grass;
		}
		if (Name.Contains(TEXT("Dirt")) || Name.Contains(TEXT("Gravel")) || Name.Contains(TEXT("Sand")))
		{
			return ESurface::Gravel;
		}
		if (Name.Contains(TEXT("Wood")))
		{
			return ESurface::Wood;
		}
		if (Name.Contains(TEXT("Water")))
		{
			return ESurface::Water;
		}
		if (Name.Contains(TEXT("Rock")) || Name.Contains(TEXT("Stone")) || Name.Contains(TEXT("Concrete")) || Name.Contains(TEXT("Metal")))
		{
			return ESurface::Hard;
		}
	}
	const UPrimitiveComponent* Comp = Hit.GetComponent();
	if (Comp && Comp->GetClass()->GetName().Contains(TEXT("Landscape")))
	{
		return ESurface::Grass;
	}
	const AActor* Actor = Hit.GetActor();
	const FString ActorName = Actor ? Actor->GetName() : FString();
	if (ActorName.Contains(TEXT("Wood")) || ActorName.Contains(TEXT("Loghouse")) || ActorName.Contains(TEXT("Plank")))
	{
		return ESurface::Wood;
	}
	return ESurface::Hard;
}

void UBR_AudioSubsystem::PlayStep(const ACharacter* C, ESurface Surface, float Speed, float Volume, bool bLeft)
{
	const FVector Foot = C->GetActorLocation() - FVector(0.f, 0.f, C->GetCapsuleComponent() ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f);
	const float Vol = Volume * CVarBRFootVolume.GetValueOnGameThread() * (BRAudio::IsLocalHuman(C) ? 0.75f : 1.f);
	using namespace BRAudio;
	switch (Surface)
	{
	case ESurface::Grass:
		PlayAt(C, Pick(Paths::Grass, 1, 6), Foot, ECat::Foot, Vol * 0.8f, 0.1f);
		break;
	case ESurface::Gravel:
		PlayAt(C, PickSided(Paths::GravelRun, bLeft, 1, 6), Foot, ECat::Foot, Vol * 0.75f, 0.06f);
		break;
	case ESurface::Wood:
		PlayAt(C, PickSided(Paths::WoodWalk, bLeft, 1, 6), Foot, ECat::Foot, Vol, 0.05f);
		break;
	case ESurface::Water:
		PlayAt(C, Load(Paths::Stroke), Foot, ECat::Foot, Vol * 0.6f, 0.15f);
		break;
	default:
		PlayAt(C, Speed > 300.f ? PickSneaker(TEXT("run"), 29) : PickSneaker(TEXT("walk"), 30), Foot, ECat::Foot, Vol, 0.05f);
		break;
	}
}

void UBR_AudioSubsystem::PlayLand(const ACharacter* C, ESurface Surface, float Impact)
{
	const FVector Foot = C->GetActorLocation() - FVector(0.f, 0.f, 80.f);
	const float Vol = FMath::GetMappedRangeValueClamped(FVector2f(320.f, 1200.f), FVector2f(0.45f, 1.f), Impact) * CVarBRFootVolume.GetValueOnGameThread();
	using namespace BRAudio;
	switch (Surface)
	{
	case ESurface::Grass:
		PlayAt(C, Pick(Paths::Grass, 1, 6), Foot, ECat::Foot, Vol, 0.1f);
		PlayAt(C, Pick(Paths::Grass, 1, 6), Foot, ECat::Foot, Vol * 0.8f, 0.2f);
		break;
	case ESurface::Gravel:
		PlayAt(C, Pick(Paths::GravelLand, 1, 4), Foot, ECat::Foot, Vol, 0.05f);
		break;
	case ESurface::Wood:
		PlayAt(C, Pick(Paths::WoodLand, 1, 5), Foot, ECat::Foot, Vol, 0.05f);
		break;
	case ESurface::Water:
		PlayAt(C, Load(Paths::Splash), Foot, ECat::Voice, Vol * 0.6f, 0.05f);
		break;
	default:
		PlayAt(C, PickSneaker(TEXT("land"), 20), Foot, ECat::Foot, Vol, 0.05f);
		break;
	}
}

void UBR_AudioSubsystem::SetBed(TObjectPtr<UAudioComponent>& Comp, const TCHAR* Sound, float TargetVolume, float Pitch, float Dt)
{
	if (!Comp)
	{
		if (TargetVolume <= 0.01f)
		{
			return;
		}
		Comp = UGameplayStatics::CreateSound2D(GetWorld(), BRAudio::Load(Sound), 1.f, 1.f, 0.f, nullptr, false, false);
		if (!Comp)
		{
			return;
		}
		Comp->SetVolumeMultiplier(0.001f);
	}
	const float Current = Comp->VolumeMultiplier;
	const float Next = FMath::FInterpTo(Current, TargetVolume, Dt, TargetVolume > Current ? 3.f : 2.f);
	Comp->SetVolumeMultiplier(FMath::Max(Next, 0.001f));
	Comp->SetPitchMultiplier(Pitch);
	if (Next > 0.01f && !Comp->IsPlaying())
	{
		Comp->Play(FMath::FRandRange(0.f, 3.f));
	}
	else if (Next <= 0.01f && Comp->IsPlaying())
	{
		Comp->Stop();
	}
}

void UBR_AudioSubsystem::TickLocalBeds(float Dt)
{
	APlayerController* PC = BRAudio::LocalPC(GetWorld());
	ACharacter* Me = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	const UBR_SkydiveComponent* Sky = Me ? Me->FindComponentByClass<UBR_SkydiveComponent>() : nullptr;
	const UBR_SwimComponent* Swim = Me ? Me->FindComponentByClass<UBR_SwimComponent>() : nullptr;
	const EBR_SkydiveState State = Sky ? Sky->GetSkydiveState() : EBR_SkydiveState::None;
	const float Speed = Me ? static_cast<float>(Me->GetVelocity().Size()) : 0.f;

	float FreefallVol = 0.f, FreefallPitch = 1.f, ChuteVol = 0.f;
	if (State == EBR_SkydiveState::Freefall)
	{
		FreefallVol = FMath::GetMappedRangeValueClamped(FVector2f(800.f, 6000.f), FVector2f(0.35f, 1.f), Speed);
		FreefallPitch = FMath::GetMappedRangeValueClamped(FVector2f(800.f, 6000.f), FVector2f(0.85f, 1.15f), Speed);
	}
	else if (State == EBR_SkydiveState::Parachute)
	{
		FreefallVol = 0.22f;
		FreefallPitch = 0.8f;
		ChuteVol = 0.6f;
	}
	SetBed(FreefallBed, BRAudio::Paths::FreefallLoop, FreefallVol, FreefallPitch, Dt);
	SetBed(ChuteBed, BRAudio::Paths::ChuteLoop, ChuteVol, FMath::GetMappedRangeValueClamped(FVector2f(300.f, 1500.f), FVector2f(0.9f, 1.1f), Speed), Dt);
	SetBed(UnderwaterBed, BRAudio::Paths::Underwater, (Swim && Swim->IsCameraUnderwater()) || ABR_Car::IsViewUnderwater(PC) ? 0.8f : 0.f, 1.f, Dt);
}

void UBR_AudioSubsystem::TickEngines(const FVector& Listener)
{
	UWorld* World = GetWorld();
	const float Master = CVarBREngineVolume.GetValueOnGameThread();
	auto Drive = [&](AActor* Actor, const TCHAR* Sound, BRAudio::ECat Cat, float Volume, float Pitch)
	{
		TWeakObjectPtr<UAudioComponent>& Comp = Engines.FindOrAdd(Actor);
		const float Range = Cat == BRAudio::ECat::Plane ? 52000.f : 34000.f;
		const bool bAudible = Volume > 0.01f && FVector::DistSquared(Actor->GetActorLocation(), Listener) < FMath::Square(Range);
		if (!Comp.IsValid())
		{
			if (!bAudible)
			{
				return;
			}
			Comp = UGameplayStatics::SpawnSoundAttached(BRAudio::Load(Sound), Actor->GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true,
				Volume * Master, Pitch, FMath::FRandRange(0.f, 3.f), BRAudio::Attenuation(Cat), nullptr, false);
			return;
		}
		UAudioComponent* A = Comp.Get();
		if (!bAudible)
		{
			if (A->IsPlaying())
			{
				A->Stop();
			}
			return;
		}
		A->SetVolumeMultiplier(Volume * Master);
		A->SetPitchMultiplier(Pitch);
		if (!A->IsPlaying())
		{
			A->Play(FMath::FRandRange(0.f, 3.f));
		}
	};
	for (TActorIterator<ABR_Aircraft> It(World); It; ++It)
	{
		const float Throttle = It->GetThrottle();
		if (It->IsJet())
		{
			const bool bRunning = It->IsPiloted() || Throttle > 0.02f || It->GetSpeed() > 200.f;
			Drive(*It, BRAudio::Paths::JetLoop, BRAudio::ECat::Vehicle, bRunning ? 0.35f + 0.65f * Throttle : 0.f, 0.75f + 0.45f * Throttle);
		}
		else
		{
			Drive(*It, BRAudio::Paths::HeliLoop, BRAudio::ECat::Vehicle, FMath::Pow(FMath::Clamp(Throttle, 0.f, 1.f), 0.7f), 0.55f + 0.45f * Throttle);
		}
	}
	for (TActorIterator<ABR_Aeroplane> It(World); It; ++It)
	{
		Drive(*It, BRAudio::Paths::PlaneLoop, BRAudio::ECat::Plane, It->IsHidden() ? 0.f : 1.f, 1.f);
	}
	for (auto It = Engines.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
}
