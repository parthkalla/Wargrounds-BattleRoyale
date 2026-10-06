#include "UI/BR_HUDWidget.h"

#include "Components/Combat/BR_AmmoComponent.h"
#include "Components/Combat/BR_WeaponComponent.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Components/Match/BR_MatchTimerComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/World/BR_ZoneManagerComponent.h"
#include "Game/BR_Character.h"
#include "Game/BR_GameState.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Shared/BR_Enums.h"
#include "Styling/CoreStyle.h"

void UBR_HUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(false);
}

void UBR_HUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshCachedStats();
}

void UBR_HUDWidget::RefreshCachedStats()
{
	APlayerController* PC = GetOwningPlayer();
	// While spectating the view target is someone else's character; show their stats.
	ABR_Character* Char = PC ? Cast<ABR_Character>(PC->GetViewTarget()) : nullptr;
	if (!Char && PC)
	{
		Char = Cast<ABR_Character>(PC->GetPawn());
	}
	if (Char)
	{
		if (Char->DamageReceiverComponent)
		{
			Health = Char->DamageReceiverComponent->Health;
			MaxHealth = Char->DamageReceiverComponent->MaxHealth;
			Shield = Char->DamageReceiverComponent->Shield;
			MaxShield = Char->DamageReceiverComponent->MaxShield;
		}
		if (Char->AmmoComponent && Char->WeaponComponent)
		{
			const EBR_WeaponSlot ActiveWeaponSlot = Char->WeaponComponent->ActiveSlot;
			MagAmmo = Char->AmmoComponent->GetAmmo(ActiveWeaponSlot);
			MagCapacity = 30;
		}

		switch (Char->GetGait())
		{
		case EBR_Gait::Walk: GaitText = TEXT("Walk"); break;
		case EBR_Gait::Sprint: GaitText = TEXT("Sprint"); break;
		default: GaitText = TEXT("Run"); break;
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (ABR_GameState* GS = World->GetGameState<ABR_GameState>())
		{
			if (GS->MatchFlowComponent)
			{
				const EBR_MatchPhase Phase = GS->MatchFlowComponent->MatchPhase;
				MatchPhaseText = StaticEnum<EBR_MatchPhase>()->GetNameStringByValue(static_cast<int64>(Phase));
				bHiddenForCinematic = Phase == EBR_MatchPhase::PreMatch && GS->MatchFlowComponent->bIntroCinematicActive;
			}
			if (GS->MatchTimerComponent)
			{
				MatchTimeRemaining = GS->MatchTimerComponent->GetMatchTimeRemaining();
			}
			if (GS->ZoneManagerComponent)
			{
				ZoneRadius = GS->ZoneManagerComponent->CurrentRadius;
				ZoneDPS = GS->ZoneManagerComponent->DamagePerSecond;
			}
		}
	}
}

int32 UBR_HUDWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	// The canvas HUD (ABR_HUD) draws the on-screen stats; this widget only caches values for Blueprints.
	return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
