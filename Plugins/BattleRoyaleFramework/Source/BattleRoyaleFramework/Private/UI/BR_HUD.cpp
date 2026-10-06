#include "UI/BR_HUD.h"
#include "Actors/BR_Aeroplane.h"
#include "Actors/BR_IntroCinematic.h"
#include "CanvasItem.h"
#include "Components/InputComponent.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SpectatorComponent.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Game/BR_PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/World/BR_ZoneManagerComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Game/BR_Character.h"
#include "Game/BR_GameState.h"
#include "Game/BR_Performance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Camera/PlayerCameraManager.h"
#include "Vehicles/BR_Aircraft.h"
#include "Vehicles/BR_Car.h"
#include "Weapons/BR_ArsenalComponent.h"
#include "Weapons/BR_GunTypes.h"
#include "Weapons/BR_WeaponPickup.h"

ABR_HUD::ABR_HUD()
{
	PrimaryActorTick.bCanEverTick = true;
	IntroCinematicClass = ABR_IntroCinematic::StaticClass();
	MapTexture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/BR_UI/T_BR_Map.T_BR_Map")));

	auto AddArea = [this](const TCHAR* Name, double X, double Y, bool bMajor)
	{
		FBR_MapArea& Area = MapAreas.AddDefaulted_GetRef();
		Area.Name = Name;
		Area.Location = FVector2D(X, Y);
		Area.bMajor = bMajor;
	};
	AddArea(TEXT("IRON HARBOR"), -194000.0, -66000.0, true);
	AddArea(TEXT("FORT VANGUARD"), 101000.0, 128000.0, true);
	AddArea(TEXT("PINEWOOD VILLAGE"), -121000.0, 9000.0, true);
	AddArea(TEXT("FISHER'S COVE"), -121600.0, 42400.0, true);
	AddArea(TEXT("CENTRAL CITY"), -7300.0, 8900.0, true);
	AddArea(TEXT("GOLDEN FIELDS"), -38900.0, 51600.0, true);
	AddArea(TEXT("TRIBAL RUINS"), -107600.0, 81300.0, true);
	AddArea(TEXT("CRATER LAKE"), -29000.0, -41600.0, true);
	AddArea(TEXT("RADAR STATION"), -12900.0, -162000.0, true);
	AddArea(TEXT("SUNSET RESORT"), 89600.0, -84900.0, true);
	AddArea(TEXT("STONE DAM"), 32200.0, 3800.0, true);
	AddArea(TEXT("ECHO CAVES"), 31800.0, -133300.0, true);
	AddArea(TEXT("GHOST TOWN"), -92000.0, -99800.0, true);
	AddArea(TEXT("Willow Farm"), -116200.0, 63600.0, false);
	AddArea(TEXT("Oak Hollow"), -60800.0, 78700.0, false);
	AddArea(TEXT("Cliffside"), -600.0, -130800.0, false);
	AddArea(TEXT("Mill Creek"), -20700.0, -16100.0, false);
	AddArea(TEXT("Hilltop"), -1400.0, 41300.0, false);
	AddArea(TEXT("East Point"), 47700.0, 41200.0, false);
}

void ABR_HUD::DrawAreaLabels(const FVector2D& UV0, float SpanUV, float X0, float Y0, float Size, float Scale)
{
	for (const FBR_MapArea& Area : MapAreas)
	{
		const FVector2D UV = WorldToMapUV(FVector(Area.Location, 0.0));
		const FVector2D P(X0 + (UV.X - UV0.X) / SpanUV * Size, Y0 + (UV.Y - UV0.Y) / SpanUV * Size);
		const float TextScale = Scale * (Area.bMajor ? 1.0f : 0.8f);
		const FVector2D Extent = MeasureText(Area.Name, TextScale);
		if (P.X < X0 - Extent.X * 0.5f || P.X > X0 + Size + Extent.X * 0.5f || P.Y < Y0 || P.Y > Y0 + Size)
		{
			continue;
		}
		const float TX = FMath::Clamp(P.X - Extent.X * 0.5f, X0 + 4.f, X0 + Size - Extent.X - 4.f);
		const float TY = FMath::Clamp(P.Y - Extent.Y * 0.5f, Y0 + 2.f, Y0 + Size - Extent.Y - 2.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, Area.bMajor ? 0.38f : 0.25f), TX - 5.f, TY - 1.f, Extent.X + 10.f, Extent.Y + 2.f);
		DrawTextAt(Area.Name, TX, TY, TextScale, Area.bMajor ? FLinearColor::White : FLinearColor(1.f, 1.f, 1.f, 0.8f));
	}
}

void ABR_HUD::DrawWeaponHud(const APawn* Pawn)
{
	const UBR_ArsenalComponent* Arsenal = Pawn ? Pawn->FindComponentByClass<UBR_ArsenalComponent>() : nullptr;
	if (!Arsenal || !Canvas)
	{
		return;
	}
	const FLinearColor White = FLinearColor::White;
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const float CX = FMath::RoundToFloat(Canvas->ClipX * 0.5f);
	const float CY = FMath::RoundToFloat(Canvas->ClipY * 0.5f);

	if (const ABR_WeaponPickup* Pickup = (bSpectatorView || IsItemFocusPreferred(Pawn)) ? nullptr : Arsenal->GetFocusedPickup())
	{
		if (const FBR_GunSpec* Spec = BRGuns::Get(Pickup->GetGunIndex()))
		{
			const FString Prompt = FString::Printf(TEXT("[F]  PICK UP  %s"), *Spec->DisplayName);
			const FString Sub = FString::Printf(TEXT("%s   |   %d + %d rounds"), BRGuns::ClassLabel(Spec->Class), Pickup->GetMag(), Pickup->GetReserve());
			const float W = FMath::Max(MeasureText(Prompt, 1.4f).X, MeasureText(Sub, 1.f).X) + 40.f;
			const float Y = FMath::RoundToFloat(Canvas->ClipY * 0.62f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), CX - W * 0.5f, Y - 8.f, W, 70.f);
			DrawRect(Yellow, CX - W * 0.5f, Y - 8.f, 4.f, 70.f);
			DrawCenteredText(Prompt, Y, 1.4f, Yellow);
			DrawCenteredText(Sub, Y + 34.f, 1.f, White);
		}
	}

	const bool bArmed = Arsenal->IsArmed();
	const FBR_GunSpec* Active = Arsenal->GetActiveSpec();

	// Slot row, bottom centre above the health bar (PUBG layout).
	const float SlotW = 170.f;
	const float SlotH = 46.f;
	const float RowW = SlotW * UBR_ArsenalComponent::NumSlots + 8.f * (UBR_ArsenalComponent::NumSlots - 1);
	const float SY = Canvas->ClipY - 132.f;
	float SX = CX - RowW * 0.5f;
	for (int32 i = 0; i < UBR_ArsenalComponent::NumSlots; ++i, SX += SlotW + 8.f)
	{
		const FBR_GunSlot& Slot = Arsenal->GetSlot(i);
		const FBR_GunSpec* Spec = BRGuns::Get(Slot.Gun);
		const bool bActive = bArmed && Arsenal->GetActiveSlot() == i;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, bActive ? 0.6f : 0.35f), SX, SY, SlotW, SlotH);
		if (bActive)
		{
			DrawRect(Yellow, SX, SY, 4.f, SlotH);
		}
		DrawTextAt(FString::FromInt(i + 1), SX + 12.f, SY + 13.f, 1.f, FLinearColor(1.f, 1.f, 1.f, 0.6f));
		if (Spec)
		{
			DrawTextAt(Spec->DisplayName, SX + 32.f, SY + 4.f, 1.f, bActive ? Yellow : White);
			DrawTextAt(FString::Printf(TEXT("%d / %d"), Slot.Mag, Slot.Reserve), SX + 32.f, SY + 26.f, 0.8f, FLinearColor(1.f, 1.f, 1.f, 0.75f));
		}
		else
		{
			DrawTextAt(i == UBR_ArsenalComponent::PistolSlot ? TEXT("PISTOL") : TEXT("EMPTY"), SX + 36.f, SY + 15.f, 0.9f, FLinearColor(1.f, 1.f, 1.f, 0.35f));
		}
	}

	if (!bArmed || !Active || !Arsenal->CanUseWeapon())
	{
		return;
	}

	// Ammo counter above the slots.
	const FBR_GunSlot& Cur = Arsenal->GetSlot(Arsenal->GetActiveSlot());
	const FString Ammo = FString::FromInt(Cur.Mag);
	const float AmmoScale = 2.6f;
	const float AmmoY = SY - 62.f;
	const FVector2D AmmoSize = MeasureText(Ammo, AmmoScale);
	const float AmmoX = CX - AmmoSize.X - 6.f;
	const bool bLow = Cur.Mag <= FMath::Max(1, Active->MagSize / 4);
	DrawTextAt(Ammo, AmmoX, AmmoY, AmmoScale, bLow ? FLinearColor(1.f, 0.35f, 0.3f) : White);
	DrawTextAt(FString::Printf(TEXT("/ %d"), Cur.Reserve), AmmoX + AmmoSize.X + 10.f, AmmoY + AmmoSize.Y * 0.4f, 1.3f, FLinearColor(1.f, 1.f, 1.f, 0.7f));
	DrawTextAt(Active->bAutomatic ? TEXT("AUTO") : (Active->bBoltAction ? TEXT("BOLT") : TEXT("SINGLE")), CX + 96.f, AmmoY + AmmoSize.Y * 0.45f, 0.8f, Yellow);
	if (!bSpectatorView)
	{
		DrawTextAt(Arsenal->UsesIronSights() ? TEXT("[V] IRON SIGHT") : TEXT("[V] SHOULDER"), CX - RowW * 0.5f, AmmoY + AmmoSize.Y * 0.45f, 0.75f, FLinearColor(1.f, 1.f, 1.f, 0.6f));
	}

	// Crosshair: four ticks pushed out by the current spread.
	const float Fov = PlayerOwner && PlayerOwner->PlayerCameraManager ? PlayerOwner->PlayerCameraManager->GetFOVAngle() : 90.f;
	const float PxPerDeg = Canvas->ClipX * 0.5f / FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f));
	const float Gap = FMath::Clamp(FMath::Tan(FMath::DegreesToRadians(Arsenal->GetSpreadDegrees())) * PxPerDeg, 3.f, 120.f);
	const float Len = 9.f;
	const FLinearColor Cross(1.f, 1.f, 1.f, 0.9f);
	const FLinearColor Shade(0.f, 0.f, 0.f, 0.5f);
	auto DrawTick = [&](float X, float Y, float W, float H)
	{
		DrawRect(Shade, X - 1.f, Y - 1.f, W + 2.f, H + 2.f);
		DrawRect(Cross, X, Y, W, H);
	};
	const bool bIronView = Arsenal->GetIronAlpha() > 0.6f;
	if (!bIronView && !(Arsenal->IsAiming() && Active->Class == EBR_GunClass::Sniper && Arsenal->GetAdsAlpha() > 0.9f))
	{
		DrawTick(CX - 1.f, CY - Gap - Len, 2.f, Len);
		DrawTick(CX - 1.f, CY + Gap, 2.f, Len);
		DrawTick(CX - Gap - Len, CY - 1.f, Len, 2.f);
		DrawTick(CX + Gap, CY - 1.f, Len, 2.f);
	}
	if (!bIronView)
	{
		DrawRect(Cross, CX - 1.f, CY - 1.f, 2.f, 2.f);
	}
	const int32 Reticle = bIronView ? Arsenal->GetOpticReticle() : 0;
	if (Reticle == 1)
	{
		// Holographic: the sight mesh draws its own ring; keep a small dot at the exact aim point.
		const FLinearColor Red(1.f, 0.12f, 0.08f, 0.95f);
		DrawRect(Red, CX - 2.f, CY - 2.f, 4.f, 4.f);
	}
	else if (Reticle == 2 && Arsenal->GetIronAlpha() > 0.85f)
	{
		// Magnified scope: black outside the lens, thin crosshair and a red chevron.
		const FLinearColor Black(0.f, 0.f, 0.f, 1.f);
		const float R = Canvas->ClipY * 0.44f;
		const float Step = 3.f;
		for (float Y = 0.f; Y < Canvas->ClipY; Y += Step)
		{
			const float DY = Y + Step * 0.5f - CY;
			const float Half = FMath::Abs(DY) < R ? FMath::Sqrt(R * R - DY * DY) : 0.f;
			DrawRect(Black, 0.f, Y, CX - Half, Step);
			DrawRect(Black, CX + Half, Y, Canvas->ClipX - CX - Half, Step);
		}
		const FLinearColor Line(0.f, 0.f, 0.f, 0.85f);
		DrawRect(Line, CX - R, CY - 1.f, R - 30.f, 2.f);
		DrawRect(Line, CX + 30.f, CY - 1.f, R - 30.f, 2.f);
		DrawRect(Line, CX - 1.f, CY + 30.f, 2.f, R - 30.f);
		const FLinearColor Red(1.f, 0.2f, 0.1f, 1.f);
		for (int32 i = 0; i < 12; ++i)
		{
			DrawRect(Red, CX - i - 1.f, CY + i, 2.f, 2.f);
			DrawRect(Red, CX + i - 1.f, CY + i, 2.f, 2.f);
		}
	}

	// Hit marker.
	const float SinceHit = Arsenal->GetTimeSinceHit();
	if (SinceHit < 0.25f)
	{
		const FLinearColor Hit = Arsenal->WasLastHitKill() ? FLinearColor(1.f, 0.25f, 0.2f, 1.f - SinceHit * 4.f) : FLinearColor(1.f, 1.f, 1.f, 1.f - SinceHit * 4.f);
		for (int32 i = 0; i < 4; ++i)
		{
			const float SX2 = (i & 1) ? 1.f : -1.f;
			const float SY2 = (i & 2) ? 1.f : -1.f;
			for (int32 k = 0; k < 8; ++k)
			{
				DrawRect(Hit, CX + SX2 * (7.f + k) - 1.f, CY + SY2 * (7.f + k) - 1.f, 3.f, 3.f);
			}
		}
	}

	if (Arsenal->IsReloading())
	{
		const float W = 160.f;
		const float Y = CY + 60.f;
		DrawCenteredText(TEXT("RELOADING"), Y, 1.f, Yellow);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), CX - W * 0.5f - 2.f, Y + 26.f, W + 4.f, 8.f);
		DrawRect(Yellow, CX - W * 0.5f, Y + 28.f, W * Arsenal->GetReloadProgress(), 4.f);
	}
	else if (Cur.Mag == 0)
	{
		DrawCenteredText(Cur.Reserve > 0 ? TEXT("[R] RELOAD") : TEXT("NO AMMO"), CY + 60.f, 1.f, FLinearColor(1.f, 0.35f, 0.3f));
	}
}

