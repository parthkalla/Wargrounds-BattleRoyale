#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Types.h"
#include "BR_ZoneManagerComponent.generated.h"

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_ZoneManagerComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_ZoneManagerComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Zone")
	void StartZones(UDataTable* OuterPhases, const FVector& Origin);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Zone")
	void DeactivateZones();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Zone")
	bool IsPointInsideSafeZone(const FVector& Location) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	TObjectPtr<UDataTable> OuterZonePhases;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	bool bZoneActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	FVector ZoneCenter = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float CurrentRadius = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float TargetRadius = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	float DamagePerSecond = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Zone")
	int32 CurrentPhaseIndex = 0;

protected:
	void ScheduleNextPhase();
	void BeginPhase(int32 PhaseIndex);
	void ApplyOutsideDamage(float DeltaTime);

	TArray<FBR_OuterZonePhaseRow> CachedPhases;
	float ShrinkDuration = 0.0f;
	float ShrinkElapsed = 0.0f;
	float PhaseStartRadius = 0.0f;
	bool bIsShrinking = false;
	FTimerHandle PhaseStartHandle;
};
