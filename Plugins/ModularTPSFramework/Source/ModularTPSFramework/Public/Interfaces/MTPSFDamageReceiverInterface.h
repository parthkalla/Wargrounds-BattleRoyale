#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Engine/EngineTypes.h"
#include "MTPSFDamageReceiverInterface.generated.h"

UINTERFACE(BlueprintType)
class MODULARTPSFRAMEWORK_API UMTPSFDamageReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

class MODULARTPSFRAMEWORK_API IMTPSFDamageReceiverInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damage")
	bool CanReceiveWeaponDamage(FName DamageTypeId) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Damage")
	float ReceiveWeaponDamage(float InDamage, const FHitResult& HitInfo, AActor* DamageInstigator, FName DamageTypeId);
};
