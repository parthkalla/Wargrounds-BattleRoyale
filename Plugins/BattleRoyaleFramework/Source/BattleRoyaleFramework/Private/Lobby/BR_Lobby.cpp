#include "Lobby/BR_Lobby.h"
#include "SBR_LobbyMenu.h"

#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Skins.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/SkyAtmosphereComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogBRLobbyScene, Log, All);

namespace BRLobbyScene
{
	const TCHAR* Mannequin = TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin");
	const TCHAR* Idle = TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop.M_Neutral_Stand_Idle_Loop");
	const TCHAR* Hangar = TEXT("/Game/MediterraneanIsland/Blueprints/BP_Hangar.BP_Hangar_C");
	const TCHAR* PlaneMesh = TEXT("/Game/VigilanteContent/Vehicles/East_AirTanker_IL78/SK_East_AirTanker_IL78.SK_East_AirTanker_IL78");
	const TCHAR* PlaneAnim = TEXT("/Game/VigilanteContent/Vehicles/East_AirTanker_IL78/ABP_East_AirTanker_IL78.ABP_East_AirTanker_IL78_C");
	const TCHAR* Floor = TEXT("/Game/BR_Buildings/Materials/MI_BR_Asphalt.MI_BR_Asphalt");

	/** Teammates wear these, skipping whatever the player has on. */
	const int32 MateSkins[] = { 5, 6, 3, 2, 4, 1 };
}

// Separators may be spaces or ':' so the values can be passed with -dpcvars.
static TAutoConsoleVariable<FString> CVarBRLobbyHangar(TEXT("BR.LobbyHangar"), TEXT("-3800 -3400 0 90"), TEXT("Lobby hangar X Y Z Yaw (applied at map start)"));
static TAutoConsoleVariable<FString> CVarBRLobbyPlane(TEXT("BR.LobbyPlane"), TEXT("-6500 1800 0 -150"), TEXT("Lobby plane X Y Z Yaw (applied at map start)"));
static TAutoConsoleVariable<FString> CVarBRLobbySun(TEXT("BR.LobbySun"), TEXT("-18 215 8"), TEXT("Lobby sun pitch yaw intensity (applied at map start)"));

