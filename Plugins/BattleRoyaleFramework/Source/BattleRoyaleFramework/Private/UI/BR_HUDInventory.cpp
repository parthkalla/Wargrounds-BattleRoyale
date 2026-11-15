#include "UI/BR_HUD.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Items/BR_BackpackComponent.h"
#include "Items/BR_ItemPickup.h"
#include "Items/BR_ItemTypes.h"
#include "Weapons/BR_ArsenalComponent.h"
#include "Weapons/BR_GunTypes.h"
#include "Weapons/BR_WeaponPickup.h"
#include "Weapons/BR_Grenade.h"
#include "Weapons/BR_ThrowableComponent.h"

namespace BRInvUI
{
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const FLinearColor Panel(0.f, 0.f, 0.f, 0.55f);
	const FLinearColor Row(0.08f, 0.09f, 0.1f, 0.72f);
	const FLinearColor RowHover(0.3f, 0.3f, 0.3f, 0.75f);
	const FLinearColor Dim(1.f, 1.f, 1.f, 0.55f);
	const float VicinityRadius = 320.f;

	FLinearColor LevelColor(int32 Level)
	{
		switch (Level)
		{
		case 1: return FLinearColor(0.85f, 0.85f, 0.85f);
		case 2: return FLinearColor(0.35f, 0.65f, 1.f);
		case 3: return FLinearColor(0.75f, 0.45f, 1.f);
		default: return FLinearColor(1.f, 1.f, 1.f, 0.3f);
		}
	}

	FLinearColor DurabilityColor(float Frac)
	{
		return Frac > 0.6f ? FLinearColor(1.f, 1.f, 1.f) : (Frac > 0.3f ? FLinearColor(1.f, 0.8f, 0.2f) : FLinearColor(1.f, 0.3f, 0.25f));
	}

	FSoftObjectPath GunIcon(const FBR_GunSpec& Spec)
	{
		const FString Id = Spec.Id.ToString();
		if (Id.Contains(TEXT("AK")))
		{
			return FSoftObjectPath(TEXT("/Game/Assets/Icons/Weapons/icon_weapon_AK47.icon_weapon_AK47"));
		}
		if (Id.Contains(TEXT("M4")) || Id.Contains(TEXT("416")))
		{
			return FSoftObjectPath(TEXT("/Game/Assets/Icons/Weapons/icon_weapon_HK416.icon_weapon_HK416"));
		}
		if (Id.Contains(TEXT("AWM")))
		{
			return FSoftObjectPath(TEXT("/Game/Assets/Icons/Weapons/icon_weapon_AWM.icon_weapon_AWM"));
		}
		return FSoftObjectPath();
	}

	bool Inside(float MX, float MY, float X, float Y, float W, float H)
	{
		return MX >= X && MX < X + W && MY >= Y && MY < Y + H;
	}
}

void ABR_HUD::ToggleInventory()
{
	bInventoryOpen = !bInventoryOpen;
	if (bInventoryOpen)
	{
		bMapOpen = false;
	}
	else
	{
		bInventoryDragging = false;
		InventoryDragItem = INDEX_NONE;
	}
	if (const APlayerController* PC = GetOwningPlayerController())
	{
		if (const APawn* Pawn = PC->GetPawn())
		{
			if (UBR_BackpackComponent* Bag = Pawn->FindComponentByClass<UBR_BackpackComponent>())
			{
				Bag->SetInventoryOpen(bInventoryOpen);
			}
		}
	}
	UpdateMapCursor();
}

bool ABR_HUD::DrawIcon(const FSoftObjectPath& Path, float X, float Y, float W, float H, const FLinearColor& Tint)
{
	if (Path.IsNull())
	{
		return false;
	}
	const FName Key(*Path.ToString());
	TObjectPtr<UTexture2D>* Found = IconCache.Find(Key);
	UTexture2D* Tex = Found ? Found->Get() : nullptr;
	if (!Found)
	{
		Tex = Cast<UTexture2D>(Path.TryLoad());
		IconCache.Add(Key, Tex);
	}
	if (!Tex)
	{
		return false;
	}
	const float TW = FMath::Max(1, Tex->GetSizeX());
	const float TH = FMath::Max(1, Tex->GetSizeY());
	const float Fit = FMath::Min(W / TW, H / TH);
	const float DW = TW * Fit;
	const float DH = TH * Fit;
	DrawTexture(Tex, X + (W - DW) * 0.5f, Y + (H - DH) * 0.5f, DW, DH, 0.f, 0.f, 1.f, 1.f, Tint, BLEND_Translucent);
	return true;
}

