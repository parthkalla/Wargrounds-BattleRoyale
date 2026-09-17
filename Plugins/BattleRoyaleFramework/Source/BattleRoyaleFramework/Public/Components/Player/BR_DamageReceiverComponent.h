#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_DamageReceiverComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBREliminatedSignature, APlayerState*, EliminatedPlayer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBRDamagedSignature, float, DamageAmount, AActor*, DamageCauser);

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_DamageReceiverComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_DamageReceiverComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Damage")
	void ReceiveDamage(float DamageAmount, const FVector& DamageDirection, bool bCanRevive = true);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Damage")
	void StartRevive();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Damage")
	void CompleteRevive();

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Damage")
	void CancelRevive();

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Damage")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Damage")
	float GetShield() const { return Shield; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	float MaxShield = 100.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	float Health = 100.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Shield, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	float Shield = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_IsKnocked, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	bool bIsKnocked = false;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	bool bIsDead = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	bool bIsBeingRevived = false;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Damage")
	FBREliminatedSignature OnEliminated;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Damage")
	FBRDamagedSignature OnDamaged;

protected:
	void ApplyDamageInternal(float DamageAmount, bool bCanRevive);

	UFUNCTION() void OnRep_Health();
	UFUNCTION() void OnRep_Shield();
	UFUNCTION() void OnRep_IsKnocked();
	UFUNCTION() void OnRep_IsDead();
};