static FAutoConsoleCommandWithWorldAndArgs CmdBRLobbyTab(TEXT("BR.LobbyTab"), TEXT("Lobby menu: switch to tab 0 play, 1 character, 2 settings."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (ABR_LobbyHUD* HUD = PC ? Cast<ABR_LobbyHUD>(PC->GetHUD()) : nullptr)
		{
			HUD->SetTab(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs CmdBRLobbyPanel(TEXT("BR.LobbyPanel"), TEXT("Lobby menu: 0 close panels, 1 mode select, 2 friends, 3 chat."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (ABR_LobbyHUD* HUD = PC ? Cast<ABR_LobbyHUD>(PC->GetHUD()) : nullptr)
		{
			const int32 Which = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
			HUD->OpenModeSelect(Which == 1);
			HUD->OpenFriends(Which == 2);
			HUD->OpenChat(Which == 3);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs CmdBRLobbySkin(TEXT("BR.LobbySkin"), TEXT("Lobby: step the player skin by +1 / -1."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		BRSkins::SetPlayerSkin(BRSkins::GetPlayerSkin() + (Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1));
		for (TActorIterator<ABR_LobbyScene> It(World); It; ++It)
		{
			It->SetPlayerSkin(BRSkins::GetPlayerSkin());
		}
	}));

static FVector4 ParseVec4(const FString& S)
{
	TArray<FString> P;
	S.Replace(TEXT(":"), TEXT(" ")).ParseIntoArrayWS(P);
	FVector4 V(0, 0, 0, 0);
	for (int32 i = 0; i < FMath::Min(4, P.Num()); ++i)
	{
		V[i] = FCString::Atod(*P[i]);
	}
	return V;
}

// ---------------------------------------------------------------------------------------------------------------------

ABR_LobbyGameMode::ABR_LobbyGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = ABR_LobbyHUD::StaticClass();
	PlayerControllerClass = ABR_LobbyPlayerController::StaticClass();
	bStartPlayersAsSpectators = false;
}

void ABR_LobbyGameMode::StartPlay()
{
	BRSkins::LoadSavedPlayerSkin();
	if (!TActorIterator<ABR_LobbyScene>(GetWorld()))
	{
		GetWorld()->SpawnActor<ABR_LobbyScene>(FVector::ZeroVector, FRotator::ZeroRotator);
	}
	Super::StartPlay();
}

void ABR_LobbyGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// No pawn in the lobby: the player looks through the scene camera.
	if (!NewPlayer)
	{
		return;
	}
	for (TActorIterator<ABR_LobbyScene> It(GetWorld()); It; ++It)
	{
		if (It->Camera)
		{
			NewPlayer->SetViewTarget(It->Camera);
		}
	}
}

void ABR_LobbyPlayerController::Server_SendChat_Implementation(const FString& Message)
{
	const FString Clean = Message.Left(120).TrimStartAndEnd();
	if (Clean.IsEmpty())
	{
		return;
	}
	const FString From = PlayerState ? PlayerState->GetPlayerName().ToUpper() : FString(TEXT("PLAYER"));
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ABR_LobbyPlayerController* PC = Cast<ABR_LobbyPlayerController>(It->Get()))
		{
			PC->Client_ReceiveChat(From, Clean);
		}
	}
}

void ABR_LobbyPlayerController::Client_ReceiveChat_Implementation(const FString& From, const FString& Message)
{
	ChatLog.Add(FString::Printf(TEXT("%s: %s"), *From, *Message));
}

// ---------------------------------------------------------------------------------------------------------------------

ABR_LobbyScene::ABR_LobbyScene()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABR_LobbyScene::BeginPlay()
{
	Super::BeginPlay();
	IdleAnim = LoadObject<UAnimSequenceBase>(nullptr, BRLobbyScene::Idle);
	BuildEnvironment();
	Slots.SetNum(MaxSlots);
	for (int32 i = 0; i < MaxSlots; ++i)
	{
		BuildSlot(i);
	}
	SetPlayerSkin(BRSkins::GetPlayerSkin());

	FActorSpawnParameters Params;
	Params.Owner = this;
	Camera = GetWorld()->SpawnActor<ACameraActor>(FVector(600.f, 0.f, 150.f), FRotator::ZeroRotator, Params);
	if (Camera)
	{
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		Camera->GetCameraComponent()->SetFieldOfView(CamFov);
		Camera->GetCameraComponent()->PostProcessSettings.bOverride_MotionBlurAmount = true;
		Camera->GetCameraComponent()->PostProcessSettings.MotionBlurAmount = 0.f;
		Camera->GetCameraComponent()->PostProcessSettings.bOverride_VignetteIntensity = true;
		Camera->GetCameraComponent()->PostProcessSettings.VignetteIntensity = 0.55f;
		Camera->GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
		Camera->GetCameraComponent()->PostProcessSettings.DepthOfFieldFocalDistance = 600.f;
		Camera->GetCameraComponent()->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
		Camera->GetCameraComponent()->PostProcessSettings.DepthOfFieldFstop = 2.8f;
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			PC->SetViewTarget(Camera);
		}
	}
}

void ABR_LobbyScene::BuildEnvironment()
{
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Tarmac: 10 m tiles so any material tiles at a sensible scale.
	if (UStaticMesh* PlaneMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
	{
		UInstancedStaticMeshComponent* Floor = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Floor"));
		Floor->SetStaticMesh(PlaneMeshAsset);
		Floor->SetupAttachment(RootComponent);
		Floor->SetMobility(EComponentMobility::Static);
		if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, BRLobbyScene::Floor))
		{
			Floor->SetMaterial(0, Mat);
		}
		Floor->RegisterComponent();
		for (int32 X = -24; X < 8; ++X)
		{
			for (int32 Y = -16; Y < 16; ++Y)
			{
				Floor->AddInstance(FTransform(FRotator(0.0, 90.0 * ((X * 7 + Y * 13) & 3), 0.0), FVector(X * 1000.0 + 500.0, Y * 1000.0 + 500.0, 0.0), FVector(10.0)));
			}
		}
	}

	auto ReadPose = [](const TAutoConsoleVariable<FString>& Var)
	{
		const FVector4 V = ParseVec4(Var.GetValueOnGameThread());
		return FTransform(FRotator(0.0, V.W, 0.0), FVector(V.X, V.Y, V.Z));
	};

	if (UClass* HangarClass = LoadClass<AActor>(nullptr, BRLobbyScene::Hangar))
	{
		if (AActor* Hangar = World->SpawnActor<AActor>(HangarClass, ReadPose(CVarBRLobbyHangar), Params))
		{
			FVector Origin, Extent;
			Hangar->GetActorBounds(false, Origin, Extent);
			UE_LOG(LogBRLobbyScene, Display, TEXT("BR lobby: hangar bounds origin %s extent %s"), *Origin.ToString(), *Extent.ToString());
		}
	}

	if (USkeletalMesh* PlaneAsset = LoadObject<USkeletalMesh>(nullptr, BRLobbyScene::PlaneMesh))
	{
		Plane = NewObject<USkeletalMeshComponent>(this, TEXT("Plane"));
		Plane->SetSkeletalMesh(PlaneAsset);
		Plane->SetupAttachment(RootComponent);
		if (UClass* Anim = LoadClass<UAnimInstance>(nullptr, BRLobbyScene::PlaneAnim))
		{
			Plane->SetAnimInstanceClass(Anim);
		}
		Plane->SetWorldTransform(ReadPose(CVarBRLobbyPlane));
		Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plane->RegisterComponent();
		UE_LOG(LogBRLobbyScene, Display, TEXT("BR lobby: plane bounds origin %s extent %s"), *Plane->Bounds.Origin.ToString(), *Plane->Bounds.BoxExtent.ToString());
	}

	const FVector4 SunV = ParseVec4(CVarBRLobbySun.GetValueOnGameThread());
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 1000), FRotator(SunV.X, SunV.Y, 0.0), Params))
	{
		UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensity(static_cast<float>(SunV.Z));
		L->SetLightColor(FLinearColor(1.f, 0.86f, 0.70f));
		L->SetAtmosphereSunLight(true);
		L->SetDynamicShadowDistanceMovableLight(8000.f);
		L->SetCastShadows(true);
	}
	if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0, 0, 500), FRotator::ZeroRotator, Params))
	{
		USkyLightComponent* L = Sky->GetLightComponent();
		L->SetMobility(EComponentMobility::Movable);
		L->bRealTimeCapture = true;
		L->SetIntensity(1.2f);
		L->RecaptureSky();
	}
	USkyAtmosphereComponent* Atmos = NewObject<USkyAtmosphereComponent>(this, TEXT("Atmosphere"));
	Atmos->SetupAttachment(RootComponent);
	Atmos->RegisterComponent();
	UVolumetricCloudComponent* Clouds = NewObject<UVolumetricCloudComponent>(this, TEXT("Clouds"));
	Clouds->SetupAttachment(RootComponent);
	Clouds->RegisterComponent();
	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0, 0, 0), FRotator::ZeroRotator, Params))
	{
		UExponentialHeightFogComponent* F = Fog->GetComponent();
		F->SetFogDensity(0.012f);
		F->SetFogHeightFalloff(0.25f);
		F->SetFogInscatteringColor(FLinearColor(0.45f, 0.52f, 0.62f));
		F->SetStartDistance(2500.f);
	}

	// Soft key light on the squad so faces read against the hangar.
	USpotLightComponent* Key = NewObject<USpotLightComponent>(this, TEXT("KeyLight"));
	Key->SetupAttachment(RootComponent);
	Key->SetMobility(EComponentMobility::Movable);
	Key->SetRelativeLocationAndRotation(FVector(450.f, 250.f, 420.f), (FVector(0.f, 0.f, 100.f) - FVector(450.f, 250.f, 420.f)).Rotation());
	Key->SetIntensityUnits(ELightUnits::Candelas);
	Key->SetIntensity(60.f);
	Key->SetAttenuationRadius(1500.f);
	Key->SetOuterConeAngle(45.f);
	Key->SetLightColor(FLinearColor(1.f, 0.93f, 0.85f));
	Key->SetCastShadows(false);
	Key->RegisterComponent();
	USpotLightComponent* Rim = NewObject<USpotLightComponent>(this, TEXT("RimLight"));
	Rim->SetupAttachment(RootComponent);
	Rim->SetMobility(EComponentMobility::Movable);
	Rim->SetRelativeLocationAndRotation(FVector(-450.f, -200.f, 380.f), (FVector(0.f, 0.f, 120.f) - FVector(-450.f, -200.f, 380.f)).Rotation());
	Rim->SetIntensityUnits(ELightUnits::Candelas);
	Rim->SetIntensity(90.f);
	Rim->SetAttenuationRadius(1500.f);
	Rim->SetOuterConeAngle(50.f);
	Rim->SetLightColor(FLinearColor(0.55f, 0.72f, 1.f));
	Rim->SetCastShadows(false);
	Rim->RegisterComponent();
}

