#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/EngineTypes.h"
#include "MTPSFTypes.generated.h"

class UDamageType;

UENUM(BlueprintType)
enum class EMTPSFWeaponSlot : uint8
{
	PrimaryA UMETA(DisplayName = "Primary A"),
	PrimaryB UMETA(DisplayName = "Primary B"),
	Secondary UMETA(DisplayName = "Secondary")
};

UENUM(BlueprintType)
enum class EMTPSFSecondaryWeaponType : uint8
{
	None UMETA(DisplayName = "None"),
	Pistol UMETA(DisplayName = "Pistol"),
	Knife UMETA(DisplayName = "Knife")
};

UENUM(BlueprintType)
enum class EMTPSFFireType : uint8
{
	Hitscan UMETA(DisplayName = "Hitscan"),
	Projectile UMETA(DisplayName = "Projectile")
};

/** How combat traces pick the world aim point before firing from the muzzle. */
UENUM(BlueprintType)
enum class EMTPSFAimMode : uint8
{
	/** Use the pawn controller view rotation (typical third / first person). */
	ViewCamera UMETA(DisplayName = "View Camera"),
	/** Deproject the mouse cursor through the active PlayerController camera (typical top-down PC). */
	TopDownMouse UMETA(DisplayName = "Top Down (Mouse)")
};

/**
 * Third vs first person boom/camera preset when combat Aim Mode is View Camera only.
 * Top-down is not listed here: switch Combat Aim Mode to Top Down (Mouse) to use the rig's Top Down Mouse preset.
 */
UENUM(BlueprintType)
enum class EMTPSFViewCameraRigStyle : uint8
{
	ThirdPerson UMETA(DisplayName = "Third Person"),
	FirstPerson UMETA(DisplayName = "First Person")
};

/** How the owner rotates toward the top-down cursor aim point (see MTPSFCombatComponent). */
UENUM(BlueprintType)
enum class EMTPSFTopDownCombatFacingMode : uint8
{
	/** Rotate yaw only on the ground plane (classic top-down strafe shooter). */
	YawOnly UMETA(DisplayName = "Yaw Only"),
	/** Rotate toward the aim point in 3D so pitch matches cursor depth (uses vertical aim). */
	FaceAimPoint3D UMETA(DisplayName = "Face Aim Point (Pitch + Yaw)")
};

/** When mouse X should orbit the spring arm yaw around the character (top-down). */
UENUM(BlueprintType)
enum class EMTPSFTopDownCameraOrbitMouseButton : uint8
{
	/** Mouse move always orbits (also moves the aim cursor — usually awkward). */
	Always UMETA(DisplayName = "Always"),
	RightMouse UMETA(DisplayName = "Right mouse held"),
	MiddleMouse UMETA(DisplayName = "Middle mouse held"),
	LeftMouse UMETA(DisplayName = "Left mouse held")
};

UENUM(BlueprintType)
enum class EMTPSFWeaponAttachmentType : uint8
{
	None UMETA(DisplayName = "None"),
	Scope UMETA(DisplayName = "Scope"),
	Flashlight UMETA(DisplayName = "Flashlight"),
	Magazine UMETA(DisplayName = "Magazine"),
	Muzzle UMETA(DisplayName = "Muzzle"),
	Underbarrel UMETA(DisplayName = "Underbarrel"),
	Stock UMETA(DisplayName = "Stock"),
	Laser UMETA(DisplayName = "Laser"),
	Other UMETA(DisplayName = "Other")
};

UENUM(BlueprintType)
enum class EMTPSFEngineDamageMode : uint8
{
	None UMETA(DisplayName = "None"),
	AnyDamage UMETA(DisplayName = "Any Damage"),
	PointDamage UMETA(DisplayName = "Point Damage"),
	RadialDamage UMETA(DisplayName = "Radial Damage")
};

