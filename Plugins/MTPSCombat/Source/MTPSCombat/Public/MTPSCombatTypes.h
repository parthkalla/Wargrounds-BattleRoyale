#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectPtr.h"
#include "MTPSCombatTypes.generated.h"

class AActor;
class AController;
class APawn;
class APlayerState;

UENUM(BlueprintType)
enum class EMTPSCombatScoreEventType : uint8
{
	Kill UMETA(DisplayName = "Kill"),
	Assist UMETA(DisplayName = "Assist"),
	Objective UMETA(DisplayName = "Objective"),
	Custom UMETA(DisplayName = "Custom")
};

USTRUCT(BlueprintType)
struct FMTPSCombatAssistCredit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	TObjectPtr<APlayerState> Assistant = nullptr;

	/** 0..1 share of assist credit (designer-defined). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Weight = 1.0f;
};

USTRUCT(BlueprintType)
struct FMTPSCombatKillEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	TObjectPtr<APlayerState> Killer = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	TObjectPtr<APlayerState> Victim = nullptr;

	/** Optional (e.g., grenade owner, turret owner). If null, treat as Killer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	TObjectPtr<AController> KillInstigator = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	FName DamageTypeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	bool bHeadshot = false;

	/** Assist credits to award alongside the kill. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MTPSCombat|Score")
	TArray<FMTPSCombatAssistCredit> Assists;
};

USTRUCT(BlueprintType)
struct FMTPSCombatPlayerMatchStats
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Kills = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Deaths = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Assists = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Score = 0;
};

USTRUCT(BlueprintType)
struct FMTPSCombatTeamMatchStats
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	uint8 TeamId = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Score = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Kills = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MTPSCombat|Score")
	int32 Deaths = 0;
};