void ABR_HUD::DrawAircraftHud(const APawn* Pawn)
{
	if (!Pawn || !Canvas)
	{
		return;
	}
	const FLinearColor White = FLinearColor::White;
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const ABR_Aircraft* Air = Cast<ABR_Aircraft>(Pawn);
	if (const ABR_Car* Car = Cast<ABR_Car>(Pawn))
	{
		const float PX = 40.f;
		const float PW = 260.f;
		const float PH = 96.f;
		const float PY = Canvas->ClipY - PH - 170.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), PX, PY, PW, PH);
		DrawRect(Yellow, PX, PY, PW, 4.f);
		DrawTextAt(TEXT("CAR"), PX + 16.f, PY + 12.f, 1.1f, Yellow);
		DrawTextAt(FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(Car->GetSpeedKmh())), PX + 16.f, PY + 44.f, 1.5f, White);
		const int32 Gear = Car->GetGear();
		DrawTextAt(Gear < 0 ? FString(TEXT("R")) : (Gear == 0 ? FString(TEXT("N")) : FString::Printf(TEXT("GEAR %d"), Gear)), PX + 170.f, PY + 52.f, 0.9f, White);
		if (Car->IsEngineDead())
		{
			const FLinearColor Red(1.f, 0.35f, 0.3f);
			const float Left = Car->GetFloatTimeLeft();
			DrawCenteredText(TEXT("ENGINE FLOODED"), Canvas->ClipY * 0.28f, 1.6f, Red);
			DrawCenteredText(Left > 0.f ? FString::Printf(TEXT("CAR SINKING IN %d s  -  PRESS F TO GET OUT"), FMath::CeilToInt(Left)) : FString(TEXT("CAR IS SINKING  -  PRESS F TO GET OUT")), Canvas->ClipY * 0.28f + 40.f, 1.1f, White);
			DrawCenteredText(TEXT("MOUSE: LOOK   |   F: EXIT"), Canvas->ClipY - 36.f, 0.95f, Yellow);
			return;
		}
		DrawCenteredText(TEXT("W / S: DRIVE / BRAKE-REVERSE   |   A / D: STEER   |   SPACE: HANDBRAKE   |   MOUSE: LOOK   |   F: EXIT"), Canvas->ClipY - 36.f, 0.95f, Yellow);
		return;
	}
	if (!Air)
	{
		const ABR_WeaponPickup* Focused = nullptr;
		if (const UBR_ArsenalComponent* Arsenal = Pawn->FindComponentByClass<UBR_ArsenalComponent>())
		{
			Focused = Arsenal->GetFocusedPickup();
		}
		if (const ABR_Aircraft* Near = (Focused || IsItemFocusPreferred(Pawn)) ? nullptr : ABR_Aircraft::FindEnterable(Pawn))
		{
			const FString Prompt = FString::Printf(TEXT("[F]  ENTER  %s"), *Near->GetDisplayName());
			const float W = MeasureText(Prompt, 1.4f).X + 40.f;
			const float CX = Canvas->ClipX * 0.5f;
			const float Y = FMath::RoundToFloat(Canvas->ClipY * 0.62f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), CX - W * 0.5f, Y - 8.f, W, 44.f);
			DrawRect(Yellow, CX - W * 0.5f, Y - 8.f, 4.f, 44.f);
			DrawCenteredText(Prompt, Y, 1.4f, Yellow);
		}
		else if (!Focused && !IsItemFocusPreferred(Pawn) && ABR_Car::FindEnterable(Pawn))
		{
			const FString Prompt = TEXT("[F]  DRIVE  CAR");
			const float W = MeasureText(Prompt, 1.4f).X + 40.f;
			const float CX = Canvas->ClipX * 0.5f;
			const float Y = FMath::RoundToFloat(Canvas->ClipY * 0.62f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), CX - W * 0.5f, Y - 8.f, W, 44.f);
			DrawRect(Yellow, CX - W * 0.5f, Y - 8.f, 4.f, 44.f);
			DrawCenteredText(Prompt, Y, 1.4f, Yellow);
		}
		return;
	}

	const float X = 40.f;
	const float PanelW = 300.f;
	const float PanelH = 150.f;
	const float Y = Canvas->ClipY - PanelH - 170.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y, PanelW, PanelH);
	DrawRect(Yellow, X, Y, PanelW, 4.f);
	DrawTextAt(Air->GetDisplayName(), X + 16.f, Y + 12.f, 1.1f, Yellow);
	const int32 Kmh = FMath::RoundToInt(Air->GetSpeed() * 0.036f);
	DrawTextAt(FString::Printf(TEXT("SPEED  %d km/h"), Kmh), X + 16.f, Y + 44.f, 1.f, White);
	DrawTextAt(FString::Printf(TEXT("ALT  %d m"), FMath::RoundToInt(Air->GetAltitude() / 100.f)), X + 16.f, Y + 70.f, 1.f, White);
	DrawTextAt(FString::Printf(TEXT("HP  %d"), FMath::RoundToInt(Air->Health)), X + 180.f, Y + 70.f, 1.f, Air->Health < Air->MaxHealth * 0.3f ? FLinearColor(1.f, 0.35f, 0.3f) : White);
	DrawTextAt(Air->IsJet() ? TEXT("THRUST") : TEXT("ROTOR"), X + 16.f, Y + 100.f, 0.8f, FLinearColor(1.f, 1.f, 1.f, 0.7f));
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f), X + 90.f, Y + 104.f, 190.f, 8.f);
	DrawRect(Yellow, X + 90.f, Y + 104.f, 190.f * Air->GetThrottle(), 8.f);
	if (Air->IsJet() && Air->IsGrounded())
	{
		const bool bReady = Air->GetSpeed() >= Air->GetTakeoffSpeed();
		DrawTextAt(bReady ? TEXT("PULL UP TO TAKE OFF") : FString::Printf(TEXT("TAKEOFF AT %d km/h"), FMath::RoundToInt(Air->GetTakeoffSpeed() * 0.036f)), X + 16.f, Y + 124.f, 0.8f, bReady ? FLinearColor(0.4f, 1.f, 0.4f) : Yellow);
	}

	const TCHAR* Help = Air->IsJet()
		? TEXT("W / S: THROTTLE   |   MOUSE: STEER   |   A / D: RUDDER   |   Q / E: ROLL   |   SHIFT: AFTERBURNER   |   F: EJECT")
		: TEXT("W / S: FORWARD / BACK   |   A / D: TURN   |   Q / E: STRAFE   |   SPACE / CTRL: UP / DOWN   |   SHIFT: BOOST   |   F: EXIT");
	DrawCenteredText(Help, Canvas->ClipY - 36.f, 0.95f, Yellow);
}

void ABR_HUD::BeginPlay()
{
	Super::BeginPlay();
	if (APlayerController* PC = GetOwningPlayerController())
	{
		HudInput = NewObject<UInputComponent>(this, TEXT("BR_HudInput"));
		HudInput->Priority = 5;
		FInputKeyBinding& Binding = HudInput->BindKey(EKeys::M, IE_Pressed, this, &ABR_HUD::ToggleMap);
		Binding.bConsumeInput = false;
		FInputKeyBinding& Mark = HudInput->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ABR_HUD::HandleMapClick);
		Mark.bConsumeInput = false;
		FInputKeyBinding& Clear = HudInput->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ABR_HUD::BRMarkClear);
		Clear.bConsumeInput = false;
		HudInput->BindKey(EKeys::Tab, IE_Pressed, this, &ABR_HUD::ToggleInventory).bConsumeInput = false;
		HudInput->BindKey(EKeys::I, IE_Pressed, this, &ABR_HUD::ToggleInventory).bConsumeInput = false;
		HudInput->BindKey(EKeys::Left, IE_Pressed, this, &ABR_HUD::OnArrowLeft).bConsumeInput = false;
		HudInput->BindKey(EKeys::Right, IE_Pressed, this, &ABR_HUD::OnArrowRight).bConsumeInput = false;
		PC->PushInputComponent(HudInput);
		MapInput = NewObject<UInputComponent>(this, TEXT("BR_MapInput"));
		MapInput->Priority = 20;
		MapInput->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ABR_HUD::OnMapZoomIn);
		MapInput->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ABR_HUD::OnMapZoomOut);
		MapInput->BindKey(EKeys::Add, IE_Pressed, this, &ABR_HUD::OnMapZoomIn);
		MapInput->BindKey(EKeys::Subtract, IE_Pressed, this, &ABR_HUD::OnMapZoomOut);
		MapInput->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ABR_HUD::OnMapMouseReleased).bConsumeInput = false;
		if (PC->IsLocalController())
		{
			BRPerf::ApplyClientPerf(GetWorld());
			BRPerf::PreloadGameplayAssets();
		}
	}
	OnMatchHudRefresh();
}

