#include "Game/BR_Performance.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/StreamableManager.h"
#include "Items/BR_ItemTypes.h"
#include "Weapons/BR_GunTypes.h"
#include "Weapons/BR_Grenade.h"

namespace BRPerf
{
	static const TCHAR* Section = TEXT("BattleRoyale.Performance");
	static const FName CullTag(TEXT("BRPerfCull"));

	static float CullForRadius(float Radius, int32 Quality)
	{
		// Quality 0 (low) .. 3 (epic) stretches the distances.
		const float Mult = 70.f + 30.f * Quality;
		return FMath::Clamp(Radius * Mult, 5000.f, 45000.f);
	}

	static void ApplyCulling(UWorld* World, int32 Quality)
	{
		int32 Touched = 0;
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* Comp = *It;
			if (!Comp || Comp->GetWorld() != World || !Comp->IsRegistered() || Comp->Mobility == EComponentMobility::Movable)
			{
				continue;
			}
			if (Comp->GetOwner() && Comp->GetOwner()->GetClass()->GetName().Contains(TEXT("Landscape")))
			{
				continue;
			}
			if (UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp))
			{
				const bool bOurs = ISM->ComponentTags.Contains(CullTag);
				if ((ISM->InstanceEndCullDistance > 0 && !bOurs) || !ISM->GetStaticMesh())
				{
					continue;
				}
				const float R = ISM->GetStaticMesh()->GetBounds().SphereRadius * ISM->GetComponentScale().GetMax();
				if (R > 1500.f)
				{
					continue;
				}
				const int32 End = FMath::RoundToInt(CullForRadius(R, Quality));
				ISM->SetCullDistances(FMath::RoundToInt(End * 0.8f), End);
				ISM->ComponentTags.AddUnique(CullTag);
				++Touched;
				continue;
			}
			if ((Comp->LDMaxDrawDistance > 0.f || Comp->CachedMaxDrawDistance > 0.f) && !Comp->ComponentTags.Contains(CullTag))
			{
				continue;
			}
			const float R = Comp->Bounds.SphereRadius;
			if (R <= 0.f || R > 1500.f)
			{
				continue;
			}
			Comp->SetCullDistance(CullForRadius(R, Quality));
			Comp->ComponentTags.AddUnique(CullTag);
			++Touched;
		}
		UE_LOG(LogTemp, Display, TEXT("BRPerf: culling set on %d components (quality %d)"), Touched, Quality);
	}

	static void ApplyLowEndTweaks(int32 Quality)
	{
		if (Quality > 1)
		{
			return;
		}
		auto Set = [](const TCHAR* Name, int32 Value)
		{
			if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
			{
				Var->Set(Value, ECVF_SetByGameSetting);
			}
		};
		Set(TEXT("r.MotionBlurQuality"), 0);
		Set(TEXT("r.DistanceFieldAO"), 0);
		Set(TEXT("r.SSR.Quality"), Quality == 0 ? 0 : 1);
		Set(TEXT("r.Shadow.MaxCSMResolution"), Quality == 0 ? 1024 : 2048);
		Set(TEXT("r.Shadow.CSM.MaxCascades"), Quality == 0 ? 2 : 3);
		Set(TEXT("r.VolumetricFog"), 0);
		Set(TEXT("r.SkyAtmosphere.FastSkyLUT"), 1);
		Set(TEXT("foliage.LODDistanceScale"), 1);
	}

	void ApplyClientPerf(UWorld* World)
	{
		if (!World || GIsEditor || World->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
		if (!Settings)
		{
			return;
		}
		bool bDone = false;
		GConfig->GetBool(Section, TEXT("AutoDetected"), bDone, GGameUserSettingsIni);
		if (!bDone)
		{
			Settings->RunHardwareBenchmark();
			Settings->ApplyHardwareBenchmarkResults();
			// Four-core CPUs without SMT (e.g. i5 3rd gen) are CPU bound: cap at High.
			if (FPlatformMisc::NumberOfCoresIncludingHyperthreads() <= 4 && Settings->GetOverallScalabilityLevel() > 2)
			{
				Settings->SetOverallScalabilityLevel(2);
			}
			Settings->SetFrameRateLimit(FPlatformMisc::NumberOfCoresIncludingHyperthreads() <= 4 ? 60.f : 0.f);
			Settings->ApplySettings(false);
			Settings->SaveSettings();
			GConfig->SetBool(Section, TEXT("AutoDetected"), true, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		const int32 Quality = FMath::Clamp(Settings->GetViewDistanceQuality(), 0, 3);
		ApplyLowEndTweaks(Settings->GetOverallScalabilityLevel() < 0 ? Quality : Settings->GetOverallScalabilityLevel());
		ApplyCulling(World, Quality);
	}

	static FAutoConsoleCommandWithWorldAndArgs QualityCmd(
		TEXT("BR.Quality"),
		TEXT("BR.Quality <0-3>: set overall scalability (0 low .. 3 epic), save it and re-apply culling. BR.Quality auto re-runs detection."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
			if (!Settings || Args.Num() == 0)
			{
				return;
			}
			if (Args[0].Equals(TEXT("auto"), ESearchCase::IgnoreCase))
			{
				GConfig->SetBool(Section, TEXT("AutoDetected"), false, GGameUserSettingsIni);
				ApplyClientPerf(World);
				return;
			}
			const int32 Level = FMath::Clamp(FCString::Atoi(*Args[0]), 0, 3);
			Settings->SetOverallScalabilityLevel(Level);
			Settings->ApplySettings(false);
			Settings->SaveSettings();
			ApplyLowEndTweaks(Level);
			ApplyCulling(World, Level);
		}));
}

namespace BRPerf
{
	static TSharedPtr<FStreamableHandle> PreloadHandle;

	float GetPreloadProgress()
	{
		return PreloadHandle.IsValid() && !PreloadHandle->HasLoadCompleted() ? PreloadHandle->GetProgress() : 1.f;
	}

	void PreloadGameplayAssets()
	{
		static FStreamableManager Streamable;
		TSharedPtr<FStreamableHandle>& Handle = PreloadHandle;
		if (Handle.IsValid())
		{
			return;
		}
		TArray<FSoftObjectPath> Paths;
		for (const FBR_GunSpec& Gun : BRGuns::All())
		{
			for (const FSoftObjectPath& P : { Gun.Mesh, Gun.FireSound, Gun.ReloadSound })
			{
				if (P.IsValid())
				{
					Paths.AddUnique(P);
				}
			}
		}
		for (const FBR_ItemSpec& Item : BRItems::All())
		{
			for (const FSoftObjectPath& P : { Item.Mesh, Item.Icon })
			{
				if (P.IsValid())
				{
					Paths.AddUnique(P);
				}
			}
		}
		BRNades::GetAssetPaths(Paths);
		Handle = Streamable.RequestAsyncLoad(Paths, FStreamableDelegate(), FStreamableManager::AsyncLoadHighPriority, true);
		UE_LOG(LogTemp, Log, TEXT("BRPerf: async preloading %d gameplay assets"), Paths.Num());
	}
}