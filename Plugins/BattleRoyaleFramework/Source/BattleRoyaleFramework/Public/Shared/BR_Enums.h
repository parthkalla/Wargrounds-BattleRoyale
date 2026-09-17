#pragma once

#include "CoreMinimal.h"
#include "BR_Enums.generated.h"

UENUM(BlueprintType)
enum class EBR_TeamSize : uint8
{
	Solo  UMETA(DisplayName = "Solo"),
	Trio  UMETA(DisplayName = "Trio"),
	Squad UMETA(DisplayName = "Squad")
};

UENUM(BlueprintType)
enum class EBR_GameModeType : uint8
{
	Classic    UMETA(DisplayName = "Classic"),
	Powers     UMETA(DisplayName = "Powers"),
	WarGrounds UMETA(DisplayName = "WarGrounds")
};

UENUM(BlueprintType)
enum class EBR_MatchPhase : uint8
{
	None     UMETA(DisplayName = "None"),
	Lobby    UMETA(DisplayName = "Lobby"),
	PreMatch UMETA(DisplayName = "Pre Match"),
	Plane    UMETA(DisplayName = "Plane"),
	Drop     UMETA(DisplayName = "Drop"),
	InMatch  UMETA(DisplayName = "In Match"),
	PostMatch UMETA(DisplayName = "Post Match")
};

UENUM(BlueprintType)
enum class EBR_WeaponSlot : uint8
{
	Primary1 UMETA(DisplayName = "Primary 1"),
	Primary2 UMETA(DisplayName = "Primary 2"),
	Pistol   UMETA(DisplayName = "Pistol"),
	Melee    UMETA(DisplayName = "Melee"),
	None     UMETA(DisplayName = "None")
};

UENUM(BlueprintType)
enum class EBR_VehicleType : uint8
{
	None       UMETA(DisplayName = "None"),
	Car        UMETA(DisplayName = "Car"),
	Boat       UMETA(DisplayName = "Boat"),
	Tank       UMETA(DisplayName = "Tank"),
	Helicopter UMETA(DisplayName = "Helicopter"),
	FighterJet UMETA(DisplayName = "Fighter Jet")
};

UENUM(BlueprintType)
enum class EBR_PowerType : uint8
{
	None        UMETA(DisplayName = "None"),
	Dash        UMETA(DisplayName = "Dash"),
	ShieldBurst UMETA(DisplayName = "Shield Burst"),
	HealAura    UMETA(DisplayName = "Heal Aura")
};

UENUM(BlueprintType)
enum class EBR_AnimationType : uint8
{
	Idle,
	Walk,
	Run,
	Sprint,
	Jump,
	Fall,
	Land,
	Hit_Front,
	Hit_Back,
	Knockdown,
	Knocked_Loop,
	Revive,
	Death,
	Weapon_Fire,
	Weapon_Reload,
	Vehicle_Enter,
	Vehicle_Exit
};

UENUM(BlueprintType)
enum class EBR_FireMode : uint8
{
	Hitscan    UMETA(DisplayName = "Hitscan"),
	Projectile UMETA(DisplayName = "Projectile")
};

UENUM(BlueprintType)
enum class EBR_LootType : uint8
{
	Weapon,
	Ammo,
	Armor,
	Consumable,
	Power
};

/** Returns team roster size for a team-size mode. */
inline int32 BR_GetTeamRosterSize(EBR_TeamSize TeamSize)
{
	switch (TeamSize)
	{
	case EBR_TeamSize::Solo:  return 1;
	case EBR_TeamSize::Trio:  return 3;
	case EBR_TeamSize::Squad: return 5;
	default: return 1;
	}
}