void ABR_HUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (HudInput)
		{
			PC->PopInputComponent(HudInput);
		}
		if (MapInput && bMapInputPushed)
		{
			PC->PopInputComponent(MapInput);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ABR_HUD::ToggleMap()
{
	bMapOpen = !bMapOpen;
	if (bMapOpen && bInventoryOpen)
	{
		ToggleInventory();
	}
	UpdateMapCursor();
}

void ABR_HUD::SetMapInputActive(bool bActive)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !MapInput || bActive == bMapInputPushed)
	{
		return;
	}
	bMapInputPushed = bActive;
	if (bActive)
	{
		PC->PushInputComponent(MapInput);
	}
	else
	{
		PC->PopInputComponent(MapInput);
		bMapMouseDown = false;
		bMapDragging = false;
	}
}

void ABR_HUD::ZoomMap(int32 Steps)
{
	if (!bMapOpen || FullMapRect.Z <= 0.f)
	{
		return;
	}
	const float NewZoom = FMath::Clamp(MapZoom * FMath::Pow(1.4f, static_cast<float>(Steps)), 1.0f, 8.0f);
	if (FMath::IsNearlyEqual(NewZoom, MapZoom))
	{
		return;
	}
	// Keep the map point under the cursor fixed while zooming.
	float MX = FullMapRect.X + FullMapRect.Z * 0.5f, MY = FullMapRect.Y + FullMapRect.Z * 0.5f;
	if (const APlayerController* PC = GetOwningPlayerController())
	{
		float X = 0.f, Y = 0.f;
		if (PC->GetMousePosition(X, Y) && X >= FullMapRect.X && X <= FullMapRect.X + FullMapRect.Z && Y >= FullMapRect.Y && Y <= FullMapRect.Y + FullMapRect.Z)
		{
			MX = X;
			MY = Y;
		}
	}
	const FVector2D Frac((MX - FullMapRect.X) / FullMapRect.Z, (MY - FullMapRect.Y) / FullMapRect.Z);
	const FVector2D Anchor = FullMapUV0 + Frac * FullMapSpan;
	const float NewSpan = 1.0f / NewZoom;
	MapZoom = NewZoom;
	MapViewCenter = Anchor - Frac * NewSpan + FVector2D(NewSpan * 0.5f);
}

void ABR_HUD::OnMapMouseReleased()
{
	const bool bClick = bMapMouseDown && !bMapDragging;
	bMapMouseDown = false;
	bMapDragging = false;
	if (!bClick || !bMapOpen || FullMapRect.Z <= 0.f)
	{
		return;
	}
	const FVector2D Frac((MapDragStartMouse.X - FullMapRect.X) / FullMapRect.Z, (MapDragStartMouse.Y - FullMapRect.Y) / FullMapRect.Z);
	const FVector2D UV = FullMapUV0 + Frac * FullMapSpan;
	BRMark(MapWorldMin.X + UV.X * MapWorldSize, MapWorldMin.Y + UV.Y * MapWorldSize);
}

void ABR_HUD::UpdateMapCursor()
{
	SetMapInputActive(bMapOpen);
	APlayerController* PC = GetOwningPlayerController();
	const bool bWantCursor = bMapOpen || bInventoryOpen || bSpectating;
	if (!PC || bWantCursor == bMapCursorActive)
	{
		return;
	}
	bMapCursorActive = bWantCursor;
	PC->SetShowMouseCursor(bWantCursor);
	PC->SetIgnoreLookInput(bWantCursor);
	if (bWantCursor)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void ABR_HUD::HandleMapClick()
{
	APlayerController* PC = GetOwningPlayerController();
	float MX = 0.f, MY = 0.f;
	if (bSpectating && !bMapOpen && PC && PC->GetMousePosition(MX, MY))
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector4f& B = SpectateButtons[i];
			if (B.Z > 0.f && MX >= B.X && MX <= B.X + B.Z && MY >= B.Y && MY <= B.Y + B.W)
			{
				if (i == 2)
				{
					ExitMatch();
				}
				else
				{
					SpectateStep(i == 1);
				}
				return;
			}
		}
		return;
	}
	if (!bMapOpen || !PC || FullMapRect.Z <= 0.f || !PC->GetMousePosition(MX, MY))
	{
		return;
	}
	const FVector2D Frac((MX - FullMapRect.X) / FullMapRect.Z, (MY - FullMapRect.Y) / FullMapRect.Z);
	if (Frac.X < 0.0 || Frac.X > 1.0 || Frac.Y < 0.0 || Frac.Y > 1.0)
	{
		return;
	}
	// Marked on release; moving the mouse first drags the map instead.
	bMapMouseDown = true;
	bMapDragging = false;
	MapDragStartMouse = FVector2D(MX, MY);
	MapDragStartCenter = MapViewCenter;
}

void ABR_HUD::BRMark(float X, float Y)
{
	MarkerLocation = FVector(X, Y, 0.f);
	if (UWorld* World = GetWorld())
	{
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, FVector(X, Y, 300000.f), FVector(X, Y, -300000.f), ECC_Visibility))
		{
			MarkerLocation.Z = Hit.ImpactPoint.Z;
		}
	}
	bHasMarker = true;
}

void ABR_HUD::BRMarkAhead(float Meters)
{
	FVector Loc;
	float Yaw = 0.f;
	if (GetViewerLocation(Loc, Yaw))
	{
		const FVector P = Loc + FRotator(0.f, Yaw, 0.f).Vector() * Meters * 100.f;
		BRMark(P.X, P.Y);
	}
}

void ABR_HUD::BRMarkClear()
{
	bHasMarker = false;
}

float ABR_HUD::GetMarkerDistance() const
{
	FVector Loc;
	float Yaw = 0.f;
	return bHasMarker && GetViewerLocation(Loc, Yaw) ? FVector::Dist2D(Loc, MarkerLocation) : 0.f;
}

FString ABR_HUD::FormatDistance(float Cm)
{
	const float M = Cm / 100.f;
	return M < 1000.f ? FString::Printf(TEXT("%d m"), FMath::RoundToInt(M)) : FString::Printf(TEXT("%.1f km"), M / 1000.f);
}

void ABR_HUD::DrawPin(const FVector2D& Tip, float Size, const FLinearColor& Color)
{
	const FVector2D Head(Tip.X, Tip.Y - Size * 1.9f);
	const float R = Size * 0.8f;
	const float O = 2.f;
	// Black outline, then fill: diamond head + tapered stem ending at Tip.
	auto Diamond = [&](float Rad, const FLinearColor& C)
	{
		const FVector2D T(Head.X, Head.Y - Rad), B(Head.X, Head.Y + Rad), L(Head.X - Rad, Head.Y), Rt(Head.X + Rad, Head.Y);
		FCanvasTriangleItem A(T, L, Rt, GWhiteTexture);
		A.SetColor(C);
		Canvas->DrawItem(A);
		FCanvasTriangleItem Bt(B, Rt, L, GWhiteTexture);
		Bt.SetColor(C);
		Canvas->DrawItem(Bt);
	};
	auto Stem = [&](float Grow, const FLinearColor& C)
	{
		FCanvasTriangleItem S(FVector2D(Tip.X, Tip.Y + Grow), FVector2D(Head.X - R * 0.55f - Grow, Head.Y), FVector2D(Head.X + R * 0.55f + Grow, Head.Y), GWhiteTexture);
		S.SetColor(C);
		Canvas->DrawItem(S);
	};
	Stem(O, FLinearColor::Black);
	Diamond(R + O, FLinearColor::Black);
	Stem(0.f, Color);
	Diamond(R, Color);
	Diamond(R * 0.35f, FLinearColor(0.f, 0.f, 0.f, 0.85f));
}

void ABR_HUD::DrawWorldMarker()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!bHasMarker || !PC || !PC->PlayerCameraManager)
	{
		return;
	}
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const FVector Target = MarkerLocation + FVector(0.f, 0.f, 150.f);
	const FVector CamLoc = PC->PlayerCameraManager->GetCameraLocation();
	const FRotator CamRot = PC->PlayerCameraManager->GetCameraRotation();
	const FVector2D Center(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	const float Margin = 60.f;

	FVector2D Screen;
	const FVector ToTarget = (Target - CamLoc).GetSafeNormal();
	const bool bInFront = FVector::DotProduct(ToTarget, CamRot.Vector()) > 0.05f;
	bool bOnScreen = false;
	if (bInFront && PC->ProjectWorldLocationToScreen(Target, Screen, true))
	{
		bOnScreen = Screen.X > Margin && Screen.X < Canvas->ClipX - Margin && Screen.Y > Margin && Screen.Y < Canvas->ClipY - Margin;
	}
	if (!bOnScreen)
	{
		// Clamp to the screen border in the direction of the marker.
		const FRotationMatrix M(CamRot);
		FVector2D Dir(FVector::DotProduct(ToTarget, M.GetUnitAxis(EAxis::Y)), -FVector::DotProduct(ToTarget, M.GetUnitAxis(EAxis::Z)));
		if (!bInFront && Dir.IsNearlyZero())
		{
			Dir = FVector2D(0.f, 1.f);
		}
		Dir.Normalize();
		const FVector2D Half(Center.X - Margin, Center.Y - Margin);
		const float T = FMath::Min(Half.X / FMath::Max(0.001f, FMath::Abs(Dir.X)), Half.Y / FMath::Max(0.001f, FMath::Abs(Dir.Y)));
		Screen = Center + Dir * T;
	}
	DrawPin(Screen, 11.f, Yellow);
	const FString Dist = FormatDistance(GetMarkerDistance());
	DrawTextAt(Dist, Screen.X - MeasureText(Dist, 1.0f).X * 0.5f, Screen.Y + 4.f, 1.0f, FLinearColor::White);
}

void ABR_HUD::DrawCompass(float Yaw)
{
	const float W = FMath::Min(640.f, Canvas->ClipX * 0.42f);
	const float CX = Canvas->ClipX * 0.5f;
	const float Y = 16.f;
	const float Range = 75.f;
	// Map up is world -Y, so yaw -90 is north.
	const float Heading = FMath::Fmod(Yaw + 90.f + 720.f, 360.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), CX - W * 0.5f, Y - 4.f, W, 44.f);
	auto XFor = [&](float Delta) { return CX + Delta / Range * W * 0.5f; };
	for (float A = FMath::CeilToFloat((Heading - Range) / 15.f) * 15.f; A <= Heading + Range; A += 15.f)
	{
		const float X = XFor(A - Heading);
		const int32 Deg = (FMath::RoundToInt(A) % 360 + 360) % 360;
		const bool bMajor = Deg % 45 == 0;
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.85f), X - 1.f, Y, 2.f, bMajor ? 12.f : 7.f);
		FString Label;
		switch (Deg)
		{
		case 0: Label = TEXT("N"); break;
		case 45: Label = TEXT("NE"); break;
		case 90: Label = TEXT("E"); break;
		case 135: Label = TEXT("SE"); break;
		case 180: Label = TEXT("S"); break;
		case 225: Label = TEXT("SW"); break;
		case 270: Label = TEXT("W"); break;
		case 315: Label = TEXT("NW"); break;
		default: Label = FString::FromInt(Deg); break;
		}
		const float S = bMajor ? 1.0f : 0.75f;
		DrawTextAt(Label, X - MeasureText(Label, S).X * 0.5f, Y + 13.f, S, Deg == 0 ? FLinearColor(1.f, 0.35f, 0.3f) : FLinearColor(1.f, 1.f, 1.f, bMajor ? 1.f : 0.7f));
	}
	FCanvasTriangleItem Caret(FVector2D(CX, Y + 44.f), FVector2D(CX - 6.f, Y + 52.f), FVector2D(CX + 6.f, Y + 52.f), GWhiteTexture);
	Caret.SetColor(FLinearColor::White);
	Canvas->DrawItem(Caret);

	FVector Loc;
	float ViewYaw = 0.f;
	if (bHasMarker && GetViewerLocation(Loc, ViewYaw))
	{
		const FVector D = MarkerLocation - Loc;
		const float Bearing = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) + 90.f;
		const float Delta = FMath::Clamp(FRotator::NormalizeAxis(Bearing - Heading), -Range, Range);
		const float X = XFor(Delta);
		FCanvasTriangleItem Tri(FVector2D(X, Y + 2.f), FVector2D(X - 7.f, Y - 8.f), FVector2D(X + 7.f, Y - 8.f), GWhiteTexture);
		Tri.SetColor(FLinearColor(1.f, 0.85f, 0.2f));
		Canvas->DrawItem(Tri);
	}
}

