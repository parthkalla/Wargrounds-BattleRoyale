#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_PowerComponent.generated.h"

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_PowerComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_PowerComponent(const FObjectInitializer& ObjectInitializer);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Powers")
	void GrantPower(EBR_PowerType Power);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Powers")
	void ActivatePower();

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerActivatePower();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Powers")
	float CooldownSeconds = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Powers")
	float DashStrength = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Powers")
	float ShieldBurstAmount = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Powers")
	float HealAuraAmount = 40.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Powers")
	EBR_PowerType ActivePower = EBR_PowerType::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Powers")
	float CooldownEndServerTime = 0.0f;
};
