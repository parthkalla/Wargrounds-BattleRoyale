#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BRI_Interactable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UBRI_Interactable : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALEFRAMEWORK_API IBRI_Interactable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	bool CanInteract(APawn* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	void OnInteract(APawn* Interactor);
};
