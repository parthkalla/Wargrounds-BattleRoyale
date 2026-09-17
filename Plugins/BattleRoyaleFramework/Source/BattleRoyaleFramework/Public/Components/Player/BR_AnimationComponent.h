#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "Shared/BR_Types.h"
#include "BR_AnimationComponent.generated.h"

class UBR_AnimInstance;

UCLASS(Blueprintable, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_AnimationComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_AnimationComponent(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Animation")
	bool PlayAnimation(EBR_AnimationType Type);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerPlayAnimation(EBR_AnimationType Type);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Animation")
	TMap<EBR_AnimationType, FBR_AnimationEntry> AnimationMap;

protected:
	UBR_AnimInstance* GetBRAnimInstance() const;
};
