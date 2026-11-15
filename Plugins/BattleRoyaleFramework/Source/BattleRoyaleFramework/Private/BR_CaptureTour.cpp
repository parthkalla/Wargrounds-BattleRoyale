#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "UnrealClient.h"

/** "BR.CaptureTour <shots.txt>": each line "name x y z pitch yaw"; screenshots go next to the file, then the game exits. */
namespace BRCaptureTour
{
	struct FShot
	{
		FString Name;
		FVector Location;
		FRotator Rotation;
	};

	struct FState
	{
		TArray<FShot> Shots;
		FString Dir;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		int32 Index = 0;
		int32 Phase = 0;
		double NextTime = 0.0;
		int32 Frames = 0;
		double WindowStart = 0.0;
	};

	static TSharedPtr<FState> GState;

	static void ApplyView(FState& S)
	{
		UWorld* World = S.World.Get();
		if (!World)
		{
			return;
		}
		if (!S.Camera.IsValid())
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACameraActor* Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, P);
			if (Cam)
			{
				Cam->GetCameraComponent()->SetFieldOfView(75.f);
				Cam->GetCameraComponent()->bConstrainAspectRatio = false;
			}
			S.Camera = Cam;
		}
		ACameraActor* Cam = S.Camera.Get();
		if (!Cam)
		{
			return;
		}
		const FShot& Shot = S.Shots[S.Index];
		Cam->SetActorLocationAndRotation(Shot.Location, Shot.Rotation);
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->SetViewTarget(Cam);
			if (PC->GetHUD())
			{
				PC->GetHUD()->bShowHUD = false;
			}
		}
	}

	static bool Tick(float)
	{
		if (!GState.IsValid())
		{
			return false;
		}
		FState& S = *GState;
		const double Now = FPlatformTime::Seconds();
		if (Now >= S.WindowStart)
		{
			S.Frames++;
		}
		if (Now < S.NextTime)
		{
			if (S.Phase == 1)
			{
				ApplyView(S);
			}
			return true;
		}
		if (S.Index >= S.Shots.Num())
		{
			FPlatformMisc::RequestExit(false, TEXT("BR.CaptureTour"));
			GState.Reset();
			return false;
		}
		if (S.Phase == 0)
		{
			ApplyView(S);
			S.Phase = 1;
			S.Frames = 0;
			S.WindowStart = Now + (S.Index == 0 ? 35.0 : 4.0);
			S.NextTime = Now + (S.Index == 0 ? 45.0 : 12.0);
		}
		else
		{
			ApplyView(S);
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(S.Dir, S.Shots[S.Index].Name + TEXT(".png")), false, false);
			const double Span = Now - S.WindowStart;
			UE_LOG(LogTemp, Display, TEXT("BR_CAPTURE %s fps=%.1f"), *S.Shots[S.Index].Name, Span > 0.0 ? (S.Frames - 1) / Span : 0.0);
			S.Phase = 0;
			S.Index++;
			S.NextTime = Now + 2.0;
		}
		return true;
	}

	static void Run(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1 || !World)
		{
			return;
		}
		TArray<FString> Lines;
		if (!FFileHelper::LoadFileToStringArray(Lines, *Args[0]))
		{
			UE_LOG(LogTemp, Error, TEXT("BR_CAPTURE cannot read %s"), *Args[0]);
			return;
		}
		GState = MakeShared<FState>();
		GState->Dir = FPaths::GetPath(Args[0]);
		GState->World = World;
		for (const FString& Line : Lines)
		{
			TArray<FString> P;
			Line.ParseIntoArrayWS(P);
			if (P.Num() < 6)
			{
				continue;
			}
			FShot Shot;
			Shot.Name = P[0];
			Shot.Location = FVector(FCString::Atod(*P[1]), FCString::Atod(*P[2]), FCString::Atod(*P[3]));
			Shot.Rotation = FRotator(FCString::Atod(*P[4]), FCString::Atod(*P[5]), 0.0);
			GState->Shots.Add(Shot);
		}
		GState->NextTime = FPlatformTime::Seconds() + 5.0;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.0f);
	}

	static FAutoConsoleCommandWithWorldAndArgs Cmd(TEXT("BR.CaptureTour"), TEXT("BR.CaptureTour <shots.txt>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
}