FVector ABR_LobbyScene::SlotLocation(int32 Slot) const
{
	// Player in front, teammates fanned out behind.
	static const FVector Offsets[MaxSlots] = {
		FVector(0.f, 0.f, 0.f), FVector(-70.f, -120.f, 0.f), FVector(-70.f, 120.f, 0.f), FVector(-140.f, -235.f, 0.f), FVector(-140.f, 235.f, 0.f)
	};
	return Offsets[FMath::Clamp(Slot, 0, MaxSlots - 1)];
}

void ABR_LobbyScene::BuildSlot(int32 Slot)
{
	FBR_LobbySlot& S = Slots[Slot];
	S.Body = NewObject<USkeletalMeshComponent>(this, *FString::Printf(TEXT("Body%d"), Slot));
	S.Body->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, BRLobbyScene::Mannequin));
	S.Body->SetupAttachment(RootComponent);
	// Mannequin meshes face +Y; turn them to face the camera (+X), teammates angled slightly inwards.
	const float Yaw = Slot == 0 ? 0.f : (Slot % 2 == 1 ? 8.f : -8.f);
	S.Body->SetRelativeLocationAndRotation(SlotLocation(Slot), FRotator(0.f, -90.f + Yaw, 0.f));
	S.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S.Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	S.Body->RegisterComponent();
	if (IdleAnim)
	{
		S.Body->PlayAnimation(IdleAnim, true);
		S.Body->SetPosition(Slot * 1.37f, false);
	}
	S.Show = Slot < SquadSize ? 1.f : 0.f;
	S.Body->SetVisibility(IsSlotShown(Slot), true);
}