bool ABR_HUD::IsItemFocusPreferred(const APawn* Pawn) const
{
	const UBR_BackpackComponent* Bag = Pawn ? Pawn->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
	const ABR_ItemPickup* Item = Bag ? Bag->GetFocusedItem() : nullptr;
	if (!Item)
	{
		return false;
	}
	const UBR_ArsenalComponent* Arsenal = Pawn->FindComponentByClass<UBR_ArsenalComponent>();
	const ABR_WeaponPickup* Gun = Arsenal ? Arsenal->GetFocusedPickup() : nullptr;
	return !Gun || Bag->GetFocusDistance() < FVector::Dist(Gun->GetActorLocation(), Pawn->GetActorLocation());
}

void ABR_HUD::DrawSurvivalHud(const APawn* Pawn)
{
	using namespace BRInvUI;
	if (!Pawn || !Canvas)
	{
		return;
	}
	const UBR_DamageReceiverComponent* Receiver = Pawn->FindComponentByClass<UBR_DamageReceiverComponent>();
	const UBR_BackpackComponent* Bag = Pawn->FindComponentByClass<UBR_BackpackComponent>();
	if (!Receiver)
	{
		return;
	}
	const float CX = FMath::RoundToFloat(Canvas->ClipX * 0.5f);
	const float CY = FMath::RoundToFloat(Canvas->ClipY * 0.5f);

	// Health bar, bottom centre (PUBG style) with the boost meter above it.
	const float BarW = 460.f;
	const float BarH = 14.f;
	const float BarX = CX - BarW * 0.5f;
	const float BarY = Canvas->ClipY - 46.f;
	const float HpFrac = FMath::Clamp(Receiver->GetHealth() / FMath::Max(1.f, Receiver->MaxHealth), 0.f, 1.f);
	FLinearColor HpColor = FLinearColor(0.95f, 0.95f, 0.95f, 0.9f);
	if (Receiver->bIsKnocked || HpFrac < 0.25f)
	{
		HpColor = FLinearColor(1.f, 0.25f, 0.2f, 0.9f);
	}
	else if (HpFrac < 0.75f)
	{
		HpColor = FLinearColor(1.f, 0.75f, 0.6f, 0.9f);
	}
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), BarX - 2.f, BarY - 2.f, BarW + 4.f, BarH + 4.f);
	DrawRect(HpColor, BarX, BarY, BarW * HpFrac, BarH);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.35f), BarX + BarW * 0.75f, BarY, 1.f, BarH);
	DrawTextAt(FString::Printf(TEXT("%d"), FMath::CeilToInt(Receiver->GetHealth())), BarX + BarW - 34.f, BarY - 30.f, 0.8f, FLinearColor(1.f, 1.f, 1.f, 0.8f));

	if (Bag)
	{
		// Boost: PUBG's four segments (20 / 40 / 30 / 10).
		const float Boost = Bag->GetBoost();
		const float Segs[4][2] = { {0.f, 20.f}, {20.f, 60.f}, {60.f, 90.f}, {90.f, 100.f} };
		const float BoostY = BarY - 10.f;
		for (int32 i = 0; i < 4; ++i)
		{
			const float S0 = Segs[i][0];
			const float S1 = Segs[i][1];
			const float SX = BarX + BarW * S0 / 100.f + (i > 0 ? 2.f : 0.f);
			const float SW = BarW * (S1 - S0) / 100.f - (i > 0 ? 2.f : 0.f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), SX, BoostY, SW, 5.f);
			const float Fill = FMath::Clamp((Boost - S0) / (S1 - S0), 0.f, 1.f);
			if (Fill > 0.f)
			{
				DrawRect(FLinearColor(1.f, 0.6f, 0.1f, 0.95f), SX, BoostY, SW * Fill, 5.f);
			}
		}

		// Equipment icons to the left of the bar.
		const EBR_ItemKind Kinds[3] = { EBR_ItemKind::Helmet, EBR_ItemKind::Vest, EBR_ItemKind::Backpack };
		float IX = BarX - 3.f * 46.f - 10.f;
		for (int32 i = 0; i < 3; ++i, IX += 46.f)
		{
			const int32 Level = Bag->GetLevel(Kinds[i]);
			if (Level <= 0)
			{
				continue;
			}
			const float IY = BarY - 26.f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), IX, IY, 40.f, 40.f);
			const FBR_ItemSpec* Spec = BRItems::Get(BRItems::Equipment(Kinds[i], Level));
			const FLinearColor Tint = Kinds[i] == EBR_ItemKind::Backpack ? FLinearColor::White : DurabilityColor(Bag->GetDurabilityFraction(Kinds[i]));
			if (!Spec || !DrawIcon(Spec->Icon, IX + 3.f, IY + 3.f, 34.f, 34.f, Tint))
			{
				DrawTextAt(BRItems::KindLabel(Kinds[i]), IX + 3.f, IY + 12.f, 0.6f, Tint);
			}
			DrawRect(LevelColor(Level), IX, IY + 38.f, 40.f, 2.f);
			DrawTextAt(FString::FromInt(Level), IX + 30.f, IY + 1.f, 0.65f, LevelColor(Level));
		}

		if (bSpectatorView)
		{
			return;
		}

		// Quick-use hints (7 8 9 0) to the right of the bar.
		static const TCHAR* QuickIds[4] = { TEXT("Bandage"), TEXT("FirstAid"), TEXT("MedKit"), nullptr };
		static const TCHAR* BoostIds[3] = { TEXT("EnergyDrink"), TEXT("Painkiller"), TEXT("Adrenaline") };
		float QX = BarX + BarW + 14.f;
		for (int32 i = 0; i < 4; ++i)
		{
			int32 Item = INDEX_NONE;
			int32 Count = 0;
			if (QuickIds[i])
			{
				Item = BRItems::IndexOf(FName(QuickIds[i]));
				Count = Bag->CountItem(Item);
			}
			else
			{
				for (const TCHAR* Id : BoostIds)
				{
					const int32 Candidate = BRItems::IndexOf(FName(Id));
					if (Bag->CountItem(Candidate) > 0)
					{
						Item = Candidate;
						Count = Bag->CountItem(Candidate);
						break;
					}
				}
			}
			const FBR_ItemSpec* Spec = BRItems::Get(Item);
			if (!Spec || Count <= 0)
			{
				continue;
			}
			const float QY = BarY - 26.f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), QX, QY, 40.f, 40.f);
			if (!DrawIcon(Spec->Icon, QX + 4.f, QY + 4.f, 32.f, 32.f))
			{
				DrawRect(Spec->Color, QX + 8.f, QY + 8.f, 24.f, 24.f);
			}
			DrawTextAt(FString::FromInt(i == 3 ? 0 : i + 7), QX + 2.f, QY, 0.6f, Yellow);
			DrawTextAt(FString::FromInt(Count), QX + 26.f, QY + 24.f, 0.6f, FLinearColor::White);
			QX += 46.f;
		}

		// Item use progress.
		if (const FBR_ItemSpec* Using = BRItems::Get(Bag->GetUsingItem()))
		{
			const float W = 220.f;
			const float Y = CY + 28.f;
			const float Left = Using->UseTime * (1.f - Bag->GetUseProgress());
			DrawCenteredText(FString::Printf(TEXT("USING %s   %.1fs"), *Using->DisplayName.ToUpper(), Left), Y, 1.f, Yellow);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), CX - W * 0.5f - 2.f, Y + 26.f, W + 4.f, 8.f);
			DrawRect(Yellow, CX - W * 0.5f, Y + 28.f, W * Bag->GetUseProgress(), 4.f);
		}

		// Item pickup prompt.
		if (!bInventoryOpen && IsItemFocusPreferred(Pawn))
		{
			const ABR_ItemPickup* Item = Bag->GetFocusedItem();
			if (const FBR_ItemSpec* Spec = BRItems::Get(Item->GetItem()))
			{
				FString Prompt;
				FString Sub;
				FLinearColor Color = Yellow;
				if (Spec->IsEquipment())
				{
					Prompt = FString::Printf(TEXT("[F]  EQUIP  %s"), *Spec->DisplayName);
					const int32 Current = Bag->GetLevel(Spec->Kind);
					Sub = Current > 0 ? FString::Printf(TEXT("%s   |   Lv.%d  (wearing Lv.%d)"), BRItems::KindLabel(Spec->Kind), Spec->Level, Current)
						: FString::Printf(TEXT("%s   |   Lv.%d"), BRItems::KindLabel(Spec->Kind), Spec->Level);
				}
				else
				{
					const int32 Room = Bag->RoomFor(Item->GetItem());
					Prompt = Item->GetCount() > 1 ? FString::Printf(TEXT("[F]  PICK UP  %s  x%d"), *Spec->DisplayName, Item->GetCount())
						: FString::Printf(TEXT("[F]  PICK UP  %s"), *Spec->DisplayName);
					Sub = Room <= 0 ? FString(TEXT("BACKPACK FULL"))
						: FString::Printf(TEXT("%s   |   %.0f / %.0f"), BRItems::KindLabel(Spec->Kind), Bag->GetWeight(), Bag->GetCapacity());
					if (Room <= 0)
					{
						Color = FLinearColor(1.f, 0.35f, 0.3f);
					}
				}
				const float W = FMath::Max(MeasureText(Prompt, 1.4f).X, MeasureText(Sub, 1.f).X) + 90.f;
				const float Y = FMath::RoundToFloat(Canvas->ClipY * 0.62f);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), CX - W * 0.5f, Y - 8.f, W, 70.f);
				DrawRect(Color, CX - W * 0.5f, Y - 8.f, 4.f, 70.f);
				if (!DrawIcon(Spec->Icon, CX - W * 0.5f + 12.f, Y - 1.f, 56.f, 56.f))
				{
					DrawRect(Spec->Color, CX - W * 0.5f + 20.f, Y + 8.f, 40.f, 40.f);
				}
				DrawTextAt(Prompt, CX - W * 0.5f + 78.f, Y, 1.4f, Color);
				DrawTextAt(Sub, CX - W * 0.5f + 78.f, Y + 34.f, 1.f, FLinearColor::White);
			}
		}
	}

	if (Bag && !bInventoryOpen && !bSpectatorView)
	{
		DrawTextAt(TEXT("[TAB] INVENTORY"), BarX, BarY + BarH + 6.f, 0.65f, Dim);
	}
}

