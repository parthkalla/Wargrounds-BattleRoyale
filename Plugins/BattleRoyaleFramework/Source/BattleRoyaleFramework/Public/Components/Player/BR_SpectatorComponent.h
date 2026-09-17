#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_SpectatorComponent.generated.h"

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_SpectatorComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_SpectatorComponent(const FObjectInitializer& ObjectInitializer);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Spectator")
	void EnterSpectatorMode();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Spectator")
	void CycleTarget(bool bForward = true);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Spectator")
	bool bIsSpectating = false;

protected:
	TWeakObjectPtr<APawn> CurrentTarget;
};