void ABR_LobbyScene::ApplySkin(int32 Slot, int32 SkinIndex)
{
	FBR_LobbySlot& S = Slots[Slot];
	if (!S.Body || S.SkinIndex == SkinIndex)
	{
		return;
	}
	S.SkinIndex = SkinIndex;
	BRSkins::Apply(this, S.Body, SkinIndex, S.Skin, S.Extra);
	S.Body->SetVisibility(IsSlotShown(Slot), true);
}

void ABR_LobbyScene::SetPlayerSkin(int32 Index)
{
	if (Slots.Num() != MaxSlots)
	{
		return;
	}
	ApplySkin(0, Index);
	int32 Next = 0;
	for (int32 Slot = 1; Slot < MaxSlots; ++Slot)
	{
		while (BRLobbyScene::MateSkins[Next % UE_ARRAY_COUNT(BRLobbyScene::MateSkins)] == Index)
		{
			++Next;
		}
		ApplySkin(Slot, BRLobbyScene::MateSkins[Next % UE_ARRAY_COUNT(BRLobbyScene::MateSkins)]);
		++Next;
	}
}

void ABR_LobbyScene::SetSquadSize(int32 Count)
{
	SquadSize = FMath::Clamp(Count, 1, MaxSlots);
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (Slots[i].Body)
		{
			Slots[i].Body->SetVisibility(IsSlotShown(i), true);
		}
	}
}

void ABR_LobbyScene::SetFilledMask(uint32 Mask)
{
	if (FilledMask != Mask)
	{
		FilledMask = Mask;
		SetSquadSize(SquadSize);
	}
}

void ABR_LobbyScene::SetView(int32 InView)
{
	View = InView;
}

