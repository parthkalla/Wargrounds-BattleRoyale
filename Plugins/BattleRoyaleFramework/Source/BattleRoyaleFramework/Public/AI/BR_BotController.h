#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BR_BotController.generated.h"

class UBR_BotBrainComponent;

/** Server-side controller for bot players. Owns a PlayerState so bots count as real match entrants. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_BotController : public AAIController
{
	GENERATED_BODY()

public:
	ABR_BotController();

	virtual void UpdateControlRotation(float DeltaTime, bool bUpdatePawn = true) override;

	/** 0..1, drives reaction time, aim error and decision quality. */
	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Bot")
	float Skill = 0.5f;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
};
