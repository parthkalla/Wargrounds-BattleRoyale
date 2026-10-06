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

	/** Server: restores health, never above Cap (or MaxHealth). */
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Damage")
	void Heal(float Amount, float Cap = 100.f);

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

	/** Server: remembers who hit us last (kill credit, bot reactions). */
	void NoteAttacker(APawn* Attacker);
	APawn* GetLastAttacker() const { return LastAttacker.Get(); }
	double GetLastDamageTime() const { return LastDamageTime; }
	/** Killer credit: the last attacker if they hit within the last few seconds. */
	APlayerState* GetKillerState() const;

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

	/** Seconds a knocked player lasts before bleeding out unless a revive is in progress. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BattleRoyale|Damage")
	float BleedOutTime = 30.0f;

protected:
	void ApplyDamageInternal(float DamageAmount, bool bCanRevive);
	/** Server: true when a living, standing teammate could come and revive us. */
	bool HasReviver() const;
	void Eliminate();
	void BleedOut();

	FTimerHandle BleedOutTimer;

	TWeakObjectPtr<APawn> LastAttacker;
	double LastAttackerTime = -100.0;
	double LastDamageTime = -100.0;

	UFUNCTION() void OnRep_Health();
	UFUNCTION() void OnRep_Shield();
	UFUNCTION() void OnRep_IsKnocked();
	UFUNCTION() void OnRep_IsDead();
};
