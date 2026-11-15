#pragma once

#include "CoreMinimal.h"

enum class EBR_GunClass : uint8
{
	AR,
	SMG,
	LMG,
	DMR,
	Sniper,
	Shotgun,
	Pistol
};

/** Static description of one gun. Canonical weapon space: barrel along +X, top along +Z. */
struct FBR_GunSpec
{
	FName Id;
	FString DisplayName;
	EBR_GunClass Class = EBR_GunClass::AR;
	FSoftObjectPath Mesh;
	FSoftObjectPath FireSound;
	FSoftObjectPath ReloadSound;
	/** Turns the mesh into canonical weapon space. */
	FRotator MeshRotation = FRotator::ZeroRotator;
	/** Canonical-space point held in the right palm. */
	FVector GripPoint = FVector::ZeroVector;
	/** Canonical-space muzzle. */
	FVector MuzzlePoint = FVector(60.f, 0.f, 4.f);
	/** Canonical-space point on the sight line (Z = sight height above the bore origin). */
	FVector SightPoint = FVector(0.f, 0.f, 6.f);
	/** Canonical-space point the left palm holds (foregrip / handguard). */
	FVector SupportPoint = FVector(28.f, 0.f, 0.f);
	/** Iron sight: how far behind SightPoint the eye sits. */
	float EyeRelief = 14.f;
	/** Canonical-space base of a mounted optic (top rail). */
	FVector OpticPoint = FVector(6.f, 0.f, 4.f);
	/** Optic item fitted when no sight attachment is carried (guns without iron sights). */
	FName BuiltInSight;
	/** Backpack ammo item id (BRItems). */
	FName Ammo = TEXT("Ammo556");

	float Damage = 25.f;
	float HeadshotMultiplier = 2.f;
	float RPM = 600.f;
	int32 MagSize = 30;
	float ReloadTime = 2.2f;
	/** Cone half-angles in degrees. */
	float HipSpread = 2.5f;
	float AdsSpread = 0.4f;
	/** Degrees of camera kick per shot. */
	float RecoilPitch = 0.45f;
	float RecoilYaw = 0.2f;
	bool bAutomatic = true;
	/** Bolt / pump action: short un-aim after every shot. */
	bool bBoltAction = false;
	int32 Pellets = 1;
	float Range = 40000.f;
	float AdsFov = 65.f;

	bool IsPistol() const { return Class == EBR_GunClass::Pistol; }
	bool TakesSight() const { return !IsPistol(); }
	bool TakesMuzzle() const { return Class != EBR_GunClass::Shotgun; }
	bool TakesGrip() const { return Class == EBR_GunClass::AR || Class == EBR_GunClass::SMG || Class == EBR_GunClass::LMG || Class == EBR_GunClass::DMR; }
	int32 ArmedAnimType() const { return IsPistol() ? 2 : 1; }
	int32 ReserveOnPickup() const { return MagSize * (Class == EBR_GunClass::Sniper ? 4 : 3); }
};

namespace BRGuns
{
	BATTLEROYALEFRAMEWORK_API const TArray<FBR_GunSpec>& All();
	BATTLEROYALEFRAMEWORK_API const FBR_GunSpec* Get(int32 Index);
	BATTLEROYALEFRAMEWORK_API int32 IndexOf(FName Id);
	BATTLEROYALEFRAMEWORK_API const TCHAR* ClassLabel(EBR_GunClass Class);
	/** Weighted random loot pick. */
	BATTLEROYALEFRAMEWORK_API int32 RandomLootIndex(FRandomStream& Rng);
}
