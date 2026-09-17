#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BRI_Damageable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UBRI_Damageable : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALEFRAMEWORK_API IBRI_Damageable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	void ReceiveBRDamage(float DamageAmount, FVector DamageDirection, AActor* DamageCauser);
};
