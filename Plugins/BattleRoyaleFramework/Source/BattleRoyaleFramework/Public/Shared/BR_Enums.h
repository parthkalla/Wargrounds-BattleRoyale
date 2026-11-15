#pragma once

#include "CoreMinimal.h"
#include "BR_Enums.generated.h"

UENUM(BlueprintType)
enum class EBR_TeamSize : uint8
{
	Solo   UMETA(DisplayName = "Solo"),
	Trio   UMETA(DisplayName = "Trio"),
	Squad  UMETA(DisplayName = "Squad (4)"),
	Duo    UMETA(DisplayName = "Duo"),
	Strike UMETA(DisplayName = "Strike Team (5)")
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
enum class EBR_SkillSlot : uint8
{
	Primary   UMETA(DisplayName = "Primary Skill"),
	Secondary UMETA(DisplayName = "Secondary Skill"),
	Ultimate UMETA(DisplayName = "Ultimate Skill")
};

UENUM(BlueprintType)
enum class EBR_SkillEffect : uint8
{
	Dash,
	HealSelf,
	ShieldSelf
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

/** GASP-style locomotion gait for AnimBP / Motion Matching. */
UENUM(BlueprintType)
enum class EBR_Gait : uint8
{
	Walk   UMETA(DisplayName = "Walk"),
	Run    UMETA(DisplayName = "Run"),
	Sprint UMETA(DisplayName = "Sprint")
};

/** GASP-style stance for AnimBP / Motion Matching. */
UENUM(BlueprintType)
enum class EBR_Stance : uint8
{
	Standing UMETA(DisplayName = "Standing"),
	Crouching UMETA(DisplayName = "Crouching")
};

/** High-level movement state for GASP handoff (ground / air / skydive / traversal). */
UENUM(BlueprintType)
enum class EBR_LocoState : uint8
{
	Ground     UMETA(DisplayName = "Ground"),
	Air        UMETA(DisplayName = "Air"),
	Skydive    UMETA(DisplayName = "Skydive"),
	Traversal  UMETA(DisplayName = "Traversal")
};

UENUM(BlueprintType)
enum class EBR_SkydiveState : uint8
{
	None      UMETA(DisplayName = "None"),
	Freefall  UMETA(DisplayName = "Freefall"),
	Parachute UMETA(DisplayName = "Parachute")
};

/** Returns team roster size for a team-size mode. */
inline int32 BR_GetTeamRosterSize(EBR_TeamSize TeamSize)
{
	switch (TeamSize)
	{
	case EBR_TeamSize::Solo:   return 1;
	case EBR_TeamSize::Duo:    return 2;
	case EBR_TeamSize::Trio:   return 3;
	case EBR_TeamSize::Squad:  return 4;
	case EBR_TeamSize::Strike: return 5;
	default: return 1;
	}
}

/** Team modes from smallest to largest roster, for menus that step through them. */
inline const EBR_TeamSize BR_TeamSizeOrder[5] = { EBR_TeamSize::Solo, EBR_TeamSize::Duo, EBR_TeamSize::Trio, EBR_TeamSize::Squad, EBR_TeamSize::Strike };

inline const TCHAR* BR_TeamSizeName(EBR_TeamSize TeamSize)
{
	switch (TeamSize)
	{
	case EBR_TeamSize::Duo:    return TEXT("DUO");
	case EBR_TeamSize::Trio:   return TEXT("TRIO");
	case EBR_TeamSize::Squad:  return TEXT("SQUAD");
	case EBR_TeamSize::Strike: return TEXT("STRIKE TEAM");
	default:                   return TEXT("SOLO");
	}
}
