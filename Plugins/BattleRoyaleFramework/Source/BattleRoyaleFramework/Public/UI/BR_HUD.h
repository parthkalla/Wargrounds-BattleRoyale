#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BR_HUD.generated.h"

UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_HUD : public AHUD
{
	GENERATED_BODY()

public:
	ABR_HUD();

	UFUNCTION(BlueprintImplementableEvent, Category = "BattleRoyale|HUD")
	void OnMatchHudRefresh();
};