UENUM(BlueprintType)
enum class EMTPSFItemType : uint8
{
	Generic UMETA(DisplayName = "Generic"),
	Weapon UMETA(DisplayName = "Weapon"),
	Ammo UMETA(DisplayName = "Ammo"),
	Consumable UMETA(DisplayName = "Consumable"),
	Quest UMETA(DisplayName = "Quest")
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	EMTPSFItemType ItemType = EMTPSFItemType::Generic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0"))
	int32 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStackSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FGameplayTagContainer ItemTags;
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 SlotIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	bool bLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	FMTPSFItemStack Stack;
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFWeaponSlotState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	EMTPSFWeaponSlot SlotType = EMTPSFWeaponSlot::PrimaryA;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	EMTPSFSecondaryWeaponType SecondaryType = EMTPSFSecondaryWeaponType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	int32 LoadedAmmo = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	int32 ReserveAmmo = 0;
};

/**
 * Client-authored shot line sent to the server so traces/damage match what the shooter sees
 * (server-only GetPlayerViewPoint often lags or differs from camera / spring arm).
 */
USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFNetFireSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FVector_NetQuantize TraceStart = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FVector_NetQuantizeNormal ShotDirection = FVector::ForwardVector;

	/** Bit 1 (0x2): apply TraceStart + ShotDirection on the authority when resolving the shot. */
	UPROPERTY(BlueprintReadOnly, Category = "Net")
	uint8 Flags = 0;
};

/** Quantized impact data for multicast shot FX (hitscan) on remote machines. */
USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFNetShotImpactFX
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FVector_NetQuantize Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FVector_NetQuantizeNormal Normal = FVector::UpVector;
};

/** Server-authoritative weapon slots replicated to every client (weapon mesh + ammo sync). */
USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFReplicatedWeaponLoadout
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FMTPSFWeaponSlotState SlotPrimaryA;

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FMTPSFWeaponSlotState SlotPrimaryB;

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	FMTPSFWeaponSlotState SlotSecondary;

	/** Matches EMTPSFWeaponSlot order: PrimaryA=0, PrimaryB=1, Secondary=2 */
	UPROPERTY(BlueprintReadOnly, Category = "Net")
	uint8 ActiveWeaponSlot = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Net")
	bool bHasActiveWeapon = false;
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFShotRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TObjectPtr<AActor> InstigatorActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FName DamageTypeId = TEXT("Bullet");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FVector TraceStart = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FTransform MuzzleTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FVector ShotDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float Range = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float SpreadAngleDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	int32 Pellets = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float Damage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float HeadshotMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage")
	bool bDispatchInterfaceDamage = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage")
	EMTPSFEngineDamageMode EngineDamageMode = EMTPSFEngineDamageMode::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage")
	TSoftClassPtr<UDamageType> EngineDamageTypeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage", meta = (ClampMin = "0.0"))
	float RadialInnerRadius = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage", meta = (ClampMin = "0.0"))
	float RadialOuterRadius = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage", meta = (ClampMin = "0.0"))
	float RadialMinimumDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Damage", meta = (ClampMin = "0.0"))
	float RadialDamageFalloff = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TSoftClassPtr<AActor> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float ProjectileInitialSpeed = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TArray<TObjectPtr<AActor>> ActorsToIgnore;
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFShotResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	bool bFired = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	bool bHitBlocking = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	bool bOutOfAmmo = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float TotalDamageApplied = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TObjectPtr<AActor> SpawnedActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TArray<FHitResult> HitResults;
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFMantleTraceSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle", meta = (ClampMin = "0.0"))
	float ForwardTraceDistance = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle", meta = (ClampMin = "0.0"))
	float MinLedgeHeight = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle", meta = (ClampMin = "0.0"))
	float MaxLedgeHeight = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle", meta = (ClampMin = "0.0"))
	float ClearanceDepth = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle", meta = (ClampMin = "0.0"))
	float CapsuleRadiusPadding = 5.0f;
};

USTRUCT(BlueprintType)
struct MODULARTPSFRAMEWORK_API FMTPSFMantleDetection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle")
	bool bCanMantle = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle")
	FVector MantleTargetLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle")
	FVector LedgeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle")
	FVector SurfaceNormal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle")
	float MantleHeight = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mantle")
	bool bIsLowMantle = true;
};