static FString BR_FormatTime(float Seconds)
{
	const int32 Total = FMath::CeilToInt(FMath::Max(0.0f, Seconds));
	return FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
}

void ABR_HUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UWorld* World = GetWorld();
	const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
	if (const UBR_MatchFlowComponent* Flow = GS ? GS->MatchFlowComponent.Get() : nullptr)
	{
		UpdateIntro(Flow);
		if (Flow->GetMatchPhase() == EBR_MatchPhase::Plane)
		{
			if (PlanePhaseStartTime < 0.0f)
			{
				PlanePhaseStartTime = World->GetTimeSeconds();
			}
		}
		else if (Flow->GetMatchPhase() < EBR_MatchPhase::Plane)
		{
			PlanePhaseStartTime = -1.0f;
		}
	}
}

void ABR_HUD::UpdateIntro(const UBR_MatchFlowComponent* Flow)
{
	if (Flow->GetMatchPhase() == EBR_MatchPhase::Lobby)
	{
		bIntroPlayed = false;
		return;
	}
	if (bIntroPlayed || Flow->GetMatchPhase() != EBR_MatchPhase::PreMatch || !Flow->bIntroCinematicActive || !Flow->bPlaneRouteValid)
	{
		return;
	}
	APlayerController* PC = GetOwningPlayerController();
	UWorld* World = GetWorld();
	if (!PC || !World || !PC->IsLocalController() || Flow->GetPhaseTimeRemaining() < 2.0f)
	{
		return;
	}
	bIntroPlayed = true;
	FActorSpawnParameters Params;
	Params.Owner = PC;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UClass* Cls = IntroCinematicClass ? IntroCinematicClass.Get() : ABR_IntroCinematic::StaticClass();
	if (ABR_IntroCinematic* Cine = World->SpawnActor<ABR_IntroCinematic>(Cls, FTransform::Identity, Params))
	{
		Cine->Init(PC, Flow->PlaneRouteStart, Flow->PlaneRouteEnd, Flow->PhaseDuration > 0.0f ? Flow->PhaseDuration : 16.0f, Flow->AeroplaneClass);
		Intro = Cine;
	}
}

UFont* ABR_HUD::HudFontObject()
{
	// FCanvasTextItem needs a runtime-cached UFont even when a FSlateFontInfo is supplied, otherwise nothing is drawn.
	static TWeakObjectPtr<UFont> Cached;
	if (!Cached.IsValid())
	{
		UFont* Candidates[] = {
			LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")),
			GEngine ? GEngine->GetSmallFont() : nullptr,
			GEngine ? GEngine->GetMediumFont() : nullptr,
			GEngine ? GEngine->GetLargeFont() : nullptr };
		for (UFont* F : Candidates)
		{
			if (F && F->FontCacheType == EFontCacheType::Runtime)
			{
				Cached = F;
				break;
			}
		}
	}
	return Cached.Get();
}

FSlateFontInfo ABR_HUD::HudFont(float Scale)
{
	// Rasterised at the final size; scaling a small cached font is what made text look blurry and torn.
	const int32 Size = FMath::Max(8, FMath::RoundToInt(15.f * Scale));
	const FName Typeface = Scale >= 1.35f ? "Bold" : "Regular";
	if (UFont* Font = HudFontObject())
	{
		return FSlateFontInfo(Font, Size, Typeface);
	}
	return FCoreStyle::GetDefaultFontStyle(Typeface, Size);
}

FVector2D ABR_HUD::MeasureText(const FString& Text, float Scale) const
{
	if (Text.IsEmpty() || !FSlateApplication::IsInitialized())
	{
		return FVector2D::ZeroVector;
	}
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, HudFont(Scale));
}

void ABR_HUD::DrawCenteredText(const FString& Text, float Y, float Scale, const FLinearColor& Color)
{
	if (!Canvas || Text.IsEmpty())
	{
		return;
	}
	DrawTextAt(Text, FMath::RoundToFloat((Canvas->ClipX - MeasureText(Text, Scale).X) * 0.5f), Y, Scale, Color);
}

void ABR_HUD::DrawTextAt(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color)
{
	if (!Canvas || Text.IsEmpty())
	{
		return;
	}
	const FSlateFontInfo Font = HudFont(Scale);
	const FVector2D Pos(FMath::RoundToFloat(X), FMath::RoundToFloat(Y));
	const float ShadowOffset = Scale >= 1.35f ? 2.f : 1.f;
	UFont* FontObject = HudFontObject();
	if (!FontObject)
	{
		return;
	}
	FCanvasTextItem Shadow(Pos + FVector2D(ShadowOffset, ShadowOffset), FText::FromString(Text), Font, FLinearColor(0.f, 0.f, 0.f, 0.75f * Color.A));
	Shadow.Font = FontObject;
	Shadow.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Shadow);
	FCanvasTextItem Item(Pos, FText::FromString(Text), Font, Color);
	Item.Font = FontObject;
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void ABR_HUD::DrawRect(const FLinearColor& Color, float X, float Y, float W, float H)
{
	if (!Canvas)
	{
		return;
	}
	FCanvasTileItem Tile(FVector2D(X, Y), FVector2D(W, H), Color);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ABR_HUD::DrawLobby(const UBR_MatchFlowComponent* Flow)
{
	const float Remaining = Flow->GetPhaseTimeRemaining();
	const float TopY = Canvas->ClipY * 0.08f;
	const bool bSoon = Remaining >= 0.f && Remaining <= 10.0f;
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const FLinearColor Accent = bSoon ? FLinearColor(1.f, 0.3f, 0.25f) : FLinearColor::White;

	const float PanelW = 520.f, PanelH = 210.f;
	const float PX = (Canvas->ClipX - PanelW) * 0.5f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), PX, TopY - 16.f, PanelW, PanelH);
	DrawRect(FLinearColor(1.f, 0.85f, 0.2f, 0.9f), PX, TopY - 16.f, PanelW, 4.f);

	DrawCenteredText(bSoon ? TEXT("MATCH STARTING") : TEXT("WAITING FOR PLAYERS"), TopY, 1.8f, Yellow);
	DrawCenteredText(Remaining >= 0.f ? BR_FormatTime(Remaining) : FString(TEXT("--:--")), TopY + 40.f, 3.4f, Accent);

	const float Frac = Flow->PhaseDuration > 0.f && Remaining >= 0.f ? FMath::Clamp(Remaining / Flow->PhaseDuration, 0.f, 1.f) : 1.f;
	const float BarW = PanelW - 60.f;
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f), PX + 30.f, TopY + 118.f, BarW, 8.f);
	DrawRect(bSoon ? FLinearColor(1.f, 0.3f, 0.25f, 0.95f) : FLinearColor(1.f, 0.85f, 0.2f, 0.95f), PX + 30.f, TopY + 118.f, BarW * Frac, 8.f);
	DrawCenteredText(FString::Printf(TEXT("%d / %d PLAYERS JOINED"), Flow->ConnectedPlayers, Flow->MaxPlayers), TopY + 136.f, 1.1f, FLinearColor::White);

	const ABR_GameState* GS = GetWorld() ? GetWorld()->GetGameState<ABR_GameState>() : nullptr;
	const EBR_TeamSize Size = UBR_TeamManagerComponent::ResolveTeamSize(GS ? GS->TeamSize : EBR_TeamSize::Solo);
	const int32 Roster = BR_GetTeamRosterSize(Size);
	const FString Mode = Roster > 1 ? FString::Printf(TEXT("MODE:  %s  (%d PLAYERS)"), BR_TeamSizeName(Size), Roster) : FString(TEXT("MODE:  SOLO"));
	DrawCenteredText(Mode, TopY + 168.f, 1.25f, Yellow);
}

void ABR_HUD::OnArrowLeft()
{
	if (bSpectating)
	{
		SpectateStep(false);
	}
}

void ABR_HUD::OnArrowRight()
{
	if (bSpectating)
	{
		SpectateStep(true);
	}
}

void ABR_HUD::SpectateStep(bool bForward)
{
	APlayerController* PC = GetOwningPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (UBR_SpectatorComponent* Spectator = Pawn ? Pawn->FindComponentByClass<UBR_SpectatorComponent>() : nullptr)
	{
		Spectator->ServerCycleTarget(bForward);
	}
}

void ABR_HUD::ExitMatch()
{
	FString Map;
	GConfig->GetString(TEXT("/Script/EngineSettings.GameMapsSettings"), TEXT("GameDefaultMap"), Map, GEngineIni);
	if (Map.IsEmpty())
	{
		if (APlayerController* PC = GetOwningPlayerController())
		{
			PC->ConsoleCommand(TEXT("quit"));
		}
		return;
	}
	int32 Dot = INDEX_NONE;
	if (Map.FindLastChar(TEXT('.'), Dot))
	{
		Map.LeftInline(Dot);
	}
	UGameplayStatics::OpenLevel(this, FName(*Map));
}

bool ABR_HUD::DrawButton(int32 Index, const FString& Label, float X, float Y, float W, float H, const FLinearColor& Accent)
{
	SpectateButtons[Index] = FVector4f(X, Y, W, H);
	float MX = -1.f, MY = -1.f;
	const APlayerController* PC = GetOwningPlayerController();
	const bool bHover = PC && PC->GetMousePosition(MX, MY) && MX >= X && MX <= X + W && MY >= Y && MY <= Y + H;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, bHover ? 0.75f : 0.5f), X, Y, W, H);
	DrawRect(Accent, X, Y + H - 3.f, W, 3.f);
	const FVector2D Size = MeasureText(Label, 1.05f);
	DrawTextAt(Label, X + (W - Size.X) * 0.5f, Y + (H - Size.Y) * 0.5f - 1.f, 1.05f, bHover ? Accent : FLinearColor::White);
	return bHover;
}

