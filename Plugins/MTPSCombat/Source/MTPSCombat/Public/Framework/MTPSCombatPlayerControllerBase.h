#pragma once

#include "CoreMinimal.h"
#include "Components/MTPSCombatRespawnFeedbackComponent.h"
#include "Components/MTPSCombatUIBindingComponent.h"
#include "GameFramework/PlayerController.h"
#include "MTPSCombatPlayerControllerBase.generated.h"

/**
 * PlayerController with UI binding + respawn countdown feedback (default subobjects).
 * Widgets should bind to UIBindingComponent delegates on the owning PC.
 */
UCLASS(BlueprintType, Blueprintable)
class MTPSCOMBAT_API AMTPSCombatPlayerControllerBase : public APlayerController
{
	GENERATED_BODY()

public:
	AMTPSCombatPlayerControllerBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMTPSCombatUIBindingComponent> UIBindingComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMTPSCombatRespawnFeedbackComponent> RespawnFeedbackComponent;
};