bool ABR_LobbyScene::GetSlotHead(int32 Slot, FVector& Out) const
{
	if (!Slots.IsValidIndex(Slot) || Slot >= SquadSize || !Slots[Slot].Body)
	{
		return false;
	}
	Out = Slots[Slot].Body->GetComponentLocation() + FVector(0.f, 0.f, 180.f);
	return true;
}

void ABR_LobbyScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	if (!Camera)
	{
		return;
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->GetViewTarget() != Camera)
		{
			PC->SetViewTarget(Camera);
		}
	}
	FVector WantLoc, WantTarget;
	float WantFov;
	if (View == 1)
	{
		WantLoc = FVector(285.f, 40.f, 135.f);
		WantTarget = FVector(0.f, 40.f, 108.f);
		WantFov = 42.f;
	}
	else
	{
		const float Spread = SquadSize <= 1 ? 0.f : (SquadSize <= 3 ? 0.5f : 1.f);
		WantLoc = FVector(FMath::Lerp(470.f, 690.f, Spread), 0.f, FMath::Lerp(150.f, 175.f, Spread));
		WantTarget = FVector(-40.f * Spread, 0.f, FMath::Lerp(135.f, 140.f, Spread));
		WantFov = 52.f;
	}
	// Slow handheld drift keeps the scene alive.
	WantLoc += FVector(0.f, FMath::Sin(Clock * 0.21f) * 18.f, FMath::Sin(Clock * 0.33f) * 5.f);
	if (!bCamInit)
	{
		CamLoc = WantLoc;
		CamTarget = WantTarget;
		CamFov = WantFov;
		bCamInit = true;
	}
	CamLoc = FMath::VInterpTo(CamLoc, WantLoc, DeltaSeconds, 2.2f);
	CamTarget = FMath::VInterpTo(CamTarget, WantTarget, DeltaSeconds, 2.2f);
	CamFov = FMath::FInterpTo(CamFov, WantFov, DeltaSeconds, 2.2f);
	Camera->SetActorLocationAndRotation(CamLoc, (CamTarget - CamLoc).Rotation());
	UCameraComponent* Cam = Camera->GetCameraComponent();
	Cam->SetFieldOfView(CamFov);
	Cam->PostProcessSettings.DepthOfFieldFocalDistance = static_cast<float>((CamLoc - CamTarget).Size());
}

// ---------------------------------------------------------------------------------------------------------------------

ABR_LobbyScene* ABR_LobbyHUD::GetScene() const
{
	if (!Scene.IsValid())
	{
		for (TActorIterator<ABR_LobbyScene> It(GetWorld()); It; ++It)
		{
			Scene = *It;
			break;
		}
	}
	return Scene.Get();
}

void ABR_LobbyHUD::SetTab(int32 Index)
{
	if (Menu.IsValid())
	{
		StaticCastSharedPtr<SBR_LobbyMenu>(Menu)->SetTab(FMath::Clamp(Index, 0, 2));
	}
}

void ABR_LobbyHUD::OpenModeSelect(bool bOpen)
{
	if (Menu.IsValid())
	{
		StaticCastSharedPtr<SBR_LobbyMenu>(Menu)->OpenModeSelect(bOpen);
	}
}

void ABR_LobbyHUD::OpenChat(bool bOpen)
{
	if (Menu.IsValid())
	{
		StaticCastSharedPtr<SBR_LobbyMenu>(Menu)->OpenChat(bOpen);
	}
}

void ABR_LobbyHUD::OpenFriends(bool bOpen)
{
	if (Menu.IsValid())
	{
		StaticCastSharedPtr<SBR_LobbyMenu>(Menu)->OpenFriends(bOpen);
	}
}

void ABR_LobbyHUD::BeginPlay()
{
	Super::BeginPlay();
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	if (ABR_LobbyScene* S = GetScene())
	{
		if (S->Camera)
		{
			PC->SetViewTarget(S->Camera);
		}
	}
	Menu = SNew(SBR_LobbyMenu).Owner(this);
	GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Menu);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->SetShowMouseCursor(true);
}

void ABR_LobbyHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Menu.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
	}
	Menu.Reset();
	Super::EndPlay(Reason);
}

void ABR_LobbyHUD::DrawHUD()
{
	Super::DrawHUD();
}