void ABR_HUD::DrawSpectatorHud(const APawn* Target)
{
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const FLinearColor Dim(1.f, 1.f, 1.f, 0.7f);
	const APlayerController* PC = GetOwningPlayerController();
	const ABR_PlayerState* MyPS = PC ? PC->GetPlayerState<ABR_PlayerState>() : nullptr;
	const float TopY = Canvas->ClipY * 0.15f;
	if (MyPS && MyPS->bIsEliminated)
	{
		DrawCenteredText(FString::Printf(TEXT("YOU WERE ELIMINATED   |   #%d   |   %d KILLS"), MyPS->Placement, MyPS->KillCount), TopY, 1.1f, FLinearColor(1.f, 0.4f, 0.35f));
	}
	const ABR_PlayerState* TargetPS = Target ? Target->GetPlayerState<ABR_PlayerState>() : nullptr;
	if (TargetPS)
	{
		const bool bMate = MyPS && MyPS->TeamId != INDEX_NONE && TargetPS->TeamId == MyPS->TeamId;
		const FString Name = TargetPS->GetPlayerName();
		const float W = FMath::Max(320.f, MeasureText(Name, 1.7f).X + 80.f);
		const float X = (Canvas->ClipX - W) * 0.5f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, TopY + 30.f, W, 96.f);
		DrawRect(bMate ? FLinearColor(0.3f, 0.85f, 1.f, 0.95f) : Yellow, X, TopY + 30.f, W, 3.f);
		DrawCenteredText(bMate ? TEXT("SPECTATING TEAMMATE") : TEXT("SPECTATING"), TopY + 38.f, 0.85f, Dim);
		DrawCenteredText(Name, TopY + 58.f, 1.7f, bMate ? FLinearColor(0.3f, 0.85f, 1.f) : Yellow);
		DrawCenteredText(FString::Printf(TEXT("%d KILLS"), TargetPS->KillCount), TopY + 98.f, 0.85f, FLinearColor::White);
	}
	else
	{
		DrawCenteredText(TEXT("NO PLAYERS LEFT TO SPECTATE"), TopY + 50.f, 1.3f, Yellow);
	}
	const float BW = 210.f, BH = 44.f, Gap = 14.f;
	const float BY = Canvas->ClipY - 150.f;
	const float BX = (Canvas->ClipX - (BW * 3.f + Gap * 2.f)) * 0.5f;
	DrawButton(0, TEXT("<   PREV  [LEFT]"), BX, BY, BW, BH, Yellow);
	DrawButton(1, TEXT("NEXT  [RIGHT]   >"), BX + BW + Gap, BY, BW, BH, Yellow);
	DrawButton(2, TEXT("EXIT MATCH"), BX + (BW + Gap) * 2.f, BY, BW, BH, FLinearColor(1.f, 0.3f, 0.25f));
}

void ABR_HUD::DrawIntroOverlay()
{
	const ABR_IntroCinematic* Cine = Intro.Get();
	if (!Cine)
	{
		return;
	}
	const float T = Cine->GetTime();
	const float D = Cine->GetDuration();
	const float Bars = FMath::Clamp(T / 0.6f, 0.f, 1.f) * FMath::Clamp((D - T) / 0.8f, 0.f, 1.f);
	const float BarH = Canvas->ClipY * 0.11f * Bars;
	DrawRect(FLinearColor::Black, 0.f, 0.f, Canvas->ClipX, BarH);
	DrawRect(FLinearColor::Black, 0.f, Canvas->ClipY - BarH, Canvas->ClipX, BarH);

	const float Fade = [](float t, float a, float b) { return FMath::Clamp((t - a) / 0.4f, 0.f, 1.f) * FMath::Clamp((b - t) / 0.4f, 0.f, 1.f); }(T, 0.6f, 4.2f);
	if (Fade > 0.f)
	{
		DrawTextAt(TEXT("FLIGHT WG-01    ALT 700 m    POSITION UNKNOWN"), 40.f, Canvas->ClipY - BarH + BarH * 0.35f, 1.1f, FLinearColor(0.8f, 1.f, 0.85f, Fade));
	}
	if (T > 5.4f && T < 8.0f && FMath::Frac(T * 3.0f) < 0.7f)
	{
		DrawCenteredText(TEXT("!  SIGNAL ANOMALY DETECTED  !"), Canvas->ClipY * 0.2f, 1.6f, FLinearColor(1.f, 0.25f, 0.2f, 1.f));
	}
	if (T > 8.9f && T < 10.2f && FMath::Frac(T * 5.0f) < 0.6f)
	{
		DrawCenteredText(TEXT("REALITY  RESYNC..."), Canvas->ClipY * 0.2f, 1.4f, FLinearColor(0.4f, 1.f, 0.55f, 1.f));
	}
	const float Title = FMath::Clamp((T - 10.8f) / 0.6f, 0.f, 1.f) * FMath::Clamp((15.2f - T) / 0.6f, 0.f, 1.f);
	if (Title > 0.f)
	{
		DrawCenteredText(TEXT("W A R G R O U N D S"), Canvas->ClipY * 0.36f, 3.6f, FLinearColor(1.f, 1.f, 1.f, Title));
		DrawCenteredText(TEXT("THE ISLAND AWAITS"), Canvas->ClipY * 0.36f + 80.f, 1.3f, FLinearColor(1.f, 0.85f, 0.2f, Title));
	}
	if (BarH > 20.f)
	{
		DrawTextAt(TEXT("SPACE  -  SKIP"), Canvas->ClipX - 200.f, Canvas->ClipY - BarH * 0.6f, 1.0f, FLinearColor(1.f, 1.f, 1.f, 0.6f * Bars));
	}
}

FVector2D ABR_HUD::WorldToMapUV(const FVector& World) const
{
	return FVector2D((World.X - MapWorldMin.X) / MapWorldSize, (World.Y - MapWorldMin.Y) / MapWorldSize);
}

bool ABR_HUD::GetViewerLocation(FVector& OutLoc, float& OutYaw) const
{
	const APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		return false;
	}
	const AActor* Carrier = Pawn->GetAttachParentActor() ? Pawn->GetAttachParentActor() : Pawn;
	OutLoc = Carrier->GetActorLocation();
	OutYaw = Carrier == Pawn ? PC->GetControlRotation().Yaw : Carrier->GetActorRotation().Yaw;
	return true;
}

void ABR_HUD::DrawMarker(const FVector2D& At, float Yaw, float Size, const FLinearColor& Color)
{
	const FVector2D Dir(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
	const FVector2D Perp(-Dir.Y, Dir.X);
	const FVector2D Tip = At + Dir * Size;
	const FVector2D L = At - Dir * Size * 0.6f + Perp * Size * 0.6f;
	const FVector2D R = At - Dir * Size * 0.6f - Perp * Size * 0.6f;
	FCanvasTriangleItem Outline(Tip + Dir * 2.f, L + (L - At).GetSafeNormal() * 2.f, R + (R - At).GetSafeNormal() * 2.f, GWhiteTexture);
	Outline.SetColor(FLinearColor::Black);
	Canvas->DrawItem(Outline);
	FCanvasTriangleItem Tri(Tip, L, R, GWhiteTexture);
	Tri.SetColor(Color);
	Canvas->DrawItem(Tri);
}

namespace BRHudMap
{
	/** Liang-Barsky: trims A-B to the box; false if nothing is left. */
	static bool ClipSegment(FVector2D& A, FVector2D& B, const FBox2D& Box)
	{
		const FVector2D D = B - A;
		double T0 = 0.0, T1 = 1.0;
		const double P[4] = { -D.X, D.X, -D.Y, D.Y };
		const double Q[4] = { A.X - Box.Min.X, Box.Max.X - A.X, A.Y - Box.Min.Y, Box.Max.Y - A.Y };
		for (int32 i = 0; i < 4; ++i)
		{
			if (FMath::IsNearlyZero(P[i]))
			{
				if (Q[i] < 0.0)
				{
					return false;
				}
				continue;
			}
			const double R = Q[i] / P[i];
			if (P[i] < 0.0)
			{
				T0 = FMath::Max(T0, R);
			}
			else
			{
				T1 = FMath::Min(T1, R);
			}
			if (T0 > T1)
			{
				return false;
			}
		}
		const FVector2D Start = A;
		A = Start + D * T0;
		B = Start + D * T1;
		return true;
	}
}

void ABR_HUD::DrawClippedLine(FVector2D A, FVector2D B, const FBox2D& Clip, const FLinearColor& Color, float Thickness)
{
	if (!BRHudMap::ClipSegment(A, B, Clip))
	{
		return;
	}
	FCanvasLineItem Line(A, B);
	Line.LineThickness = Thickness;
	Line.SetColor(Color);
	Canvas->DrawItem(Line);
}

void ABR_HUD::DrawDashedLine(const FVector2D& A, const FVector2D& B, const FBox2D& Clip, float Dash, float Gap, const FLinearColor& Color, float Thickness)
{
	const float Len = FVector2D::Distance(A, B);
	if (Len < 1.f)
	{
		return;
	}
	const FVector2D Dir = (B - A) / Len;
	for (float S = 0.f; S < Len; S += Dash + Gap)
	{
		DrawClippedLine(A + Dir * S, A + Dir * FMath::Min(Len, S + Dash), Clip, Color, Thickness);
	}
}

void ABR_HUD::DrawZoneOnMap(const FVector2D& UV0, float Span, float X0, float Y0, float Size, bool bMini)
{
	const ABR_GameState* GS = GetWorld() ? GetWorld()->GetGameState<ABR_GameState>() : nullptr;
	const UBR_ZoneManagerComponent* Zone = GS ? GS->ZoneManagerComponent.Get() : nullptr;
	if (!Zone || !Zone->bZoneActive)
	{
		return;
	}
	const FBox2D Clip(FVector2D(X0, Y0), FVector2D(X0 + Size, Y0 + Size));
	const float PxPerCm = Size / (Span * MapWorldSize);
	auto ToScreen = [&](const FVector2D& W)
	{
		const FVector2D UV = WorldToMapUV(FVector(W, 0.0));
		return FVector2D(X0 + (UV.X - UV0.X) / Span * Size, Y0 + (UV.Y - UV0.Y) / Span * Size);
	};

	FVector2D BlueCenter;
	float BlueRadius = 0.f;
	Zone->GetBlueZone(BlueCenter, BlueRadius);
	const FVector2D BC = ToScreen(BlueCenter);
	const float BR = BlueRadius * PxPerCm;

	// Everything outside the blue zone is tinted blue, row by row.
	const FLinearColor Tint(0.08f, 0.25f, 0.95f, bMini ? 0.42f : 0.38f);
	const float Step = bMini ? 2.f : 3.f;
	for (float Y = Y0; Y < Y0 + Size; Y += Step)
	{
		const float H = FMath::Min(Step, Y0 + Size - Y);
		const float DY = Y + H * 0.5f - BC.Y;
		if (FMath::Abs(DY) >= BR)
		{
			DrawRect(Tint, X0, Y, Size, H);
			continue;
		}
		const float Half = FMath::Sqrt(BR * BR - DY * DY);
		const float L = FMath::Clamp(BC.X - Half, X0, X0 + Size);
		const float R = FMath::Clamp(BC.X + Half, X0, X0 + Size);
		if (L > X0)
		{
			DrawRect(Tint, X0, Y, L - X0, H);
		}
		if (R < X0 + Size)
		{
			DrawRect(Tint, R, Y, X0 + Size - R, H);
		}
	}

	auto Circle = [&](const FVector2D& C, float R, const FLinearColor& Color, float Thickness)
	{
		if (R < 1.f)
		{
			return;
		}
		const int32 Segs = FMath::Clamp(FMath::RoundToInt(R * 0.6f), 48, 256);
		FVector2D Prev = C + FVector2D(R, 0.f);
		for (int32 i = 1; i <= Segs; ++i)
		{
			const float A = 2.f * PI * i / Segs;
			const FVector2D P = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			DrawClippedLine(Prev, P, Clip, Color, Thickness);
			Prev = P;
		}
	};
	Circle(BC, BR, FLinearColor(0.25f, 0.55f, 1.f, 1.f), bMini ? 2.f : 2.5f);
	if (!Zone->IsFinalZoneClosed() && Zone->TargetRadius > 0.f)
	{
		Circle(ToScreen(FVector2D(Zone->SafeCenter)), Zone->TargetRadius * PxPerCm, FLinearColor::White, bMini ? 1.5f : 2.f);
	}

	// Outside the white circle: a line to its nearest edge shows the way in.
	FVector Loc;
	float Yaw = 0.f;
	if (!Zone->IsFinalZoneClosed() && GetViewerLocation(Loc, Yaw) && !Zone->IsPointInsideNextZone(Loc))
	{
		const FVector2D Safe(Zone->SafeCenter);
		const FVector2D Me(Loc);
		const FVector2D Edge = Safe + (Me - Safe).GetSafeNormal() * Zone->TargetRadius;
		DrawDashedLine(ToScreen(Me), ToScreen(Edge), Clip, bMini ? 5.f : 9.f, bMini ? 4.f : 6.f, FLinearColor(1.f, 1.f, 1.f, 0.85f), bMini ? 1.5f : 2.f);
	}
}

float ABR_HUD::DrawZoneTimer(float X, float Y, float W)
{
	const ABR_GameState* GS = GetWorld() ? GetWorld()->GetGameState<ABR_GameState>() : nullptr;
	const UBR_ZoneManagerComponent* Zone = GS ? GS->ZoneManagerComponent.Get() : nullptr;
	if (!Zone || !Zone->bZoneActive)
	{
		return 0.f;
	}
	const float H = 34.f;
	const bool bShrink = Zone->IsShrinking();
	const bool bFinal = Zone->IsFinalZoneClosed();
	const FLinearColor Blue(0.3f, 0.6f, 1.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 3.f, Y, W + 6.f, H);

	// Timer with a small clock / warning chip.
	const float Remaining = Zone->GetStageTimeRemaining();
	const FLinearColor ChipColor = bFinal ? FLinearColor(1.f, 0.3f, 0.25f) : (bShrink ? Blue : FLinearColor::White);
	DrawRect(ChipColor, X + 4.f, Y + 9.f, 4.f, 16.f);
	const FString Time = bFinal ? FString(TEXT("FINAL")) : BR_FormatTime(Remaining);
	DrawTextAt(Time, X + 14.f, Y + 6.f, 1.15f, ChipColor);

	// Bar: blue fill = how far the blue zone has closed, white = time until it starts closing.
	const float BarX = X + 86.f;
	const float BarW = W - 96.f;
	const float BarY = Y + 21.f;
	const float Duration = FMath::Max(0.01f, Zone->GetStageDuration());
	const float Frac = bFinal ? 1.f : FMath::Clamp(1.f - Remaining / Duration, 0.f, 1.f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.18f), BarX, BarY, BarW, 5.f);
	DrawRect(bShrink || bFinal ? FLinearColor(0.3f, 0.6f, 1.f, 0.95f) : FLinearColor(1.f, 1.f, 1.f, 0.85f), BarX, BarY, BarW * Frac, 5.f);

	FString Status;
	FVector Loc;
	float Yaw = 0.f;
	const bool bHasLoc = GetViewerLocation(Loc, Yaw);
	if (bFinal)
	{
		Status = TEXT("FINAL ZONE CLOSED");
	}
	else if (bHasLoc && !Zone->IsPointInsideNextZone(Loc))
	{
		const float Dist = FVector2D::Distance(FVector2D(Loc), FVector2D(Zone->SafeCenter)) - Zone->TargetRadius;
		Status = FString::Printf(TEXT("PHASE %d/%d   SAFE ZONE %s"), Zone->CurrentPhaseIndex, Zone->GetNumPhases(), *FormatDistance(Dist));
	}
	else
	{
		Status = FString::Printf(TEXT("PHASE %d/%d   %s"), Zone->CurrentPhaseIndex, Zone->GetNumPhases(), bShrink ? TEXT("ZONE CLOSING") : TEXT("IN SAFE ZONE"));
	}
	DrawTextAt(Status, BarX, Y + 2.f, 0.75f, bShrink ? Blue : FLinearColor(1.f, 1.f, 1.f, 0.85f));
	return H;
}

