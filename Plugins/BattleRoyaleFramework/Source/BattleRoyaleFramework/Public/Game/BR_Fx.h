#pragma once

#include "CoreMinimal.h"

class UNiagaraComponent;
class USceneComponent;
class UWorld;
class UActorComponent;
class USoundBase;

namespace BRFx
{
	extern BATTLEROYALEFRAMEWORK_API const TCHAR* HeliDust;
	extern BATTLEROYALEFRAMEWORK_API const TCHAR* JetExhaust;
	extern BATTLEROYALEFRAMEWORK_API const TCHAR* JetDamaged;

	extern BATTLEROYALEFRAMEWORK_API const TCHAR* WaterSplash;
	extern BATTLEROYALEFRAMEWORK_API const TCHAR* GroundDust;

	/** False on dedicated servers (no visuals). */
	BATTLEROYALEFRAMEWORK_API bool ShouldRender(const UWorld* World);

	/** Keeps an attached, looping system alive and toggles it; spawns it on first use. */
	BATTLEROYALEFRAMEWORK_API void SetAttached(TObjectPtr<UNiagaraComponent>& Comp, const TCHAR* System, USceneComponent* Parent, bool bOn, const FVector& Offset = FVector::ZeroVector, float Scale = 1.f, FName Socket = NAME_None);

	/** Sets a user float parameter while the system is active. */
	BATTLEROYALEFRAMEWORK_API void SetFloat(UNiagaraComponent* Comp, FName Name, float Value);

	/** Keeps a free-standing looping system at Location while bOn. */
	BATTLEROYALEFRAMEWORK_API void SetAtLocation(TObjectPtr<UNiagaraComponent>& Comp, const TCHAR* System, UWorld* World, bool bOn, const FVector& Location, float Scale = 1.f);

	/** 2D for the local human owner of Comp, positional at the owner for everyone else (bots, remote players). */
	BATTLEROYALEFRAMEWORK_API void OwnerSound(const UActorComponent* Comp, USoundBase* Sound, float Volume = 1.f);

	/** One-shot burst. */
	BATTLEROYALEFRAMEWORK_API void Burst(UWorld* World, const TCHAR* System, const FVector& Location, float Scale = 1.f);
}
