#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Actors/BR_Aeroplane.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Game/BR_Character.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "Async/Async.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/HUD.h"
#include "UObject/UObjectIterator.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Modules/ModuleManager.h"
#include "AudioMixerBlueprintLibrary.h"

/**
 * "BR.CaptureTimed <script.txt>" drives a standalone game session on a timeline (seconds since the command):
 *   shot <t> <name>                 screenshot with HUD
 *   cmd <t> <console command...>
 *   pcam <t> <dist> <yawOffset> <pitch> [zOffset]   orbit camera around the local pawn (yaw relative to pawn facing)
 *   nocam <t>                       restore the previous view target
 *   move <t> <forward> <right> [sprint 0/1]         continuous movement input relative to control yaw
 *   look <t> <yaw> <pitch>          set control rotation
 *   rec <t> <fps|0>                 start/stop saving every frame to <dir>/rec at a fixed timestep (plus <dir>/audio.wav when audio is on)
 *   rec <t> <fps> rt                real-time variant: every frame is saved with its time in <dir>/rec/times.txt, audio stays in sync
 *   end <t>
 */
namespace BRCaptureTimed
{
	struct FEvent
	{
		double Time = 0.0;
		TArray<FString> Args;
		FString Rest;
	};

	struct FState
	{
		TArray<FEvent> Events;
		FString Dir;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		TWeakObjectPtr<AActor> SavedViewTarget;
		double StartTime = 0.0;
		int32 Index = 0;
		bool bCam = false;
		float CamDist = 400.f, CamYaw = 0.f, CamPitch = -10.f, CamZ = 60.f;
		/** pcamto: the orbit eases from these values to the Cam* ones over BlendDur. */
		float FromDist = 400.f, FromYaw = 0.f, FromPitch = -10.f, FromZ = 60.f;
		double BlendStart = 0.0, BlendDur = 0.0;
		/** tcam: the camera stays where it was placed and turns to follow the pawn. */
		bool bTrack = false;
		FVector TrackLoc = FVector::ZeroVector;
		float Fov = 70.f;
		double Now = 0.0;
		FVector2D MoveAxis = FVector2D::ZeroVector;
		bool bSprint = false;
		/** Frame recording: the timeline advances by exactly 1/RecFps per frame instead of wall time. */
		double RecFps = 0.0;
		double RecStartT = 0.0;
		int32 RecFrame = 0;
		/** Wall-clock recording: the game runs in real time and each frame's capture time is logged for later resampling. */
		bool bRtRec = false;
		double RtStart = 0.0;
		TArray<double> RtTimes;
	};

	static TSharedPtr<FState> GState;

	/** JPEG frame recording: screenshots go through the viewport delegate and are compressed off-thread. */
	static TArray<FString> GPendingJpg;
	static std::atomic<int32> GJpgInFlight{0};
	static bool GJpgMode = false;
	static FDelegateHandle GShotHandle;

	static void OnScreenshotCaptured(int32 Width, int32 Height, const TArray<FColor>& Colors)
	{
		if (GPendingJpg.Num() == 0)
		{
			return;
		}
		const FString Path = GPendingJpg[0];
		GPendingJpg.RemoveAt(0);
		TArray<FColor> Copy = Colors;
		++GJpgInFlight;
		Async(EAsyncExecution::ThreadPool, [Path, Width, Height, Pixels = MoveTemp(Copy)]() mutable
		{
			IImageWrapperModule& Module = FModuleManager::GetModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
			TSharedPtr<IImageWrapper> Jpeg = Module.CreateImageWrapper(EImageFormat::JPEG);
			if (Jpeg.IsValid() && Jpeg->SetRaw(Pixels.GetData(), Pixels.Num() * sizeof(FColor), Width, Height, ERGBFormat::BGRA, 8))
			{
				const TArray64<uint8>& Data = Jpeg->GetCompressed(92);
				FFileHelper::SaveArrayToFile(Data, *Path);
			}
			--GJpgInFlight;
		});
	}

	static void RequestFrame(const FString& PathNoExt)
	{
		if (GJpgMode)
		{
			// Keep memory bounded when the encoder falls behind; the timeline is frame-locked anyway.
			while (GJpgInFlight.load() > 48)
			{
				FPlatformProcess::Sleep(0.002f);
			}
			GPendingJpg.Add(PathNoExt + TEXT(".jpg"));
			FScreenshotRequest::RequestScreenshot(PathNoExt + TEXT(".png"), true, false);
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(PathNoExt + TEXT(".png"), true, false);
		}
	}

