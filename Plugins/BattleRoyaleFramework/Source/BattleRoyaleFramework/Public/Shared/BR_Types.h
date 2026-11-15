#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Shared/BR_Enums.h"
#include "BR_Types.generated.h"

class UAnimSequence;
class UAnimMontage;
class APlayerState;

USTRUCT(BlueprintType)
struct BATTLEROYALEFRAMEWORK_API FBR_KillEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<APlayerState> Killer = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale")
	TObjectPtr<APlayerState> Victim = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale")
	FName WeaponId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale")
	bool bHeadshot = false;
};

USTRUCT(BlueprintType)
struct BATTLEROYALEFRAMEWORK_API FBR_TeamRosterEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale")
	int32 TeamId = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale")
	TArray<TObjectPtr<APlayerState>> Members;
};

USTRUCT(BlueprintType)
struct BATTLEROYALEFRAMEWORK_API FBR_OuterZonePhaseRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	int32 PhaseIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float StartDelay = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float InitialRadius = 50000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float TargetRadius = 25000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float ShrinkDuration = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float DamagePerSecond = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float CenterRandomOffsetRadius = 5000.0f;
};

USTRUCT(BlueprintType)
struct BATTLEROYALEFRAMEWORK_API FBR_InnerZonePhaseRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	int32 PhaseIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float SpawnDelay = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float InnerZoneRadius = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float ActiveDuration = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float DamagePerSecond = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BattleRoyale|Zone")
	float LootMultiplier = 1.5f;
};

USTRUCT(BlueprintType)
struct BATTLEROYALEFRAMEWORK_API FBR_AnimationEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TSoftObjectPtr<UAnimSequence> AnimationSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TSoftObjectPtr<UAnimMontage> AnimationMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float PlayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	FName SectionName = NAME_None;
};
