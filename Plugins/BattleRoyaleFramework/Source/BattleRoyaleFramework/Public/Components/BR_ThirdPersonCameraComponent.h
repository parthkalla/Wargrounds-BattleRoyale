#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BR_ThirdPersonCameraComponent.generated.h"

UCLASS(ClassGroup=(BattleRoyale), meta=(BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_ThirdPersonCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBR_ThirdPersonCameraComponent();

protected:
	virtual void BeginPlay() override;
};
