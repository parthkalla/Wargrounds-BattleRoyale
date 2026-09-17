#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BR_ComponentBase.generated.h"

/**
 * Base for all Battle Royale gameplay components.
 * Replicated by default; use Server RPCs for client-driven mutations.
 */
UCLASS(Abstract, Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_ComponentBase : public UActorComponent
{
	GENERATED_BODY()

public:
	UBR_ComponentBase(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Network")
	bool IsServer() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Network")
	bool IsLocallyControlled() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Owner")
	AActor* GetOwningActor() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Owner")
	APawn* GetOwningPawn() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Owner")
	APlayerController* GetOwningPlayerController() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Owner")
	APlayerState* GetOwningPlayerState() const;

protected:
	UFUNCTION(BlueprintImplementableEvent, Category = "BattleRoyale|Lifecycle")
	void OnComponentReady();
};
