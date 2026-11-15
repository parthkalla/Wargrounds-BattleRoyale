#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BR_Audio.generated.h"

class AActor;
class APawn;
class ACharacter;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;
class USoundConcurrency;

namespace BRAudio
{
	/** Distance profile used for a positional sound. */
	enum class ECat : uint8
	{
		Gun,
		Explosion,
		Impact,
		Foot,
		Foley,
		Voice,
		Whiz,
		Vehicle,
		Plane,
		Num
	};

	BATTLEROYALEFRAMEWORK_API USoundAttenuation* Attenuation(ECat Cat);
	BATTLEROYALEFRAMEWORK_API USoundConcurrency* Concurrency(ECat Cat);
	BATTLEROYALEFRAMEWORK_API USoundBase* Load(const TCHAR* Path);

	/** Positional one-shot with the category's falloff, low-pass and voice limit. PitchJitter randomises pitch by +/- that fraction. */
	BATTLEROYALEFRAMEWORK_API void PlayAt(const UObject* Context, USoundBase* Sound, const FVector& Location, ECat Cat, float Volume = 1.f, float PitchJitter = 0.04f);

	/** True when Pawn is driven by a local human (not a bot, not a remote player). */
	BATTLEROYALEFRAMEWORK_API bool IsLocalHuman(const APawn* Pawn);

	/** Crack/whiz for the local listener when a bullet from Shooter passes close by. */
	BATTLEROYALEFRAMEWORK_API void BulletPass(const AActor* Shooter, const FVector& Start, const FVector& End);

	/** Hitmarker tick (or kill confirm) for a local human shooter. */
	BATTLEROYALEFRAMEWORK_API void HitConfirm(const APawn* Shooter, bool bKill);
}

/**
 * Game-world sound director: footsteps, jumps, landings, swim splashes, hit and death sounds for every character
 * near the listener, plus the local player's wind / parachute / underwater beds and aircraft engine loops.
 * It only observes gameplay state, so nothing has to be replicated for it.
 */
UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_AudioSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

private:
	struct FCharState
	{
		float StepAccum = 0.f;
		float SwimAccum = 0.f;
		float LastVelZ = 0.f;
		float Health = -1.f;
		uint8 SkyState = 0;
		bool bGrounded = true;
		bool bSwimming = false;
		bool bDead = false;
		bool bLeftFoot = false;
	};

	enum class ESurface : uint8 { Hard, Grass, Gravel, Wood, Water };

	void TickCharacter(ACharacter* C, FCharState& S, const FVector& Listener, float Dt);
	ESurface TraceSurface(const ACharacter* C) const;
	void PlayStep(const ACharacter* C, ESurface Surface, float Speed, float Volume, bool bLeft);
	void PlayLand(const ACharacter* C, ESurface Surface, float Impact);
	void TickLocalBeds(float Dt);
	void TickEngines(const FVector& Listener);
	void SetBed(TObjectPtr<UAudioComponent>& Comp, const TCHAR* Sound, float TargetVolume, float Pitch, float Dt);

	TMap<TWeakObjectPtr<ACharacter>, FCharState> Chars;
	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<UAudioComponent>> Engines;

	UPROPERTY()
	TObjectPtr<UAudioComponent> FreefallBed;

	UPROPERTY()
	TObjectPtr<UAudioComponent> ChuteBed;

	UPROPERTY()
	TObjectPtr<UAudioComponent> UnderwaterBed;

	float EngineScanTimer = 0.f;
};
