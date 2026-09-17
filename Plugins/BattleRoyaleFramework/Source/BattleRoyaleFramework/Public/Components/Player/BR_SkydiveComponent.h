#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_SkydiveComponent.generated.h"

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_SkydiveComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_SkydiveComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skydive")
	void BeginSkydive();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Skydive")
	void EndSkydive();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Skydive")
	float GravityScale = 0.45f;

	UPROPERTY(ReplicatedUsing = OnRep_IsSkydiving, BlueprintReadOnly, Category = "BattleRoyale|Skydive")
	bool bIsSkydiving = false;

protected:
	UFUNCTION()
	void OnRep_IsSkydiving();
};
