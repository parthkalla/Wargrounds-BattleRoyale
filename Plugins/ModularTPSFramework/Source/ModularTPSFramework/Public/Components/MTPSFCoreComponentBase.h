#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MTPSFCoreComponentBase.generated.h"

class ACharacter;

UCLASS(Abstract, ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFCoreComponentBase : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSFCoreComponentBase();

	UFUNCTION(BlueprintCallable, Category = "Core")
	virtual void InitializeCoreComponent();

	UFUNCTION(BlueprintPure, Category = "Core")
	bool IsCoreInitialized() const { return bCoreInitialized; }

	UFUNCTION(BlueprintPure, Category = "Core")
	ACharacter* GetOwningCharacter() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Core")
	void BP_OnCoreInitialized();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Core")
	bool bCoreInitialized = false;
};