void ABR_HUD::DrawZoneAnnouncement()
{
	const UWorld* World = GetWorld();
	const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
	const UBR_ZoneManagerComponent* Zone = GS ? GS->ZoneManagerComponent.Get() : nullptr;
	if (!Zone || !Zone->bZoneActive)
	{
		LastZoneKey = -1;
		return;
	}
	const int32 Stage = Zone->IsFinalZoneClosed() ? 2 : (Zone->IsShrinking() ? 1 : 0);
	const int32 Key = Zone->CurrentPhaseIndex * 4 + Stage;
	const float Now = World->GetTimeSeconds();
	if (Key != LastZoneKey)
	{
		LastZoneKey = Key;
		ZoneAnnounceUntil = Now + 6.f;
	}
	if (Now < ZoneAnnounceUntil)
	{
		const float A = FMath::Clamp((ZoneAnnounceUntil - Now) / 0.6f, 0.f, 1.f);
		if (Stage == 0)
		{
			ZoneAnnounceText = FString::Printf(TEXT("PROCEED TO PLAY AREA MARKED ON THE MAP IN %s"), *BR_FormatTime(Zone->GetStageTimeRemaining()));
		}
		else if (Stage == 1)
		{
			ZoneAnnounceText = TEXT("RESTRICTING THE PLAY AREA!");
		}
		else
		{
			ZoneAnnounceText = TEXT("THE PLAY AREA IS CLOSED");
		}
		const float Scale = 1.3f;
		const float W = MeasureText(ZoneAnnounceText, Scale).X + 60.f;
		const float Y = Canvas->ClipY * 0.2f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * A), (Canvas->ClipX - W) * 0.5f, Y - 8.f, W, 44.f);
		DrawCenteredText(ZoneAnnounceText, Y, Scale, Stage == 0 ? FLinearColor(1.f, 1.f, 1.f, A) : FLinearColor(0.45f, 0.7f, 1.f, A));
	}

	FVector Loc;
	float Yaw = 0.f;
	if (GetViewerLocation(Loc, Yaw) && !Zone->IsPointInsideSafeZone(Loc) && FMath::Frac(Now * 1.2f) < 0.7f)
	{
		DrawCenteredText(FString::Printf(TEXT("OUTSIDE THE PLAY AREA   -%d HP/s"), FMath::Max(1, FMath::RoundToInt(Zone->DamagePerSecond))), Canvas->ClipY * 0.68f, 1.1f, FLinearColor(0.45f, 0.7f, 1.f, 1.f));
	}
}

void ABR_HUD::DrawFullMap(const UBR_MatchFlowComponent* Flow)
{
	UTexture2D* Tex = MapTexture.LoadSynchronous();
	const float Size = FMath::Min(Canvas->ClipX, Canvas->ClipY) * 0.86f;
	const float X0 = (Canvas->ClipX - Size) * 0.5f;
	const float Y0 = (Canvas->ClipY - Size) * 0.5f;
	const FBox2D Clip(FVector2D(X0, Y0), FVector2D(X0 + Size, Y0 + Size));

	const float Span = 1.f / FMath::Max(1.f, MapZoom);
	if (bMapMouseDown && bMapOpen)
	{
		float MX = 0.f, MY = 0.f;
		const APlayerController* PC = GetOwningPlayerController();
		if (PC && PC->GetMousePosition(MX, MY))
		{
			const FVector2D Delta = FVector2D(MX, MY) - MapDragStartMouse;
			if (bMapDragging || Delta.Size() > 6.f)
			{
				bMapDragging = true;
				MapViewCenter = MapDragStartCenter - Delta / Size * Span;
			}
		}
	}
	MapViewCenter.X = FMath::Clamp(MapViewCenter.X, Span * 0.5, 1.0 - Span * 0.5);
	MapViewCenter.Y = FMath::Clamp(MapViewCenter.Y, Span * 0.5, 1.0 - Span * 0.5);
	const FVector2D UV0 = MapViewCenter - FVector2D(Span * 0.5f);
	FullMapUV0 = UV0;
	FullMapSpan = Span;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), X0 - 4.f, Y0 - 4.f, Size + 8.f, Size + 8.f);
	if (Tex)
	{
		FCanvasTileItem Tile(FVector2D(X0, Y0), Tex->GetResource(), FVector2D(Size, Size), FVector2D(UV0.X, UV0.Y), FVector2D(UV0.X + Span, UV0.Y + Span), FLinearColor::White);
		Tile.BlendMode = SE_BLEND_Opaque;
		Canvas->DrawItem(Tile);
	}
	auto UVToScreen = [&](const FVector2D& UV) { return FVector2D(X0 + (UV.X - UV0.X) / Span * Size, Y0 + (UV.Y - UV0.Y) / Span * Size); };
	auto ToScreen = [&](const FVector& W) { return UVToScreen(WorldToMapUV(W)); };
	auto Inside = [&](const FVector2D& P) { return P.X >= X0 && P.X <= X0 + Size && P.Y >= Y0 && P.Y <= Y0 + Size; };

	// 8x8 grid like PUBG, with a finer grid once zoomed in.
	const int32 Div = MapZoom >= 3.f ? 32 : 8;
	for (int32 K = 1; K < Div; ++K)
	{
		const float U = static_cast<float>(K) / Div;
		const bool bMajor = (K * 8) % Div == 0;
		const FLinearColor GridColor(1.f, 1.f, 1.f, bMajor ? 0.26f : 0.1f);
		const FVector2D VX = UVToScreen(FVector2D(U, U));
		if (VX.X > X0 && VX.X < X0 + Size)
		{
			DrawClippedLine(FVector2D(VX.X, Y0), FVector2D(VX.X, Y0 + Size), Clip, GridColor, 1.f);
		}
		if (VX.Y > Y0 && VX.Y < Y0 + Size)
		{
			DrawClippedLine(FVector2D(X0, VX.Y), FVector2D(X0 + Size, VX.Y), Clip, GridColor, 1.f);
		}
	}
	DrawZoneOnMap(UV0, Span, X0, Y0, Size, false);
	DrawAreaLabels(UV0, Span, X0, Y0, Size, 0.85f);

	if (Flow->bPlaneRouteValid && Flow->GetMatchPhase() <= EBR_MatchPhase::Drop)
	{
		const FVector2D A = ToScreen(Flow->PlaneRouteStart);
		const FVector2D B = ToScreen(Flow->PlaneRouteEnd);
		const FVector2D Dir = (B - A).GetSafeNormal();
		DrawDashedLine(A, B, Clip, 13.f * FMath::Sqrt(MapZoom), 9.f * FMath::Sqrt(MapZoom), FLinearColor(1.f, 1.f, 1.f, 0.95f), 4.f);
		if (Inside(B))
		{
			DrawMarker(B - Dir * 10.f, FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)), 16.f, FLinearColor::White);
			DrawTextAt(TEXT("B"), B.X - 8.f, B.Y + 10.f, 1.4f, FLinearColor(1.f, 0.85f, 0.2f));
		}
		if (Inside(A))
		{
			DrawTextAt(TEXT("A"), A.X - 8.f, A.Y - 34.f, 1.4f, FLinearColor(1.f, 0.85f, 0.2f));
		}
		if (const ABR_Aeroplane* Plane = Flow->ReplicatedPlane)
		{
			const FVector2D P = ToScreen(Plane->GetActorLocation());
			if (Inside(P))
			{
				DrawMarker(P, Plane->GetActorRotation().Yaw, 13.f, FLinearColor(0.3f, 0.9f, 1.f));
			}
		}
	}
	FullMapRect = FVector(X0, Y0, Size);
	FVector Loc;
	float Yaw = 0.f;
	const bool bHasViewer = GetViewerLocation(Loc, Yaw);
	if (bHasMarker)
	{
		const FLinearColor Yellow(1.f, 0.85f, 0.2f);
		const FVector2D M = ToScreen(MarkerLocation);
		if (bHasViewer)
		{
			DrawDashedLine(ToScreen(Loc), M, Clip, 8.f, 6.f, FLinearColor(1.f, 0.85f, 0.2f, 0.9f), 2.f);
			if (Inside(M))
			{
				DrawTextAt(FormatDistance(GetMarkerDistance()), M.X + 14.f, M.Y - 30.f, 1.2f, FLinearColor::White);
			}
		}
		if (Inside(M))
		{
			DrawPin(M, 10.f, Yellow);
		}
	}
	if (bHasViewer)
	{
		const FVector2D P = ToScreen(Loc);
		if (Inside(P))
		{
			DrawMarker(P, Yaw, 11.f, FLinearColor(1.f, 0.85f, 0.2f));
		}
	}
	DrawTextAt(TEXT("MAP"), X0, Y0 - 38.f, 1.5f, FLinearColor::White);
	if (MapZoom > 1.01f)
	{
		DrawTextAt(FString::Printf(TEXT("x%.1f"), MapZoom), X0 + 70.f, Y0 - 32.f, 1.1f, FLinearColor(1.f, 0.85f, 0.2f));
	}
	const FString Help = TEXT("WHEEL - ZOOM    DRAG - MOVE    LMB - MARK    RMB - CLEAR    M - CLOSE");
	DrawTextAt(Help, X0 + Size - MeasureText(Help, 1.0f).X, Y0 - 32.f, 1.0f, FLinearColor(1.f, 1.f, 1.f, 0.7f));
	const float TimerW = FMath::Min(420.f, Size * 0.5f);
	DrawZoneTimer(X0 + (Size - TimerW) * 0.5f, Y0 + Size + 8.f, TimerW);
}

