#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BR_HUDWidget.generated.h"

/** Minimal runtime HUD for BR vertical slice (no UMG designer required). */
UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API UBR_HUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

protected:
	void RefreshCachedStats();

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float Health = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float Shield = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float MaxShield = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	int32 MagAmmo = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	int32 MagCapacity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	FString MatchPhaseText = TEXT("None");

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float MatchTimeRemaining = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float ZoneRadius = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	float ZoneDPS = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|HUD")
	FString GaitText = TEXT("Run");

	bool bHiddenForCinematic = false;
};