void ABR_HUD::DrawInventory(const APawn* Pawn)
{
	using namespace BRInvUI;
	UBR_BackpackComponent* Bag = Pawn ? Pawn->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
	UBR_ArsenalComponent* Arsenal = Pawn ? Pawn->FindComponentByClass<UBR_ArsenalComponent>() : nullptr;
	APlayerController* PC = GetOwningPlayerController();
	if (!Bag || !Canvas || !PC)
	{
		return;
	}
	const float SW = Canvas->ClipX;
	const float SH = Canvas->ClipY;
	float MX = -1.f, MY = -1.f;
	PC->GetMousePosition(MX, MY);
	const bool bLeft = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	const bool bLeftReleased = PC->WasInputKeyJustReleased(EKeys::LeftMouseButton);
	const bool bRight = PC->WasInputKeyJustPressed(EKeys::RightMouseButton);
	const bool bShift = PC->IsInputKeyDown(EKeys::LeftShift);

	// Full-screen loadout surface: keep the world only as a faint backdrop so
	// the inventory reads as a dedicated screen rather than a HUD tint.
	DrawRect(FLinearColor(0.008f, 0.012f, 0.018f, 0.94f), 0.f, 0.f, SW, SH);
	DrawRect(FLinearColor(0.08f, 0.12f, 0.15f, 0.92f), 0.f, 0.f, SW, 74.f);
	DrawRect(Yellow, 0.f, 72.f, SW, 2.f);
	DrawTextAt(TEXT("INVENTORY"), 40.f, 14.f, 1.65f, FLinearColor::White);
	DrawTextAt(TEXT("LOADOUT  /  BACKPACK"), 40.f, 48.f, 0.7f, FLinearColor(1.f, 0.85f, 0.2f, 0.85f));
	const FString Help = TEXT("DRAG ATTACHMENTS TO WEAPONS     LMB: USE / EQUIP     RMB: DROP / REMOVE     TAB: CLOSE");
	DrawTextAt(Help, SW - 40.f - MeasureText(Help, 0.8f).X, 27.f, 0.8f, Dim);

	const float Top = 112.f;
	const float RowH = 50.f;
	const float RowGap = 4.f;
	const float Bottom = SH - 60.f;
	DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, 0.75f), 28.f, 84.f, SW * 0.21f, SH - 128.f);
	DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, 0.75f), SW * 0.23f, 84.f, SW * 0.27f, SH - 128.f);
	DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, 0.75f), SW * 0.52f, 84.f, SW * 0.46f, SH - 128.f);

	// ---- Vicinity ----
	const float VX = 40.f;
	const float VW = FMath::Min(380.f, SW * 0.24f);
	DrawTextAt(TEXT("VICINITY"), VX, Top - 30.f, 1.f, Yellow);
	DrawRect(Yellow, VX, Top - 6.f, VW, 2.f);
	struct FNear
	{
		float Dist = 0.f;
		ABR_ItemPickup* Item = nullptr;
		ABR_WeaponPickup* Gun = nullptr;
	};
	TArray<FNear> Nearby;
	const FVector PawnLoc = Pawn->GetActorLocation();
	for (TActorIterator<ABR_ItemPickup> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist(It->GetActorLocation(), PawnLoc);
		if (D < VicinityRadius && It->GetCount() > 0)
		{
			Nearby.Add({ D, *It, nullptr });
		}
	}
	for (TActorIterator<ABR_WeaponPickup> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist(It->GetActorLocation(), PawnLoc);
		if (D < VicinityRadius)
		{
			Nearby.Add({ D, nullptr, *It });
		}
	}
	Nearby.Sort([](const FNear& A, const FNear& B) { return A.Dist < B.Dist; });
	float Y = Top + 4.f;
	for (const FNear& N : Nearby)
	{
		if (Y + RowH > Bottom)
		{
			break;
		}
		const bool bHover = Inside(MX, MY, VX, Y, VW, RowH);
		DrawRect(bHover ? RowHover : Row, VX, Y, VW, RowH);
		if (N.Item)
		{
			const FBR_ItemSpec* Spec = BRItems::Get(N.Item->GetItem());
			if (Spec)
			{
				if (!DrawIcon(Spec->Icon, VX + 5.f, Y + 5.f, 40.f, 40.f))
				{
					DrawRect(Spec->Color, VX + 10.f, Y + 10.f, 30.f, 30.f);
				}
				DrawTextAt(Spec->DisplayName, VX + 56.f, Y + 6.f, 0.95f, Spec->IsEquipment() ? LevelColor(Spec->Level) : FLinearColor::White);
				DrawTextAt(BRItems::KindLabel(Spec->Kind), VX + 56.f, Y + 28.f, 0.65f, Dim);
				if (!Spec->IsEquipment())
				{
					const FString Count = FString::FromInt(N.Item->GetCount());
					DrawTextAt(Count, VX + VW - 14.f - MeasureText(Count, 1.f).X, Y + 14.f, 1.f, FLinearColor::White);
				}
				if (bHover && bLeft)
				{
					Bag->RequestPickup(N.Item);
				}
			}
		}
		else if (const FBR_GunSpec* Spec = BRGuns::Get(N.Gun->GetGunIndex()))
		{
			if (!DrawIcon(GunIcon(*Spec), VX + 5.f, Y + 5.f, 80.f, 40.f))
			{
				DrawTextAt(BRGuns::ClassLabel(Spec->Class), VX + 10.f, Y + 16.f, 0.7f, Yellow);
			}
			DrawTextAt(Spec->DisplayName, VX + 96.f, Y + 6.f, 0.95f, Yellow);
			DrawTextAt(FString::Printf(TEXT("%s   %d rds"), BRGuns::ClassLabel(Spec->Class), N.Gun->GetMag()), VX + 96.f, Y + 28.f, 0.65f, Dim);
			if (bHover && bLeft && Arsenal)
			{
				Arsenal->RequestPickup(N.Gun);
			}
		}
		Y += RowH + RowGap;
	}
	if (Nearby.Num() == 0)
	{
		DrawTextAt(TEXT("Nothing nearby"), VX + 10.f, Top + 14.f, 0.85f, Dim);
	}

	// ---- Backpack ----
	const float BX = VX + VW + 30.f;
	const float BW = FMath::Min(400.f, SW * 0.25f);
	const int32 BagLevel = Bag->GetLevel(EBR_ItemKind::Backpack);
	DrawTextAt(BagLevel > 0 ? FString::Printf(TEXT("BACKPACK  Lv.%d"), BagLevel) : FString(TEXT("POCKETS")), BX, Top - 30.f, 1.f, Yellow);
	const float Weight = Bag->GetWeight();
	const float Capacity = FMath::Max(1.f, Bag->GetCapacity());
	const FString Cap = FString::Printf(TEXT("%.0f / %.0f"), Weight, Capacity);
	DrawTextAt(Cap, BX + BW - MeasureText(Cap, 0.8f).X, Top - 28.f, 0.8f, FLinearColor::White);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f), BX, Top - 6.f, BW, 4.f);
	DrawRect(Weight / Capacity > 0.9f ? FLinearColor(1.f, 0.35f, 0.3f) : Yellow, BX, Top - 6.f, BW * FMath::Clamp(Weight / Capacity, 0.f, 1.f), 4.f);
	Y = Top + 4.f;
	// RequestUse/RequestDrop can immediately change Bag->Items. Iterate over a
	// snapshot so a click cannot invalidate the ranged-for iterator and crash
	// the HUD (the log showed Array.h:375 here).
	const TArray<FBR_ItemStack> ItemSnapshot = Bag->Items;
	for (const FBR_ItemStack& Stack : ItemSnapshot)
	{
		const FBR_ItemSpec* Spec = BRItems::Get(Stack.Item);
		if (!Spec || Stack.Count <= 0 || Y + RowH > Bottom)
		{
			continue;
		}
		const bool bHover = Inside(MX, MY, BX, Y, BW, RowH);
		DrawRect(bHover ? RowHover : Row, BX, Y, BW, RowH);
		if (Bag->GetUsingItem() == Stack.Item)
		{
			DrawRect(FLinearColor(1.f, 0.85f, 0.2f, 0.25f), BX, Y, BW * Bag->GetUseProgress(), RowH);
		}
		if (!DrawIcon(Spec->Icon, BX + 5.f, Y + 5.f, 40.f, 40.f))
		{
			DrawRect(Spec->Color, BX + 10.f, Y + 10.f, 30.f, 30.f);
		}
		DrawTextAt(Spec->DisplayName, BX + 56.f, Y + 6.f, 0.95f, FLinearColor::White);
		DrawTextAt(Spec->IsUsable() ? FString::Printf(TEXT("%s   %.0fs"), BRItems::KindLabel(Spec->Kind), Spec->UseTime) : FString(BRItems::KindLabel(Spec->Kind)), BX + 56.f, Y + 28.f, 0.65f, Dim);
		const FString Count = FString::FromInt(Stack.Count);
		DrawTextAt(Count, BX + BW - 14.f - MeasureText(Count, 1.f).X, Y + 14.f, 1.f, FLinearColor::White);
		if (bHover && bLeft && Spec->IsAttachment())
		{
			bInventoryDragging = true;
			InventoryDragItem = Stack.Item;
		}
		else if (bHover && bLeft && Spec->IsUsable())
		{
			Bag->RequestUse(Stack.Item);
		}
		else if (bHover && bRight)
		{
			Bag->RequestDrop(Stack.Item, bShift ? FMath::Max(1, Stack.Count / 2) : Stack.Count);
		}
		Y += RowH + RowGap;
	}
	if (Bag->Items.Num() == 0)
	{
		DrawTextAt(TEXT("Empty"), BX + 10.f, Top + 14.f, 0.85f, Dim);
	}

	// ---- Equipment + weapons ----
	const float EW = FMath::Min(540.f, SW - (BX + BW + 60.f));
	const float EX = SW - 40.f - EW;
	DrawTextAt(TEXT("EQUIPMENT"), EX, Top - 30.f, 1.f, Yellow);
	DrawRect(Yellow, EX, Top - 6.f, EW, 2.f);
	const EBR_ItemKind Kinds[3] = { EBR_ItemKind::Helmet, EBR_ItemKind::Vest, EBR_ItemKind::Backpack };
	const float BoxGap = 12.f;
	const float Box = (EW - BoxGap * 2.f) / 3.f;
	for (int32 i = 0; i < 3; ++i)
	{
		const float X = EX + i * (Box + BoxGap);
		const float BY = Top + 4.f;
		const int32 Level = Bag->GetLevel(Kinds[i]);
		const bool bHover = Inside(MX, MY, X, BY, Box, Box);
		DrawRect(bHover && Level > 0 ? RowHover : Row, X, BY, Box, Box);
		DrawRect(LevelColor(Level), X, BY + Box - 3.f, Box, 3.f);
		DrawTextAt(BRItems::KindLabel(Kinds[i]), X + 8.f, BY + 6.f, 0.7f, Dim);
		if (Level <= 0)
		{
			DrawTextAt(TEXT("NONE"), X + Box * 0.5f - MeasureText(TEXT("NONE"), 0.8f).X * 0.5f, BY + Box * 0.5f - 10.f, 0.8f, FLinearColor(1.f, 1.f, 1.f, 0.3f));
			continue;
		}
		const FBR_ItemSpec* Spec = BRItems::Get(BRItems::Equipment(Kinds[i], Level));
		if (Spec && !DrawIcon(Spec->Icon, X + Box * 0.18f, BY + Box * 0.18f, Box * 0.64f, Box * 0.64f))
		{
			DrawRect(Spec->Color, X + Box * 0.3f, BY + Box * 0.3f, Box * 0.4f, Box * 0.4f);
		}
		DrawTextAt(FString::Printf(TEXT("Lv.%d"), Level), X + Box - 42.f, BY + 6.f, 0.8f, LevelColor(Level));
		if (Kinds[i] != EBR_ItemKind::Backpack)
		{
			const float Frac = Bag->GetDurabilityFraction(Kinds[i]);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X + 8.f, BY + Box - 14.f, Box - 16.f, 5.f);
			DrawRect(DurabilityColor(Frac), X + 8.f, BY + Box - 14.f, (Box - 16.f) * Frac, 5.f);
		}
		if (bHover && bRight)
		{
			Bag->RequestDropEquipment(Kinds[i]);
		}
	}

	if (Arsenal)
	{
		float WY = Top + Box + 30.f;
		const float WH = FMath::Min(154.f, (Bottom - WY - 2.f * 10.f) / 3.f);
		for (int32 S = 0; S < UBR_ArsenalComponent::NumSlots; ++S, WY += WH + 10.f)
		{
			const FBR_GunSlot& Slot = Arsenal->GetSlot(S);
			const FBR_GunSpec* Spec = BRGuns::Get(Slot.Gun);
			const bool bActive = Arsenal->IsArmed() && Arsenal->GetActiveSlot() == S;
			const bool bHover = Inside(MX, MY, EX, WY, EW, WH);
			DrawRect(bHover && Spec ? RowHover : Row, EX, WY, EW, WH);
			if (bActive)
			{
				DrawRect(Yellow, EX, WY, 4.f, WH);
			}
			DrawTextAt(FString::FromInt(S + 1), EX + 12.f, WY + 8.f, 1.f, Dim);
			if (!Spec)
			{
				DrawTextAt(S == UBR_ArsenalComponent::PistolSlot ? TEXT("PISTOL SLOT") : TEXT("PRIMARY SLOT"), EX + 40.f, WY + WH * 0.5f - 10.f, 0.85f, FLinearColor(1.f, 1.f, 1.f, 0.3f));
				continue;
			}
			DrawIcon(GunIcon(*Spec), EX + EW - 20.f - WH * 2.4f, WY + 8.f, WH * 2.4f, WH - 16.f, FLinearColor(1.f, 1.f, 1.f, 0.9f));
			DrawTextAt(Spec->DisplayName, EX + 40.f, WY + 8.f, 1.15f, bActive ? Yellow : FLinearColor::White);
			const FBR_ItemSpec* AmmoSpec = BRItems::Get(BRItems::IndexOf(Spec->Ammo));
			DrawTextAt(FString::Printf(TEXT("%s   |   %s"), BRGuns::ClassLabel(Spec->Class), AmmoSpec ? *AmmoSpec->DisplayName : TEXT("-")), EX + 40.f, WY + 38.f, 0.7f, Dim);
			DrawTextAt(FString::Printf(TEXT("%d / %d"), Slot.Mag, Slot.Reserve), EX + 40.f, WY + WH - 30.f, 1.f, FLinearColor::White);

			static const EBR_AttachSlot AttachSlots[3] = { EBR_AttachSlot::Sight, EBR_AttachSlot::Muzzle, EBR_AttachSlot::Grip };
			static const TCHAR* AttachLabels[3] = { TEXT("SCOPE"), TEXT("MUZZLE"), TEXT("GRIP") };
			const float AttachSize = 46.f;
			const float AttachGap = 7.f;
			const float AttachX = EX + EW - (AttachSize * 3.f + AttachGap * 2.f) - 12.f;
			const float AttachY = WY + WH - AttachSize - 7.f;
			for (int32 A = 0; A < 3; ++A)
			{
				const float AX = AttachX + A * (AttachSize + AttachGap);
				const bool bAttachHover = Inside(MX, MY, AX, AttachY, AttachSize, AttachSize);
				const int32 Fitted = Arsenal->GetFittedAttachmentForSlot(S, AttachSlots[A]);
				const FBR_ItemSpec* AttachSpec = BRItems::Get(Fitted);
				DrawRect(bAttachHover ? RowHover : FLinearColor(0.f, 0.f, 0.f, 0.35f), AX, AttachY, AttachSize, AttachSize);
				DrawRect(bAttachHover ? Yellow : FLinearColor(1.f, 1.f, 1.f, 0.2f), AX, AttachY, AttachSize, 1.f);
				if (AttachSpec)
				{
					if (!DrawIcon(AttachSpec->Icon, AX + 3.f, AttachY + 3.f, AttachSize - 6.f, AttachSize - 6.f))
					{
						DrawTextAt(AttachSpec->DisplayName.Left(1), AX + 14.f, AttachY + 10.f, 0.8f, Yellow);
					}
				}
				else
				{
					DrawTextAt(AttachLabels[A], AX + 3.f, AttachY + 17.f, 0.52f, FLinearColor(1.f, 1.f, 1.f, 0.45f));
				}
				if (bAttachHover && bRight && Fitted != INDEX_NONE)
				{
					Arsenal->RequestDetachAttachment(S, AttachSlots[A]);
				}
				if (bAttachHover && bLeftReleased && bInventoryDragging && InventoryDragItem != INDEX_NONE)
				{
					Arsenal->RequestAttachFromInventory(S, InventoryDragItem, AttachSlots[A]);
					bInventoryDragging = false;
					InventoryDragItem = INDEX_NONE;
				}
			}
			if (bHover && bLeft)
			{
				Arsenal->RequestEquip(S);
			}
			else if (bHover && bRight)
			{
				Arsenal->RequestDropSlot(S);
			}
		}
	}
	if (bLeftReleased && bInventoryDragging)
	{
		bInventoryDragging = false;
		InventoryDragItem = INDEX_NONE;
	}
	if (bInventoryDragging && InventoryDragItem != INDEX_NONE)
	{
		if (const FBR_ItemSpec* DragSpec = BRItems::Get(InventoryDragItem))
		{
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), MX - 24.f, MY - 24.f, 48.f, 48.f);
			DrawIcon(DragSpec->Icon, MX - 20.f, MY - 20.f, 40.f, 40.f, Yellow);
		}
	}
}