void ABR_HUD::DrawMinimap(const UBR_MatchFlowComponent* Flow)
{
	UTexture2D* Tex = MapTexture.LoadSynchronous();
	FVector Loc;
	float Yaw = 0.f;
	if (!Tex || !GetViewerLocation(Loc, Yaw))
	{
		return;
	}
	const float Size = FMath::Clamp(Canvas->ClipY * 0.24f, 170.f, 300.f);
	const float X0 = Canvas->ClipX - Size - 24.f;
	const float Y0 = Canvas->ClipY - Size - 28.f;
	const FBox2D Clip(FVector2D(X0, Y0), FVector2D(X0 + Size, Y0 + Size));
	const float SpanUV = MinimapWorldSpan / MapWorldSize;
	const FVector2D C = WorldToMapUV(Loc);
	const FVector2D UV0(FMath::Clamp(C.X - SpanUV * 0.5f, 0.0, 1.0 - SpanUV), FMath::Clamp(C.Y - SpanUV * 0.5f, 0.0, 1.0 - SpanUV));
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), X0 - 3.f, Y0 - 3.f, Size + 6.f, Size + 6.f);
	FCanvasTileItem Tile(FVector2D(X0, Y0), Tex->GetResource(), FVector2D(Size, Size), FVector2D(UV0.X, UV0.Y), FVector2D(UV0.X + SpanUV, UV0.Y + SpanUV), FLinearColor::White);
	Tile.BlendMode = SE_BLEND_Opaque;
	Canvas->DrawItem(Tile);
	auto ToScreen = [&](const FVector2D& UV) { return FVector2D(X0 + (UV.X - UV0.X) / SpanUV * Size, Y0 + (UV.Y - UV0.Y) / SpanUV * Size); };
	DrawZoneOnMap(UV0, SpanUV, X0, Y0, Size, true);
	DrawAreaLabels(UV0, SpanUV, X0, Y0, Size, 0.75f);
	if (Flow->bPlaneRouteValid && Flow->GetMatchPhase() <= EBR_MatchPhase::Drop)
	{
		DrawDashedLine(ToScreen(WorldToMapUV(Flow->PlaneRouteStart)), ToScreen(WorldToMapUV(Flow->PlaneRouteEnd)), Clip, 8.f, 6.f, FLinearColor::White, 2.5f);
	}
	const FVector2D Me = ToScreen(C);
	float AboveY = Y0 - 40.f;
	if (bHasMarker)
	{
		const FLinearColor Yellow(1.f, 0.85f, 0.2f);
		const FVector2D M = ToScreen(WorldToMapUV(MarkerLocation));
		DrawDashedLine(Me, M, Clip, 6.f, 5.f, FLinearColor(1.f, 0.85f, 0.2f, 0.9f), 2.f);
		const FVector2D Clamped(FMath::Clamp(M.X, X0 + 8.f, X0 + Size - 8.f), FMath::Clamp(M.Y, Y0 + 22.f, Y0 + Size - 2.f));
		DrawPin(Clamped, 7.f, Yellow);
	}
	DrawMarker(Me, Yaw, 9.f, FLinearColor(1.f, 0.85f, 0.2f));
	DrawTextAt(FString::Printf(TEXT("%d m"), FMath::RoundToInt(MinimapWorldSpan / 100.f)), X0 + 6.f, Y0 + Size - 22.f, 0.9f, FLinearColor(1.f, 1.f, 1.f, 0.8f));
	const float TimerH = DrawZoneTimer(X0, AboveY, Size);
	AboveY -= TimerH > 0.f ? 30.f : -6.f;
	if (bHasMarker)
	{
		DrawTextAt(FString::Printf(TEXT("MARKER  %s"), *FormatDistance(GetMarkerDistance())), X0, AboveY, 1.f, FLinearColor(1.f, 0.85f, 0.2f));
	}
}

void ABR_HUD::DrawHUD()
{
	Super::DrawHUD();
	if (!bDrawMatchCanvasHud || !Canvas)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
	const UBR_MatchFlowComponent* Flow = GS ? GS->MatchFlowComponent.Get() : nullptr;
	if (!Flow)
	{
		return;
	}

	if (Intro.IsValid() && !Intro->IsFinished())
	{
		DrawIntroOverlay();
		return;
	}

	const float TopY = Canvas->ClipY * 0.12f;
	const float Remaining = Flow->GetPhaseTimeRemaining();
	const FLinearColor White = FLinearColor::White;
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);

	APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const UBR_SkydiveComponent* Skydive = Pawn ? Pawn->FindComponentByClass<UBR_SkydiveComponent>() : nullptr;
	const bool bInPlane = Pawn && Cast<ABR_Aeroplane>(Pawn->GetAttachParentActor()) != nullptr;
	const EBR_MatchPhase Phase = Flow->GetMatchPhase();
	const UBR_SpectatorComponent* Spectator = Pawn ? Pawn->FindComponentByClass<UBR_SpectatorComponent>() : nullptr;
	const ABR_PlayerState* MyPS = PC ? PC->GetPlayerState<ABR_PlayerState>() : nullptr;
	const bool bNowSpectating = Phase < EBR_MatchPhase::PostMatch && ((Spectator && Spectator->bIsSpectating) || (MyPS && MyPS->bIsSpectating));
	if (bNowSpectating != bSpectating)
	{
		bSpectating = bNowSpectating;
		if (bSpectating && bInventoryOpen)
		{
			ToggleInventory();
		}
		UpdateMapCursor();
	}
	const APawn* Watched = bSpectating && PC ? Cast<APawn>(PC->GetViewTarget()) : nullptr;
	if (Watched == Pawn)
	{
		Watched = nullptr;
	}

	if (Phase >= EBR_MatchPhase::Plane && Phase < EBR_MatchPhase::PostMatch)
	{
		const bool bAutoMap = Phase == EBR_MatchPhase::Plane && PlanePhaseStartTime >= 0.f && World->GetTimeSeconds() - PlanePhaseStartTime < AutoMapOnPlaneSeconds;
		if (bMapOpen || bAutoMap)
		{
			DrawFullMap(Flow);
		}
		else
		{
			DrawWorldMarker();
			DrawMinimap(Flow);
			DrawZoneAnnouncement();
			FVector ViewLoc;
			float ViewYaw = 0.f;
			if (GetViewerLocation(ViewLoc, ViewYaw))
			{
				DrawCompass(ViewYaw);
			}
		}
	}
	else if (bMapOpen && Phase == EBR_MatchPhase::Lobby)
	{
		DrawFullMap(Flow);
	}

	switch (Phase)
	{
	case EBR_MatchPhase::Lobby:
		DrawLobby(Flow);
		break;
	case EBR_MatchPhase::PreMatch:
		DrawCenteredText(FString::Printf(TEXT("BOARDING THE PLANE IN %d"), FMath::CeilToInt(FMath::Max(0.f, Remaining))), TopY, 2.2f, Yellow);
		break;
	case EBR_MatchPhase::Plane:
		if (bInPlane)
		{
			DrawCenteredText(TEXT("PRESS F / SPACE TO JUMP"), Canvas->ClipY * 0.8f, 1.8f, Yellow);
			const UBR_SkydiveComponent* Dive = Pawn ? Pawn->FindComponentByClass<UBR_SkydiveComponent>() : nullptr;
			DrawCenteredText(FString::Printf(TEXT("G: %s     |     Auto jump in %s     |     M - MAP"),
				Dive && Dive->IsFollowingLeader() ? TEXT("FOLLOWING LEADER") : TEXT("FOLLOW LEADER"), *BR_FormatTime(Remaining)),
				Canvas->ClipY * 0.8f + 40.f, 1.1f, Dive && Dive->IsFollowingLeader() ? Yellow : White);
		}
		break;
	case EBR_MatchPhase::PostMatch:
	{
		const FString WinnerName = Flow->MatchWinner ? Flow->MatchWinner->GetPlayerName() : FString(TEXT("-"));
		DrawCenteredText(FString::Printf(TEXT("WINNER: %s"), *WinnerName), TopY, 2.2f, Yellow);
		DrawCenteredText(FString::Printf(TEXT("Next match in %d"), FMath::CeilToInt(FMath::Max(0.f, Remaining))), TopY + 55.f, 1.2f, White);
		break;
	}
	default:
		break;
	}

	if (Skydive && Skydive->bIsSkydiving && !bMapOpen)
	{
		const float Y = Canvas->ClipY * 0.8f;
		const int32 Kmh = FMath::RoundToInt(Pawn->GetVelocity().Size() * 0.036f);
		DrawCenteredText(FString::Printf(TEXT("ALTITUDE %d m     SPEED %d km/h"), FMath::RoundToInt(Skydive->GetHeightAboveGround() / 100.f), Kmh), Y, 1.6f, White);
		if (Skydive->GetSkydiveState() == EBR_SkydiveState::Freefall)
		{
			DrawCenteredText(TEXT("WASD: MOVE   |   LOOK DOWN: DIVE   |   SPACE: OPEN PARACHUTE"), Y + 40.f, 1.1f, Yellow);
		}
		else
		{
			DrawCenteredText(TEXT("W: DIVE FAST   |   NO KEY: GLIDE   |   S: SLOW DOWN   |   A / D: TURN"), Y + 40.f, 1.1f, Yellow);
		}
	}

	const UBR_SwimComponent* Swim = Pawn ? Pawn->FindComponentByClass<UBR_SwimComponent>() : nullptr;
	if (Swim && Swim->IsSwimming() && !bMapOpen)
	{
		const float Y = Canvas->ClipY * 0.84f;
		DrawCenteredText(TEXT("SPACE: SWIM UP   |   CTRL / C: DIVE   |   SHIFT: FAST SWIM"), Y, 1.05f, Yellow);
		const float BreathFrac = Swim->GetBreathFraction();
		if (Swim->IsUnderwater() || BreathFrac < 0.999f)
		{
			const float W = 260.f;
			const float X = FMath::RoundToFloat((Canvas->ClipX - W) * 0.5f);
			const FLinearColor BarColor = BreathFrac > 0.3f ? FLinearColor(0.35f, 0.8f, 1.f, 0.95f) : FLinearColor(1.f, 0.3f, 0.25f, 0.95f);
			DrawCenteredText(TEXT("OXYGEN"), Y - 44.f, 0.9f, White);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 2.f, Y - 20.f, W + 4.f, 10.f);
			DrawRect(BarColor, X, Y - 18.f, W * BreathFrac, 6.f);
		}
	}

	const bool bOnFoot = Pawn && !Pawn->IsA<ABR_Aircraft>() && !Pawn->IsA<ABR_Car>() && !(Skydive && Skydive->bIsSkydiving);
	if (bInventoryOpen && (!bOnFoot || bInPlane))
	{
		ToggleInventory();
	}
	if (bSpectating)
	{
		if (!bMapOpen)
		{
			if (Watched)
			{
				bSpectatorView = true;
				DrawWeaponHud(Watched);
				DrawSurvivalHud(Watched);
				bSpectatorView = false;
			}
			DrawSpectatorHud(Watched);
		}
	}
	else if (!bMapOpen && !bInPlane)
	{
		if (bInventoryOpen)
		{
			DrawInventory(Pawn);
		}
		else
		{
			DrawWeaponHud(Pawn);
			DrawAircraftHud(Pawn);
			if (bOnFoot)
			{
				DrawThrowableHud(Pawn);
			}
		}
		if (bOnFoot)
		{
			DrawSurvivalHud(Pawn);
		}
	}

	if (Phase >= EBR_MatchPhase::Plane && Phase < EBR_MatchPhase::PostMatch && !bMapOpen)
	{
		DrawTopRightStats();
		DrawKillFeed();
		if (!bInventoryOpen)
		{
			DrawTeamList();
		}
	}
}

