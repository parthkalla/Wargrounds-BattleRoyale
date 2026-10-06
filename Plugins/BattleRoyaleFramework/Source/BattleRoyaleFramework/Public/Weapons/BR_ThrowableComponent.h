#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "BR_ThrowableComponent.generated.h"

class UStaticMeshComponent;

/**
 * Frag / molotov / smoke throwing. Key 4 draws a throwable (again to cycle types), holding the
 * left mouse button pulls the pin (frags start cooking), releasing throws; hold the right mouse
 * button for a short underhand lob. Items come from the backpack.
 */
UCLASS(ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_ThrowableComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_ThrowableComponent(const FObjectInitializer& ObjectInitializer);
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	int32 GetReadyItem() const { return ReadyItem; }
	bool IsReady() const { return ReadyItem != INDEX_NONE; }
	/** Pin pulled and waiting for release (this machine's view). */
	bool IsCocked() const;
	bool IsUnderhand() const { return bLocalHold ? bLocalUnder : bUnder; }
	/** Seconds since the pin was pulled on this machine. */
	float GetCookTime() const;
	/** Throw arc for the HUD, from the current aim. */
	bool PredictPath(TArray<FVector>& OutPoints) const;

	/** Local: draws Item (INDEX_NONE puts the throwable away). */
	void RequestReady(int32 Item);
	/** Next carried throwable after Item (wrapping), or INDEX_NONE. */
	int32 NextThrowable(int32 After) const;

	/** Scripted captures: -1 = real input, 0 = released, 1 = held. */
	void DebugSetHold(int32 Mode) { DebugHold = Mode; }
	void DebugSetUnder(int32 Mode) { DebugUnder = Mode; }

	UPROPERTY(ReplicatedUsing = OnRep_Ready, BlueprintReadOnly, Category = "BattleRoyale|Throwable")
	int32 ReadyItem = INDEX_NONE;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Throwable")
	bool bCocked = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "BattleRoyale|Throwable")
	bool bUnder = false;

protected:
	UFUNCTION()
	void OnRep_Ready();

	UFUNCTION(Server, Reliable)
	void ServerReady(int32 Item);

	UFUNCTION(Server, Reliable)
	void ServerCock(bool bNewCocked, bool bNewUnder);

	UFUNCTION(Server, Reliable)
	void ServerThrow(FVector_NetQuantize Start, FVector_NetQuantize Velocity, float CookTime, bool bThrowUnder);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastThrow(bool bThrowUnder);

private:
	void TickLocalInput();
	void UpdateHeldMesh();
	void UpdateAnim(float DeltaTime);
	bool CanThrow() const;
	void ComputeThrow(bool bThrowUnder, FVector& OutStart, FVector& OutVelocity) const;
	void DoRelease();
	void StartSwing(bool bThrowUnder);
	class UBR_ArsenalComponent* GetArsenal() const;
	class UBR_BackpackComponent* GetBag() const;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HeldMesh;
	int32 HeldItem = INDEX_NONE;

	bool bLocalHold = false;
	bool bLocalUnder = false;
	bool bPendingRelease = false;
	bool bRestoreGun = false;
	bool bSwingUnder = false;
	bool bFaceApplied = false;
	int32 PrevSlot = INDEX_NONE;
	double PinTime = 0.0;
	double ReleaseAt = 0.0;
	double SwingStart = -100.0;
	double NextThrowTime = 0.0;

	float Alpha = 0.f;
	float Cock = 0.f;
	float UnderBlend = 0.f;

	int32 DebugHold = -1;
	int32 DebugUnder = -1;
};