void ABR_HUD::DrawThrowableHud(const APawn* Pawn)
{
	const UBR_ThrowableComponent* Throw = Pawn ? Pawn->FindComponentByClass<UBR_ThrowableComponent>() : nullptr;
	const UBR_BackpackComponent* Bag = Pawn ? Pawn->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
	if (!Throw || !Bag || !Canvas)
	{
		return;
	}
	const FLinearColor Yellow(1.f, 0.85f, 0.2f);
	const int32 Ready = Throw->GetReadyItem();
	const int32 Shown = Ready != INDEX_NONE ? Ready : Throw->NextThrowable(INDEX_NONE);
	const FBR_ItemSpec* Spec = BRItems::Get(Shown);
	if (!Spec)
	{
		return;
	}

	// Throwable slot at the right end of the weapon row.
	const float W = 170.f;
	const float H = 46.f;
	const float X = FMath::RoundToFloat(Canvas->ClipX * 0.5f) + (170.f * UBR_ArsenalComponent::NumSlots + 8.f * (UBR_ArsenalComponent::NumSlots - 1)) * 0.5f + 8.f;
	const float Y = Canvas->ClipY - 132.f;
	const bool bActive = Ready != INDEX_NONE;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, bActive ? 0.6f : 0.35f), X, Y, W, H);
	if (bActive)
	{
		DrawRect(Yellow, X, Y, 4.f, H);
	}
	DrawTextAt(TEXT("4"), X + 12.f, Y + 11.f, 1.f, FLinearColor(1.f, 1.f, 1.f, 0.6f));
	DrawIcon(Spec->Icon, X + 30.f, Y + 5.f, 34.f, 34.f, Spec->Color);
	DrawTextAt(Spec->DisplayName, X + 70.f, Y + 5.f, 0.9f, bActive ? Yellow : FLinearColor::White);
	int32 Total = 0;
	for (const TCHAR* Id : { TEXT("FragGrenade"), TEXT("Molotov"), TEXT("SmokeGrenade") })
	{
		Total += Bag->CountItem(BRItems::IndexOf(Id));
	}
	DrawTextAt(FString::Printf(TEXT("x%d   (%d total)"), Bag->CountItem(Shown), Total), X + 70.f, Y + 24.f, 0.75f, FLinearColor(1.f, 1.f, 1.f, 0.75f));
	if (!bActive)
	{
		return;
	}

	const float CX = FMath::RoundToFloat(Canvas->ClipX * 0.5f);
	const float CY = FMath::RoundToFloat(Canvas->ClipY * 0.5f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), CX - 3.f, CY - 3.f, 6.f, 6.f);
	DrawRect(FLinearColor::White, CX - 2.f, CY - 2.f, 4.f, 4.f);
	const bool bCocked = Throw->IsCocked();
	DrawCenteredText(bCocked ? (Throw->IsUnderhand() ? TEXT("RELEASE LMB: LOB   |   RMB: UNDERHAND") : TEXT("RELEASE LMB: THROW   |   HOLD RMB: UNDERHAND"))
		: TEXT("HOLD LMB: PULL PIN   |   4: NEXT THROWABLE   |   1/2/3: WEAPON"), Canvas->ClipY * 0.74f, 0.9f, FLinearColor(1.f, 1.f, 1.f, 0.8f));

	// Predicted arc.
	TArray<FVector> Path;
	if (Throw->PredictPath(Path) && Path.Num() > 1)
	{
		const FLinearColor ArcColor = bCocked ? FLinearColor(1.f, 1.f, 1.f, 0.85f) : FLinearColor(1.f, 1.f, 1.f, 0.3f);
		for (int32 i = 1; i < Path.Num(); i += 2)
		{
			const FVector S = Project(Path[i]);
			if (S.Z > 0.f)
			{
				DrawRect(ArcColor, S.X - 2.f, S.Y - 2.f, 4.f, 4.f);
			}
		}
		const FVector End = Project(Path.Last());
		if (End.Z > 0.f)
		{
			const FLinearColor EndColor = BRNades::TypeOf(Ready) == EBR_NadeType::Frag ? FLinearColor(1.f, 0.35f, 0.25f, 0.9f)
				: (BRNades::TypeOf(Ready) == EBR_NadeType::Molotov ? FLinearColor(1.f, 0.6f, 0.1f, 0.9f) : FLinearColor(0.8f, 0.85f, 0.9f, 0.9f));
			DrawRect(EndColor, End.X - 7.f, End.Y - 7.f, 14.f, 14.f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), End.X - 3.f, End.Y - 3.f, 6.f, 6.f);
		}
	}

	// Frag cook timer.
	if (bCocked && BRNades::TypeOf(Ready) == EBR_NadeType::Frag)
	{
		const float Left = FMath::Max(0.f, BRNades::FragFuse - Throw->GetCookTime());
		const float BW = 200.f;
		const float BX = CX - BW * 0.5f;
		const float BY = CY + 60.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), BX - 2.f, BY - 2.f, BW + 4.f, 10.f);
		DrawRect(Left < 1.5f ? FLinearColor(1.f, 0.3f, 0.2f, 0.95f) : Yellow, BX, BY, BW * Left / BRNades::FragFuse, 6.f);
		DrawCenteredText(FString::Printf(TEXT("COOKING  %.1f s"), Left), BY + 12.f, 0.85f, FLinearColor::White);
	}
}