	static void SetJpgMode(bool bOn)
	{
		GJpgMode = bOn;
		if (bOn && !GShotHandle.IsValid())
		{
			FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
			GShotHandle = UGameViewportClient::OnScreenshotCaptured().AddStatic(&OnScreenshotCaptured);
		}
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenshotDelegate")))
		{
			Var->Set(bOn ? 1 : 0);
		}
	}

	static APlayerController* GetPC(FState& S)
	{
		UWorld* World = S.World.Get();
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	static void UpdateCamera(FState& S)
	{
		APlayerController* PC = GetPC(S);
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!S.bCam || !PC || !Pawn)
		{
			return;
		}
		if (!S.Camera.IsValid())
		{
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACameraActor* Cam = S.World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, P);
			if (Cam)
			{
				Cam->GetCameraComponent()->SetFieldOfView(70.f);
				Cam->GetCameraComponent()->bConstrainAspectRatio = false;
			}
			S.Camera = Cam;
		}
		ACameraActor* Cam = S.Camera.Get();
		if (!Cam)
		{
			return;
		}
		Cam->GetCameraComponent()->SetFieldOfView(S.Fov);
		float A = 1.f;
		if (S.BlendDur > 0.0)
		{
			A = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(static_cast<float>((S.Now - S.BlendStart) / S.BlendDur), 0.f, 1.f), 2.f);
		}
		const float Dist = FMath::Lerp(S.FromDist, S.CamDist, A);
		const float Yaw = FMath::Lerp(S.FromYaw, S.CamYaw, A);
		const float Pitch = FMath::Lerp(S.FromPitch, S.CamPitch, A);
		const float Z = FMath::Lerp(S.FromZ, S.CamZ, A);
		// The camera is placed before the world moves the pawn this frame, so lead it by one step of its motion.
		AActor* Mover = Pawn;
		while (Mover->GetAttachParentActor())
		{
			Mover = Mover->GetAttachParentActor();
		}
		const FVector Lead = Mover->GetVelocity() * (S.World.IsValid() ? S.World->GetDeltaSeconds() : 0.f);
		const FVector Target = Pawn->GetActorLocation() + Lead + FVector(0.f, 0.f, Z);
		const FRotator Rot(Pitch, Pawn->GetActorRotation().Yaw + Yaw, 0.f);
		FVector Loc = Target - Rot.Vector() * Dist;
		if (S.bTrack)
		{
			Loc = S.TrackLoc;
			Cam->SetActorLocationAndRotation(Loc, (Target - Loc).Rotation());
		}
		else
		{
			Cam->SetActorLocationAndRotation(Loc, Rot);
		}
		if (PC->GetViewTarget() != Cam)
		{
			if (!S.SavedViewTarget.IsValid())
			{
				S.SavedViewTarget = PC->GetViewTarget();
			}
			PC->SetViewTarget(Cam);
		}
	}

	static void RunEvent(FState& S, const FEvent& E)
	{
		UWorld* World = S.World.Get();
		APlayerController* PC = GetPC(S);
		const FString& Kind = E.Args[0];
		if (Kind == TEXT("shot") && E.Args.Num() >= 3)
		{
			if (S.RecFps <= 0.0)
			{
				RequestFrame(FPaths::Combine(S.Dir, E.Args[2]));
			}
			UE_LOG(LogTemp, Display, TEXT("BR_TIMED shot %s"), *E.Args[2]);
		}
		else if (Kind == TEXT("cmd"))
		{
			if (PC)
			{
				PC->ConsoleCommand(E.Rest);
			}
			else if (GEngine && World)
			{
				GEngine->Exec(World, *E.Rest);
			}
			UE_LOG(LogTemp, Display, TEXT("BR_TIMED cmd %s"), *E.Rest);
		}
		else if ((Kind == TEXT("pcamto") || Kind == TEXT("tcam")) && E.Args.Num() >= 5)
		{
			S.FromDist = S.CamDist;
			S.FromYaw = S.CamYaw;
			S.FromPitch = S.CamPitch;
			S.FromZ = S.CamZ;
			S.CamDist = FCString::Atof(*E.Args[2]);
			S.CamYaw = FCString::Atof(*E.Args[3]);
			S.CamPitch = FCString::Atof(*E.Args[4]);
			S.CamZ = E.Args.Num() >= 6 ? FCString::Atof(*E.Args[5]) : 60.f;
			S.BlendStart = E.Time;
			S.BlendDur = E.Args.Num() >= 7 ? FCString::Atod(*E.Args[6]) : 0.0;
			S.bTrack = false;
			APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			if (Kind == TEXT("tcam") && Pawn)
			{
				// Placed once from the given orbit, then held still while the pawn moves past it.
				const FRotator Rot(S.CamPitch, Pawn->GetActorRotation().Yaw + S.CamYaw, 0.f);
				S.TrackLoc = Pawn->GetActorLocation() + FVector(0.f, 0.f, S.CamZ) - Rot.Vector() * S.CamDist;
				S.bTrack = true;
				S.BlendDur = 0.0;
			}
			S.bCam = true;
		}
		else if (Kind == TEXT("hud") && E.Args.Num() >= 3 && PC)
		{
			const bool bShow = FCString::Atoi(*E.Args[2]) != 0;
			if (PC->GetHUD())
			{
				PC->GetHUD()->bShowHUD = bShow;
			}
			for (TObjectIterator<UUserWidget> It; It; ++It)
			{
				if (It->GetWorld() == World && It->IsInViewport())
				{
					It->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
				}
			}
		}
		else if (Kind == TEXT("fov") && E.Args.Num() >= 3)
		{
			S.Fov = FCString::Atof(*E.Args[2]);
		}
		else if (Kind == TEXT("dilate") && E.Args.Num() >= 3 && World)
		{
			World->GetWorldSettings()->SetTimeDilation(FCString::Atof(*E.Args[2]));
		}
		else if (Kind == TEXT("pcam") && E.Args.Num() >= 5)
		{
			S.bCam = true;
			S.bTrack = false;
			S.BlendDur = 0.0;
			S.CamDist = FCString::Atof(*E.Args[2]);
			S.CamYaw = FCString::Atof(*E.Args[3]);
			S.CamPitch = FCString::Atof(*E.Args[4]);
			S.CamZ = E.Args.Num() >= 6 ? FCString::Atof(*E.Args[5]) : 60.f;
		}
		else if (Kind == TEXT("nocam"))
		{
			S.bCam = false;
			if (PC)
			{
				AActor* Back = S.SavedViewTarget.IsValid() ? S.SavedViewTarget.Get() : PC->GetPawn();
				PC->SetViewTarget(Back);
			}
			S.SavedViewTarget.Reset();
		}
		else if (Kind == TEXT("move") && E.Args.Num() >= 4)
		{
			S.MoveAxis = FVector2D(FCString::Atof(*E.Args[3]), FCString::Atof(*E.Args[2]));
			S.bSprint = E.Args.Num() >= 5 && FCString::Atoi(*E.Args[4]) != 0;
			if (ABR_Character* Ch = PC ? Cast<ABR_Character>(PC->GetPawn()) : nullptr)
			{
				Ch->DebugSetSprint(S.bSprint);
			}
		}
		else if ((Kind == TEXT("key") || Kind == TEXT("keyup")) && E.Args.Num() >= 3 && PC)
		{
			const bool bDown = Kind == TEXT("key");
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(*E.Args[2]), bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
		}
		else if (Kind == TEXT("look") && E.Args.Num() >= 4 && PC)
		{
			PC->SetControlRotation(FRotator(FCString::Atof(*E.Args[3]), FCString::Atof(*E.Args[2]), 0.f));
		}
		else if (Kind == TEXT("tpopen") && PC && PC->GetPawn() && World)
		{
			// Nearest flat landscape spot with nothing (walls, trees, props) within ~8 m.
			APawn* P = PC->GetPawn();
			const FVector Origin = P->GetActorLocation();
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BRTpOpen), false, P);
			const FCollisionObjectQueryParams Obj(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic));
			bool bDone = false;
			for (float R = 1500.f; R <= 30000.f && !bDone; R += 1500.f)
			{
				for (int32 i = 0; i < 24 && !bDone; ++i)
				{
					const FVector XY = Origin + FRotator(0.f, i * 15.f, 0.f).Vector() * R;
					FHitResult Hit;
					if (!World->LineTraceSingleByChannel(Hit, XY + FVector(0.f, 0.f, 30000.f), XY - FVector(0.f, 0.f, 30000.f), ECC_Visibility, Q)
						|| Hit.ImpactNormal.Z < 0.985f || Hit.ImpactPoint.Z < -5000.f
						|| !Hit.GetActor() || !Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape")))
					{
						continue;
					}
					if (World->OverlapAnyTestByObjectType(Hit.ImpactPoint + FVector(0.f, 0.f, 1000.f), FQuat::Identity, Obj, FCollisionShape::MakeSphere(800.f), Q))
					{
						continue;
					}
					P->TeleportTo(Hit.ImpactPoint + FVector(0.f, 0.f, 110.f), P->GetActorRotation());
					UE_LOG(LogTemp, Display, TEXT("BR_TIMED tpopen -> %s"), *Hit.ImpactPoint.ToString());
					bDone = true;
				}
			}
		}
		else if (Kind == TEXT("lookrel") && E.Args.Num() >= 4 && PC)
		{
			PC->SetControlRotation(FRotator(FCString::Atof(*E.Args[3]), PC->GetControlRotation().Yaw + FCString::Atof(*E.Args[2]), 0.f));
		}
		else if (Kind == TEXT("rec") && E.Args.Num() >= 3)
		{
			const double Fps = FCString::Atod(*E.Args[2]);
			if (Fps > 0.0 && E.Args.Num() >= 4 && E.Args[3] == TEXT("rt"))
			{
				S.bRtRec = true;
				S.RecFrame = 0;
				S.RtTimes.Reset();
				S.RtStart = FPlatformTime::Seconds();
				SetJpgMode(true);
				if (World && FApp::CanEverRenderAudio())
				{
					FApp::SetUnfocusedVolumeMultiplier(1.f);
					UAudioMixerBlueprintLibrary::StartRecordingOutput(World, 1200.f);
				}
			}
			else if (Fps <= 0.0 && S.bRtRec)
			{
				S.bRtRec = false;
				if (World && FApp::CanEverRenderAudio())
				{
					UAudioMixerBlueprintLibrary::StopRecordingOutput(World, EAudioRecordingExportType::WavFile, TEXT("audio"), S.Dir);
				}
				while (GJpgInFlight.load() > 0)
				{
					FPlatformProcess::Sleep(0.01f);
				}
				SetJpgMode(false);
				GPendingJpg.Reset();
				FString Times;
				for (int32 i = 0; i < S.RtTimes.Num(); ++i)
				{
					Times += FString::Printf(TEXT("%d %.5f\n"), i, S.RtTimes[i]);
				}
				FFileHelper::SaveStringToFile(Times, *FPaths::Combine(S.Dir, TEXT("rec"), TEXT("times.txt")));
			}
			else if (Fps > 0.0)
			{
				// Frame numbers carry on across rec stops, so several takes join into one cut sequence.
				S.RecStartT = E.Time - S.RecFrame / Fps;
				S.RecFps = Fps;
				SetJpgMode(E.Args.Num() < 4 || E.Args[3] != TEXT("png"));
				FApp::SetFixedDeltaTime(1.0 / Fps);
				FApp::SetUseFixedTimeStep(true);
				if (World && FApp::CanEverRenderAudio())
				{
					FApp::SetUnfocusedVolumeMultiplier(1.f);
					UAudioMixerBlueprintLibrary::StartRecordingOutput(World, 1200.f);
				}
			}
			else if (S.RecFps > 0.0)
			{
				S.StartTime = FPlatformTime::Seconds() - (S.RecStartT + S.RecFrame / S.RecFps);
				S.RecFps = 0.0;
				FApp::SetUseFixedTimeStep(false);
				if (World && FApp::CanEverRenderAudio())
				{
					UAudioMixerBlueprintLibrary::StopRecordingOutput(World, EAudioRecordingExportType::WavFile, TEXT("audio"), S.Dir);
				}
				while (GJpgInFlight.load() > 0)
				{
					FPlatformProcess::Sleep(0.01f);
				}
				SetJpgMode(false);
				GPendingJpg.Reset();
			}
		}
		else if (Kind == TEXT("end"))
		{
			while (GJpgInFlight.load() > 0)
			{
				FPlatformProcess::Sleep(0.01f);
			}
			FPlatformMisc::RequestExit(false, TEXT("BR.CaptureTimed"));
		}
	}

	static bool Tick(float)
	{
		if (!GState.IsValid())
		{
			return false;
		}
		FState& S = *GState;
		if (!S.World.IsValid())
		{
			GState.Reset();
			return false;
		}
		const double T = S.RecFps > 0.0 ? S.RecStartT + S.RecFrame / S.RecFps : FPlatformTime::Seconds() - S.StartTime;
		S.Now = T;
		if (S.RecFps > 0.0 || S.bRtRec)
		{
			if (S.bRtRec)
			{
				S.RtTimes.Add(FPlatformTime::Seconds() - S.RtStart);
			}
			RequestFrame(FPaths::Combine(S.Dir, TEXT("rec"), FString::Printf(TEXT("f_%05d"), S.RecFrame)));
			S.RecFrame++;
		}
		while (S.Index < S.Events.Num() && S.Events[S.Index].Time <= T)
		{
			RunEvent(S, S.Events[S.Index]);
			S.Index++;
		}
		if (APlayerController* PC = GetPC(S))
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				if (!S.MoveAxis.IsNearlyZero())
				{
					const FRotator Yaw(0.f, PC->GetControlRotation().Yaw, 0.f);
					Pawn->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), S.MoveAxis.Y);
					Pawn->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), S.MoveAxis.X);
				}
			}
		}
		UpdateCamera(S);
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
			UE_LOG(LogTemp, Error, TEXT("BR_TIMED cannot read %s"), *Args[0]);
			return;
		}
		GState = MakeShared<FState>();
		GState->Dir = FPaths::GetPath(Args[0]);
		GState->World = World;
		GState->StartTime = FPlatformTime::Seconds();
		for (const FString& Line : Lines)
		{
			TArray<FString> P;
			Line.ParseIntoArrayWS(P);
			if (P.Num() < 2 || P[0].StartsWith(TEXT("#")))
			{
				continue;
			}
			FEvent E;
			E.Time = FCString::Atod(*P[1]);
			E.Args = P;
			if (P[0] == TEXT("cmd"))
			{
				for (int32 i = 2; i < P.Num(); ++i)
				{
					E.Rest += (i > 2 ? TEXT(" ") : TEXT("")) + P[i];
				}
			}
			GState->Events.Add(E);
		}
		GState->Events.StableSort([](const FEvent& A, const FEvent& B) { return A.Time < B.Time; });
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.0f);
	}

	static APawn* LocalPawn(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? PC->GetPawn() : nullptr;
	}

	static void DebugJump(const TArray<FString>&, UWorld* World)
	{
		if (APawn* Pawn = LocalPawn(World))
		{
			if (ABR_Aeroplane* Plane = Cast<ABR_Aeroplane>(Pawn->GetAttachParentActor()))
			{
				Plane->RequestJump(Pawn);
			}
		}
	}

	static void DebugDeploy(const TArray<FString>&, UWorld* World)
	{
		if (APawn* Pawn = LocalPawn(World))
		{
			if (UBR_SkydiveComponent* Sky = Pawn->FindComponentByClass<UBR_SkydiveComponent>())
			{
				Sky->DeployParachute();
			}
		}
	}

	static void DebugAltitude(const TArray<FString>& Args, UWorld* World)
	{
		APawn* Pawn = LocalPawn(World);
		if (!Pawn || Args.Num() == 0)
		{
			return;
		}
		const FVector Loc = Pawn->GetActorLocation();
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BRDebugAlt), false, Pawn);
		if (World->LineTraceSingleByChannel(Hit, FVector(Loc.X, Loc.Y, 300000.0), FVector(Loc.X, Loc.Y, -300000.0), ECC_Visibility, Params))
		{
			Pawn->SetActorLocation(FVector(Loc.X, Loc.Y, Hit.ImpactPoint.Z + FCString::Atof(*Args[0]) * 100.0f), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs AltCmd(TEXT("BR.DebugAltitude"), TEXT("BR.DebugAltitude <meters> puts the local pawn that high above the ground"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebugAltitude));
	static FAutoConsoleCommandWithWorldAndArgs Cmd(TEXT("BR.CaptureTimed"), TEXT("BR.CaptureTimed <script.txt>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
	static FAutoConsoleCommandWithWorldAndArgs JumpCmd(TEXT("BR.DebugJump"), TEXT("Jump the local pawn out of the plane"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebugJump));
	static FAutoConsoleCommandWithWorldAndArgs DeployCmd(TEXT("BR.DebugDeploy"), TEXT("Open the local pawn's parachute"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebugDeploy));

	static void DebugCharJump(const TArray<FString>&, UWorld* World)
	{
		if (ACharacter* Char = Cast<ACharacter>(LocalPawn(World)))
		{
			Char->Jump();
			TWeakObjectPtr<ACharacter> Weak(Char);
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, [Weak]() { if (Weak.IsValid()) { Weak->StopJumping(); } }, 0.25f, false);
		}
	}

	static void DebugCrouch(const TArray<FString>& Args, UWorld* World)
	{
		if (ACharacter* Char = Cast<ACharacter>(LocalPawn(World)))
		{
			const bool bOn = Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0;
			if (bOn)
			{
				Char->Crouch();
			}
			else
			{
				Char->UnCrouch();
			}
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs CharJumpCmd(TEXT("BR.DebugCharJump"), TEXT("Make the local character jump"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebugCharJump));
	static FAutoConsoleCommandWithWorldAndArgs CrouchCmd(TEXT("BR.DebugCrouch"), TEXT("BR.DebugCrouch 1|0"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DebugCrouch));

	/** Headless/editor-safe third-person smoke demo. No desktop input is needed. */
	static void DemoThirdPerson(const TArray<FString>&, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		TWeakObjectPtr<UWorld> WeakWorld(World);
		FTimerHandle StartHandle;
		World->GetTimerManager().SetTimer(StartHandle, [WeakWorld]()
		{
			UWorld* W = WeakWorld.Get();
			APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
			if (!W || !PC || !LocalPawn(W))
			{
				UE_LOG(LogTemp, Warning, TEXT("BR Demo: no local pawn available"));
				return;
			}
			UE_LOG(LogTemp, Display, TEXT("BR Demo: third-person gameplay smoke started"));
			PC->ConsoleCommand(TEXT("BR.GiveGun M416"), true);
			PC->ConsoleCommand(TEXT("BR.EquipSlot 0"), true);
			PC->ConsoleCommand(TEXT("BR.SpawnLoot 6 450"), true);
			PC->ConsoleCommand(TEXT("BR.SpawnItems 450"), true);
			// Level_Battle now uses the native BR_GameMode/BR_Character path, so
			// bot spawning is safe and exercises the same production pawn setup.
			PC->ConsoleCommand(TEXT("BR.SpawnBot 1 M416 900"), true);
			PC->ConsoleCommand(TEXT("BR.DebugJump"), true);

			FTimerHandle ActionHandle;
			TWeakObjectPtr<APlayerController> WeakPC(PC);
			W->GetTimerManager().SetTimer(ActionHandle, [WeakPC]()
			{
				if (APlayerController* ActionPC = WeakPC.Get())
				{
					ActionPC->ConsoleCommand(TEXT("BR.DebugAim 1"), true);
					ActionPC->ConsoleCommand(TEXT("BR.DebugTrigger 1"), true);
				}
			}, 1.0f, false);

			FTimerHandle ReleaseHandle;
			W->GetTimerManager().SetTimer(ReleaseHandle, [WeakPC]()
			{
				if (APlayerController* ActionPC = WeakPC.Get())
				{
					ActionPC->ConsoleCommand(TEXT("BR.DebugTrigger 0"), true);
					ActionPC->ConsoleCommand(TEXT("BR.DebugReload"), true);
					ActionPC->ConsoleCommand(TEXT("BR.DebugDeploy"), true);
					UE_LOG(LogTemp, Display, TEXT("BR Demo: fire/reload/deploy actions requested"));
				}
			}, 2.2f, false);
		}, 4.0f, false);
	}

	static FAutoConsoleCommandWithWorldAndArgs DemoCmd(TEXT("BR.DemoThirdPerson"), TEXT("Run the headless third-person gameplay smoke demo"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DemoThirdPerson));
}
