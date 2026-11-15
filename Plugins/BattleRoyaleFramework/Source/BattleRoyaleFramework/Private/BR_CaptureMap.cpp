#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#include "TextureResource.h"

// Top-down orthographic capture of the whole level for the HUD map.
// BR.CaptureMap [Tiles=8] [TilePx=512] [Lo=-201600] [Hi=201600] [CamZ=60000] [ExposureBias=0] [Shadows=1] [LoY=Lo]
// Writes Saved/BR_Map/map_color.png and map_height.bin (float32 world Z, row-major, +X right, +Y down).
namespace BRCaptureMap
{
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ASceneCapture2D> Capture;
		TObjectPtr<UTextureRenderTarget2D> ColorRT = nullptr;
		TObjectPtr<UTextureRenderTarget2D> DepthRT = nullptr;
		int32 Tiles = 8;
		int32 TilePx = 512;
		double Lo = -201600.0;
		double Hi = 201600.0;
		/** Y start of the square; X uses Lo..Hi. */
		double LoY = -201600.0;
		double CamZ = 60000.0;
		float ExposureBias = 0.f;
		bool bShadows = true;
		int32 Index = 0;
		TArray<TPair<TWeakObjectPtr<UStaticMeshComponent>, FIntPoint>> SavedCull;
		TArray<TPair<FString, FString>> SavedCVars;
		float Wait = 0.f;
		TArray<FColor> Color;
		TArray<float> Height;
		FTSTicker::FDelegateHandle Handle;
	};

	static TUniquePtr<FState> GState;

	static void SetCVar(FState& S, const TCHAR* Name, const TCHAR* Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			S.SavedCVars.Emplace(Name, Var->GetString());
			Var->Set(Value, ECVF_SetByConsole);
		}
	}

	// Gameplay culling (BRPerf + level cull volumes) hides trees and buildings from a camera 600 m up.
	static void LiftCulling(FState& S, UWorld* World)
	{
		for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
		{
			UStaticMeshComponent* Comp = *It;
			if (!Comp || Comp->GetWorld() != World || !Comp->IsRegistered())
			{
				continue;
			}
			if (Comp->GetOwner() && Comp->GetOwner()->GetClass()->GetName().Contains(TEXT("Landscape")))
			{
				continue;
			}
			if (UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp))
			{
				if (ISM->InstanceEndCullDistance > 0)
				{
					S.SavedCull.Emplace(Comp, FIntPoint(ISM->InstanceStartCullDistance, ISM->InstanceEndCullDistance));
					ISM->SetCullDistances(0, 0);
				}
				continue;
			}
			if (Comp->LDMaxDrawDistance > 0.f || Comp->CachedMaxDrawDistance > 0.f)
			{
				S.SavedCull.Emplace(Comp, FIntPoint(FMath::RoundToInt(Comp->LDMaxDrawDistance), 0));
				Comp->SetCullDistance(0.f);
			}
		}
		SetCVar(S, TEXT("r.ViewDistanceScale"), TEXT("50"));
		SetCVar(S, TEXT("r.StaticMeshLODDistanceScale"), TEXT("0.05"));
		SetCVar(S, TEXT("foliage.LODDistanceScale"), TEXT("20"));
		SetCVar(S, TEXT("foliage.DitheredLOD"), TEXT("0"));
		UE_LOG(LogTemp, Display, TEXT("BR.CaptureMap: lifted culling on %d components"), S.SavedCull.Num());
	}

	static void RestoreCulling(FState& S)
	{
		for (const TPair<TWeakObjectPtr<UStaticMeshComponent>, FIntPoint>& P : S.SavedCull)
		{
			UStaticMeshComponent* Comp = P.Key.Get();
			if (!Comp)
			{
				continue;
			}
			if (UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Comp))
			{
				ISM->SetCullDistances(P.Value.X, P.Value.Y);
			}
			else
			{
				Comp->SetCullDistance(static_cast<float>(P.Value.X));
			}
		}
		for (const TPair<FString, FString>& P : S.SavedCVars)
		{
			if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(*P.Key))
			{
				Var->Set(*P.Value, ECVF_SetByConsole);
			}
		}
		S.SavedCull.Reset();
		S.SavedCVars.Reset();
	}

	static void PlaceTile(FState& S)
	{
		const int32 I = S.Index % S.Tiles;
		const int32 J = S.Index / S.Tiles;
		const double W = (S.Hi - S.Lo) / S.Tiles;
		const FVector Loc(S.Lo + (I + 0.5) * W, S.LoY + (J + 0.5) * W, S.CamZ);
		// Pitch -90 / Yaw -90: image right = +X, image down = +Y (north up, matches the HUD map UVs).
		S.Capture->SetActorLocationAndRotation(Loc, FRotator(-90.f, -90.f, 0.f));
		USceneCaptureComponent2D* Comp = S.Capture->GetCaptureComponent2D();
		Comp->CaptureSource = SCS_FinalColorLDR;
		Comp->TextureTarget = S.ColorRT;
		Comp->bCaptureEveryFrame = true;
		S.Wait = S.Index == 0 ? 4.0f : 1.2f;
	}

	static void Finish(FState& S)
	{
		const int32 N = S.Tiles * S.TilePx;
		const FString Dir = FPaths::ProjectSavedDir() / TEXT("BR_Map");
		IFileManager::Get().MakeDirectory(*Dir, true);

		IImageWrapperModule& Module = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
		TSharedPtr<IImageWrapper> Png = Module.CreateImageWrapper(EImageFormat::PNG);
		for (FColor& C : S.Color)
		{
			C.A = 255;
		}
		Png->SetRaw(S.Color.GetData(), S.Color.Num() * sizeof(FColor), N, N, ERGBFormat::BGRA, 8);
		const TArray64<uint8>& Bytes = Png->GetCompressed();
		FFileHelper::SaveArrayToFile(Bytes, *(Dir / TEXT("map_color.png")));

		TArray<uint8> Raw;
		Raw.Append(reinterpret_cast<const uint8*>(S.Height.GetData()), S.Height.Num() * sizeof(float));
		FFileHelper::SaveArrayToFile(Raw, *(Dir / TEXT("map_height.bin")));
		UE_LOG(LogTemp, Display, TEXT("BR.CaptureMap: wrote %dx%d to %s"), N, N, *Dir);

		RestoreCulling(S);
		if (S.Capture.IsValid())
		{
			S.Capture->Destroy();
		}
		S.ColorRT->RemoveFromRoot();
		S.DepthRT->RemoveFromRoot();
	}

	static bool Tick(float DeltaTime)
	{
		if (!GState)
		{
			return false;
		}
		FState& S = *GState;
		if (!S.World.IsValid() || !S.Capture.IsValid())
		{
			RestoreCulling(S);
			GState.Reset();
			return false;
		}
		S.Wait -= DeltaTime;
		if (S.Wait > 0.f)
		{
			return true;
		}

		USceneCaptureComponent2D* Comp = S.Capture->GetCaptureComponent2D();
		Comp->bCaptureEveryFrame = false;
		Comp->CaptureScene();
		TArray<FColor> TileColor;
		S.ColorRT->GameThread_GetRenderTargetResource()->ReadPixels(TileColor);

		Comp->CaptureSource = SCS_SceneDepth;
		Comp->TextureTarget = S.DepthRT;
		Comp->CaptureScene();
		TArray<FLinearColor> TileDepth;
		S.DepthRT->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(TileDepth);

		const int32 N = S.Tiles * S.TilePx;
		const int32 I = S.Index % S.Tiles;
		const int32 J = S.Index / S.Tiles;
		if (TileColor.Num() == S.TilePx * S.TilePx && TileDepth.Num() == S.TilePx * S.TilePx)
		{
			for (int32 Y = 0; Y < S.TilePx; ++Y)
			{
				for (int32 X = 0; X < S.TilePx; ++X)
				{
					const int32 Src = Y * S.TilePx + X;
					const int32 Dst = (J * S.TilePx + Y) * N + (I * S.TilePx + X);
					S.Color[Dst] = TileColor[Src];
					S.Height[Dst] = static_cast<float>(S.CamZ - TileDepth[Src].R);
				}
			}
		}
		UE_LOG(LogTemp, Display, TEXT("BR.CaptureMap: tile %d/%d"), S.Index + 1, S.Tiles * S.Tiles);

		++S.Index;
		if (S.Index >= S.Tiles * S.Tiles)
		{
			Finish(S);
			GState.Reset();
			return false;
		}
		PlaceTile(S);
		return true;
	}

	static void Start(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || GState)
		{
			return;
		}
		TUniquePtr<FState> S = MakeUnique<FState>();
		S->World = World;
		if (Args.Num() > 0) S->Tiles = FMath::Clamp(FCString::Atoi(*Args[0]), 1, 32);
		if (Args.Num() > 1) S->TilePx = FMath::Clamp(FCString::Atoi(*Args[1]), 64, 2048);
		if (Args.Num() > 2) S->Lo = FCString::Atod(*Args[2]);
		if (Args.Num() > 3) S->Hi = FCString::Atod(*Args[3]);
		if (Args.Num() > 4) S->CamZ = FCString::Atod(*Args[4]);
		if (Args.Num() > 5) S->ExposureBias = FCString::Atof(*Args[5]);
		if (Args.Num() > 6) S->bShadows = FCString::Atoi(*Args[6]) != 0;
		S->LoY = Args.Num() > 7 ? FCString::Atod(*Args[7]) : S->Lo;

		const int32 N = S->Tiles * S->TilePx;
		S->Color.SetNumZeroed(N * N);
		S->Height.SetNumZeroed(N * N);

		S->ColorRT = NewObject<UTextureRenderTarget2D>();
		S->ColorRT->RenderTargetFormat = RTF_RGBA8;
		S->ColorRT->InitAutoFormat(S->TilePx, S->TilePx);
		S->ColorRT->UpdateResourceImmediate(true);
		S->ColorRT->AddToRoot();
		S->DepthRT = NewObject<UTextureRenderTarget2D>();
		S->DepthRT->RenderTargetFormat = RTF_RGBA32f;
		S->DepthRT->InitAutoFormat(S->TilePx, S->TilePx);
		S->DepthRT->UpdateResourceImmediate(true);
		S->DepthRT->AddToRoot();

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ASceneCapture2D* Capture = World->SpawnActor<ASceneCapture2D>(FVector(0, 0, S->CamZ), FRotator(-90.f, -90.f, 0.f), Params);
		USceneCaptureComponent2D* Comp = Capture->GetCaptureComponent2D();
		Comp->ProjectionType = ECameraProjectionMode::Orthographic;
		Comp->OrthoWidth = static_cast<float>((S->Hi - S->Lo) / S->Tiles);
		Comp->bAutoCalculateOrthoPlanes = false;
		Comp->bCaptureOnMovement = false;
		Comp->bAlwaysPersistRenderingState = true;
		Comp->ShowFlags.SetFog(false);
		Comp->ShowFlags.SetVolumetricFog(false);
		Comp->ShowFlags.SetCloud(false);
		Comp->ShowFlags.SetAtmosphere(false);
		Comp->ShowFlags.SetMotionBlur(false);
		Comp->ShowFlags.SetEyeAdaptation(false);
		Comp->ShowFlags.SetLightFunctions(false);
		Comp->ShowFlags.SetDynamicShadows(S->bShadows);
		Comp->MaxViewDistanceOverride = -1.f;
		Comp->LODDistanceFactor = 0.05f;
		Comp->PostProcessSettings.bOverride_AutoExposureMethod = true;
		Comp->PostProcessSettings.AutoExposureMethod = AEM_Manual;
		Comp->PostProcessSettings.bOverride_AutoExposureBias = true;
		Comp->PostProcessSettings.AutoExposureBias = S->ExposureBias;
		Comp->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		Comp->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
		Comp->PostProcessBlendWeight = 1.f;
		S->Capture = Capture;
		LiftCulling(*S, World);

		GState = MoveTemp(S);
		PlaceTile(*GState);
		GState->Handle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
		UE_LOG(LogTemp, Display, TEXT("BR.CaptureMap: started %d tiles of %d px"), GState->Tiles * GState->Tiles, GState->TilePx);
	}

	static FAutoConsoleCommandWithWorldAndArgs CaptureMapCommand(
		TEXT("BR.CaptureMap"),
		TEXT("Top-down orthographic capture of the level for the HUD map. Args: Tiles TilePx Lo Hi CamZ ExposureBias"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Start));
}
