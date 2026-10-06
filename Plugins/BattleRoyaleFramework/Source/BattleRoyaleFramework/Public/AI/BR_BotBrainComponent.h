#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BR_BotBrainComponent.generated.h"

class ABR_Character;
class ABR_ItemPickup;
class ABR_WeaponPickup;

UENUM(BlueprintType)
enum class EBR_BotMode : uint8
{
	Lobby,
	Plane,
	Freefall,
	Parachute,
	Loot,
	Roam,
	Combat,
	Heal,
	Dead
};

/**
 * Server-side "player" for a pawn: plays the whole match like a human would (lobby, jump, skydive,
 * loot, fight, heal, zone). Drives the pawn only through the same inputs a player uses.
 * Works on bots (ABR_BotController) and, for autoplay/recording, on a human pawn.
 */
UCLASS(ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_BotBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBR_BotBrainComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Bot")
	float Skill = 0.5f;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Bot")
	EBR_BotMode GetMode() const { return Mode; }

	APawn* GetTarget() const { return Target.Get(); }

private:
	void SetMode(EBR_BotMode NewMode);
	void ReleaseInputs(int32 Value = 0);
	bool IsBlocked(const FVector& From, const FVector& Dir, bool& bOutCanJump) const;
	void ReleaseClaim();

	void TickLobby(float DeltaTime);
	void TickPlane(float DeltaTime);
	void TickFreefall(float DeltaTime);
	void TickParachute(float DeltaTime);
	void TickLoot(float DeltaTime);
	void TickRoam(float DeltaTime);
	void TickCombat(float DeltaTime);
	void TickHeal(float DeltaTime);

	void PickDropTarget();
	void Perceive();
	bool CanSee(const APawn* Other, const FVector& EyeLoc) const;
	bool FindLoot();
	void MaintainLoadout();
	bool WantsToHeal(int32& OutItem) const;
	bool ChooseRoamGoal();

	/** Walks towards Goal with obstacle avoidance and stuck handling. Returns true when within Accept. */
	bool MoveTowards(const FVector& Goal, float Accept, bool bSprint, float DeltaTime, bool bFaceMove = true);
	void LookAt(const FVector& Point, float DeltaTime, float Speed);
	void LookAlong(const FVector& Dir, float DeltaTime);
	void SetPitchYaw(float Pitch, float Yaw, float DeltaTime, float Speed);
	FVector EyeLocation() const;
	void StartGrenade();
	void TickGrenade(float DeltaTime);
	int32 BestSlotFor(float Distance) const;
	int32 ReserveFor(int32 Slot) const;
	bool IsInWater(const FVector& Point) const;
	bool GroundAt(const FVector2D& XY, FVector& OutGround) const;
	/** True when the ground all around XY is dry land (no sea within Radius). */
	bool DryAround(const FVector2D& XY, float Radius) const;
	/** Picks the closest reachable shore while swimming. */
	bool FindShore(FVector& OutGoal) const;

	ABR_Character* GetCharacter() const;
	AController* GetController() const;

	EBR_BotMode Mode = EBR_BotMode::Lobby;
	float ModeTime = 0.f;

	FVector DropTarget = FVector::ZeroVector;
	float JumpDistance = 60000.f;
	float BestPlaneDist = TNumericLimits<float>::Max();
	float PlaneTime = 0.f;
	float DeployHeight = 30000.f;

	FVector Home = FVector::ZeroVector;
	bool bHasHome = false;
	FVector MoveGoal = FVector::ZeroVector;
	bool bHasMoveGoal = false;
	TWeakObjectPtr<AActor> LootTarget;
	float LootTargetTime = 0.f;
	float LootScanTimer = 0.f;
	TSet<TWeakObjectPtr<AActor>> Blacklist;
	float LookAroundTimer = 0.f;
	float LookAroundYaw = 0.f;
	float IdleTimer = 0.f;

	// Movement / stuck.
	FVector LastProgressLoc = FVector::ZeroVector;
	float LastGoalDist = TNumericLimits<float>::Max();
	float StuckTimer = 0.f;
	int32 StuckCount = 0;
	float DetourTimer = 0.f;
	FVector DetourDir = FVector::ZeroVector;
	float AvoidTimer = 0.f;
	FVector AvoidDir = FVector::ZeroVector;

	// Combat.
	TWeakObjectPtr<APawn> Target;
	FVector LastSeenLoc = FVector::ZeroVector;
	float LastSeenTime = -100.f;
	float TargetAcquiredTime = -100.f;
	float ReactionDelay = 0.4f;
	float PerceiveTimer = 0.f;
	FVector2D AimError = FVector2D::ZeroVector;
	float BurstTimer = 0.f;
	bool bTriggerDown = false;
	float StrafeTimer = 0.f;
	float StrafeSign = 1.f;
	float CrouchTimer = 0.f;
	float GrenadeCooldown = 8.f;
	int32 GrenadeStage = 0;
	float GrenadeTimer = 0.f;
	int32 GrenadeReturnSlot = INDEX_NONE;
	float LastDamageSeen = -100.f;
	float WeaponCheckTimer = 0.f;

	// Heal.
	int32 HealItem = INDEX_NONE;
	float LastCombatTime = -100.f;

	float NoiseT = 0.f;
	TSet<int32> VisitedAreas;
	FVector ShoreGoal = FVector::ZeroVector;
	float ShoreTimer = 0.f;
};
