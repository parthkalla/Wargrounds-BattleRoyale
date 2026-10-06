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
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Spectator")
	void EnterSpectatorMode();

	/** Server: next / previous living player (teammates first while any are alive). */
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Spectator")
	void CycleTarget(bool bForward = true);

	/** Client-callable version of CycleTarget. */
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "BattleRoyale|Spectator")
	void ServerCycleTarget(bool bForward);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Spectator")
	APawn* GetSpectateTarget() const { return SpectateTarget; }

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Spectator")
	bool bIsSpectating = false;

	/** Delay before switching away from a spectated player who was eliminated. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Spectator")
	float SwitchOnDeathDelay = 2.5f;

protected:
	UPROPERTY(Replicated)
	TObjectPtr<APawn> SpectateTarget;

	float TargetLostTime = -1.f;
};
