#include "Game/BR_Fx.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Audio/BR_Audio.h"

namespace BRFx
{
	const TCHAR* HeliDust = TEXT("/Game/VigilanteContent/Shared/Particles/ParticleSystems/NS_Heli_Ground_Dust.NS_Heli_Ground_Dust");
	const TCHAR* JetExhaust = TEXT("/Game/VigilanteContent/Vehicles/East_Fighter_Su33/FX/NS_East_Fighter_Su33_Jet.NS_East_Fighter_Su33_Jet");
	const TCHAR* JetDamaged = TEXT("/Game/VigilanteContent/Vehicles/East_Fighter_Su33/FX/NS_East_FIghter_Su33_Damaged.NS_East_FIghter_Su33_Damaged");

	const TCHAR* WaterSplash = TEXT("/Game/Warehouse/Effects/Footprints_01/ns_Footprint_01_01_SplashWater.ns_Footprint_01_01_SplashWater");
	const TCHAR* GroundDust = TEXT("/Game/VigilanteContent/Shared/Particles/ParticleSystems/NS_Dust_Wheel_04.NS_Dust_Wheel_04");

	static UNiagaraSystem* Load(const TCHAR* Path)
	{
		static TMap<FString, TWeakObjectPtr<UNiagaraSystem>> Cache;
		if (TWeakObjectPtr<UNiagaraSystem>* Found = Cache.Find(Path))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}
		UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Path);
		Cache.Add(Path, System);
		return System;
	}

	bool ShouldRender(const UWorld* World)
	{
		return World && World->GetNetMode() != NM_DedicatedServer;
	}

	void SetFloat(UNiagaraComponent* Comp, FName Name, float Value)
	{
		if (Comp && Comp->IsActive())
		{
			Comp->SetVariableFloat(Name, Value);
		}
	}

	void SetAttached(TObjectPtr<UNiagaraComponent>& Comp, const TCHAR* System, USceneComponent* Parent, bool bOn, const FVector& Offset, float Scale, FName Socket)
	{
		if (!Parent || !ShouldRender(Parent->GetWorld()))
		{
			return;
		}
		if (!Comp && bOn)
		{
			if (UNiagaraSystem* Sys = Load(System))
			{
				Comp = UNiagaraFunctionLibrary::SpawnSystemAttached(Sys, Parent, Socket, Offset, FRotator::ZeroRotator, FVector(Scale), EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None, true, true);
			}
			return;
		}
		if (Comp && Comp->IsActive() != bOn)
		{
			bOn ? Comp->Activate(true) : Comp->Deactivate();
		}
	}

	void SetAtLocation(TObjectPtr<UNiagaraComponent>& Comp, const TCHAR* System, UWorld* World, bool bOn, const FVector& Location, float Scale)
	{
		if (!ShouldRender(World))
		{
			return;
		}
		if (!Comp && bOn)
		{
			if (UNiagaraSystem* Sys = Load(System))
			{
				Comp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Sys, Location, FRotator::ZeroRotator, FVector(Scale), false, true, ENCPoolMethod::None, true);
			}
			return;
		}
		if (!Comp)
		{
			return;
		}
		if (bOn)
		{
			Comp->SetWorldLocation(Location);
		}
		if (Comp->IsActive() != bOn)
		{
			bOn ? Comp->Activate(true) : Comp->Deactivate();
		}
	}

	void Burst(UWorld* World, const TCHAR* System, const FVector& Location, float Scale)
	{
		if (!ShouldRender(World))
		{
			return;
		}
		if (UNiagaraSystem* Sys = Load(System))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Sys, Location, FRotator::ZeroRotator, FVector(Scale), true, true, ENCPoolMethod::AutoRelease, true);
		}
	}
}

void BRFx::OwnerSound(const UActorComponent* Comp, USoundBase* Sound, float Volume)
{
	const APawn* Pawn = Comp ? Cast<APawn>(Comp->GetOwner()) : nullptr;
	if (!Sound || !Pawn || !ShouldRender(Pawn->GetWorld()))
	{
		return;
	}
	const APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (PC && PC->IsLocalController())
	{
		UGameplayStatics::PlaySound2D(Pawn, Sound, Volume);
	}
	else
	{
		BRAudio::PlayAt(Pawn, Sound, Pawn->GetActorLocation(), BRAudio::ECat::Foley, Volume, 0.03f);
	}
}