void ABR_HUD::HandleKillFeed(FBR_KillEvent KillEvent)
{
	const APlayerState* Mine = GetOwningPlayerController() ? GetOwningPlayerController()->PlayerState : nullptr;
	FBRFeedLine& Line = KillFeed.AddDefaulted_GetRef();
	Line.Killer = KillEvent.Killer ? KillEvent.Killer->GetPlayerName() : FString(TEXT("ZONE"));
	Line.Victim = KillEvent.Victim ? KillEvent.Victim->GetPlayerName() : FString(TEXT("?"));
	Line.Weapon = KillEvent.WeaponId.IsNone() ? FString() : KillEvent.WeaponId.ToString();
	Line.bHeadshot = KillEvent.bHeadshot;
	Line.bMine = Mine && (KillEvent.Killer == Mine || KillEvent.Victim == Mine);
	Line.Time = GetWorld()->GetTimeSeconds();
	if (Mine && KillEvent.Killer == Mine && KillEvent.Victim != Mine)
	{
		LastKillNotice = Line.Weapon.IsEmpty() ? FString::Printf(TEXT("YOU KILLED  %s"), *Line.Victim.ToUpper())
			: FString::Printf(TEXT("YOU KILLED  %s  WITH  %s"), *Line.Victim.ToUpper(), *Line.Weapon.ToUpper());
		LastKillNoticeTime = Line.Time;
	}
	if (KillFeed.Num() > 6)
	{
		KillFeed.RemoveAt(0);
	}
}

void ABR_HUD::DrawTopRightStats()
{
	const ABR_GameState* GS = GetWorld()->GetGameState<ABR_GameState>();
	const ABR_PlayerState* MyPS = GetOwningPlayerController() ? GetOwningPlayerController()->GetPlayerState<ABR_PlayerState>() : nullptr;
	if (!GS)
	{
		return;
	}
	auto Box = [this](float Right, const FString& Number, const FString& Label, const FLinearColor& Color)
	{
		const FVector2D N = MeasureText(Number, 1.6f);
		const FVector2D L = MeasureText(Label, 0.85f);
		const float W = N.X + L.X + 30.f;
		const float X = Right - W;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), X, 18.f, W, 40.f);
		DrawTextAt(Number, X + 10.f, 18.f + (40.f - N.Y) * 0.5f, 1.6f, Color);
		DrawTextAt(Label, X + 20.f + N.X, 18.f + (40.f - L.Y) * 0.5f, 0.85f, FLinearColor(1.f, 1.f, 1.f, 0.7f));
		return W;
	};
	float Right = Canvas->ClipX - 24.f;
	Right -= Box(Right, FString::FromInt(MyPS ? MyPS->KillCount : 0), TEXT("KILLED"), FLinearColor(1.f, 0.85f, 0.2f)) + 6.f;
	Box(Right, FString::FromInt(GS->AlivePlayerCount), TEXT("ALIVE"), FLinearColor::White);

	const float Since = GetWorld()->GetTimeSeconds() - LastKillNoticeTime;
	if (Since < 3.f)
	{
		const float A = FMath::Clamp(FMath::Min(Since / 0.15f, (3.f - Since) / 0.5f), 0.f, 1.f);
		const float Y = Canvas->ClipY * 0.70f;
		const FVector2D S = MeasureText(LastKillNotice, 1.3f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f * A), (Canvas->ClipX - S.X) * 0.5f - 18.f, Y - 6.f, S.X + 36.f, S.Y + 12.f);
		DrawRect(FLinearColor(1.f, 0.3f, 0.25f, A), (Canvas->ClipX - S.X) * 0.5f - 18.f, Y - 6.f, 4.f, S.Y + 12.f);
		DrawCenteredText(LastKillNotice, Y, 1.3f, FLinearColor(1.f, 1.f, 1.f, A));
	}
}

void ABR_HUD::DrawKillFeed()
{
	ABR_GameState* GS = GetWorld()->GetGameState<ABR_GameState>();
	if (GS && !bKillFeedBound)
	{
		GS->OnKillFeed.AddDynamic(this, &ABR_HUD::HandleKillFeed);
		bKillFeedBound = true;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	KillFeed.RemoveAll([Now](const FBRFeedLine& L) { return Now - L.Time > 8.f; });
	float Y = 66.f;
	for (int32 i = KillFeed.Num() - 1; i >= 0; --i)
	{
		const FBRFeedLine& L = KillFeed[i];
		const float A = FMath::Clamp((8.f - (Now - L.Time)) / 1.f, 0.f, 1.f);
		const FString Mid = L.Weapon.IsEmpty() ? FString(TEXT("  >  ")) : FString::Printf(TEXT("  [%s]%s  "), *L.Weapon, L.bHeadshot ? TEXT(" HS") : TEXT(""));
		const FVector2D SK = MeasureText(L.Killer, 0.9f);
		const FVector2D SM = MeasureText(Mid, 0.8f);
		const FVector2D SV = MeasureText(L.Victim, 0.9f);
		const float W = SK.X + SM.X + SV.X + 20.f;
		const float X = Canvas->ClipX - 24.f - W;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.4f * A), X, Y, W, 26.f);
		const FLinearColor Name = L.bMine ? FLinearColor(1.f, 0.85f, 0.2f, A) : FLinearColor(1.f, 1.f, 1.f, A);
		DrawTextAt(L.Killer, X + 10.f, Y + 3.f, 0.9f, Name);
		DrawTextAt(Mid, X + 10.f + SK.X, Y + 5.f, 0.8f, FLinearColor(1.f, 0.4f, 0.35f, A));
		DrawTextAt(L.Victim, X + 10.f + SK.X + SM.X, Y + 3.f, 0.9f, FLinearColor(0.75f, 0.75f, 0.75f, A));
		Y += 30.f;
	}
}

void ABR_HUD::DrawTeamList()
{
	const ABR_GameState* GS = GetWorld()->GetGameState<ABR_GameState>();
	APlayerController* PC = GetOwningPlayerController();
	ABR_PlayerState* MyPS = PC ? PC->GetPlayerState<ABR_PlayerState>() : nullptr;
	if (!GS || !MyPS || !GS->TeamManagerComponent)
	{
		return;
	}
	TArray<APlayerState*> Team;
	Team.Add(MyPS);
	for (APlayerState* PS : GS->TeamManagerComponent->GetTeammates(MyPS))
	{
		Team.AddUnique(PS);
	}
	static const FLinearColor Colors[5] = { FLinearColor(1.f, 0.85f, 0.2f), FLinearColor(1.f, 0.5f, 0.15f), FLinearColor(0.35f, 0.65f, 1.f), FLinearColor(0.4f, 0.9f, 0.4f), FLinearColor(0.9f, 0.4f, 0.9f) };
	const float RowH = 42.f;
	float Y = Canvas->ClipY - 36.f - RowH * Team.Num();
	DrawTextAt(TEXT("SQUAD"), 24.f, Y - 25.f, 0.75f, FLinearColor(1.f, 0.85f, 0.2f, 0.9f));
	DrawRect(FLinearColor(1.f, 0.85f, 0.2f, 0.65f), 24.f, Y - 7.f, 250.f, 2.f);
	for (int32 i = 0; i < Team.Num(); ++i, Y += RowH)
	{
		const ABR_PlayerState* PS = Cast<ABR_PlayerState>(Team[i]);
		if (!PS)
		{
			continue;
		}
		const APawn* P = PS->GetPawn();
		const UBR_DamageReceiverComponent* R = P ? P->FindComponentByClass<UBR_DamageReceiverComponent>() : nullptr;
		const bool bDead = PS->bIsEliminated;
		const bool bKnocked = R && R->bIsKnocked;
		const float Frac = bDead ? 0.f : (R ? FMath::Clamp(R->GetHealth() / FMath::Max(1.f, R->MaxHealth), 0.f, 1.f) : 1.f);
		const float ShieldFrac = bDead ? 0.f : (R ? FMath::Clamp(R->GetShield() / FMath::Max(1.f, R->MaxShield), 0.f, 1.f) : 0.f);
		const float X = 24.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.4f), X, Y, 250.f, RowH - 6.f);
		DrawRect(bDead ? FLinearColor(0.4f, 0.4f, 0.4f) : Colors[i % 5], X, Y, 26.f, RowH - 6.f);
		DrawTextAt(FString::FromInt(i + 1), X + 8.f, Y + 7.f, 0.9f, FLinearColor(0.05f, 0.05f, 0.05f));
		DrawTextAt(PS->GetPlayerName(), X + 34.f, Y + 2.f, 0.85f, bDead ? FLinearColor(0.6f, 0.6f, 0.6f) : FLinearColor::White);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f), X + 34.f, Y + RowH - 18.f, 206.f, 4.f);
		const FLinearColor HpColor = bKnocked || Frac < 0.25f ? FLinearColor(1.f, 0.3f, 0.25f) : FLinearColor(0.95f, 0.95f, 0.95f);
		DrawRect(HpColor, X + 34.f, Y + RowH - 18.f, 206.f * Frac, 4.f);
		if (ShieldFrac > 0.f)
		{
			DrawRect(FLinearColor(0.25f, 0.7f, 1.f, 0.85f), X + 34.f, Y + RowH - 11.f, 206.f * ShieldFrac, 3.f);
		}
		if (bDead || bKnocked)
		{
			DrawTextAt(bDead ? TEXT("DEAD") : TEXT("KNOCKED"), X + 250.f - MeasureText(bDead ? TEXT("DEAD") : TEXT("KNOCKED"), 0.65f).X - 8.f, Y + 4.f, 0.65f, FLinearColor(1.f, 0.35f, 0.3f));
		}
	}
}
