#pragma once

#include "CoreMinimal.h"

enum class EBR_ItemKind : uint8
{
	Ammo,
	Heal,
	Boost,
	Backpack,
	Helmet,
	Vest,
	Throwable,
	Attachment
};

/** Where a weapon attachment mounts. */
enum class EBR_AttachSlot : uint8
{
	Sight,
	Muzzle,
	Grip,
	Num
};

/** Static description of one inventory item or piece of equipment. */
struct FBR_ItemSpec
{
	FName Id;
	FString DisplayName;
	EBR_ItemKind Kind = EBR_ItemKind::Ammo;
	/** Equipment level 1..3. */
	int32 Level = 0;
	/** Backpack capacity used per unit. */
	float Weight = 1.f;
	/** Units in one world pickup. */
	int32 PickupCount = 1;
	FSoftObjectPath Mesh;
	FSoftObjectPath Icon;
	FLinearColor Color = FLinearColor::White;
	float UseTime = 0.f;
	float HealAmount = 0.f;
	/** Heals never raise health above this. */
	float HealCap = 100.f;
	float BoostAmount = 0.f;
	/** Extra carry capacity (backpacks and vests). */
	float Capacity = 0.f;
	/** Helmet / vest hit points before breaking. */
	float Durability = 0.f;
	/** Helmet / vest damage reduction, 0..1. */
	float Reduction = 0.f;
	float MeshScale = 1.f;

	/** Attachments: mount slot, scope field of view (0 = the gun's own), lens height above the mount and eye distance behind it. */
	EBR_AttachSlot AttachSlot = EBR_AttachSlot::Sight;
	float ScopeFov = 0.f;
	float LensHeight = 4.5f;
	float EyeRelief = 14.f;
	/** Recoil multiplier while fitted. */
	float RecoilScale = 1.f;
	bool bSuppressor = false;

	bool IsAttachment() const { return Kind == EBR_ItemKind::Attachment; }
	bool IsEquipment() const { return Kind == EBR_ItemKind::Backpack || Kind == EBR_ItemKind::Helmet || Kind == EBR_ItemKind::Vest; }
	bool IsUsable() const { return Kind == EBR_ItemKind::Heal || Kind == EBR_ItemKind::Boost; }
	bool IsThrowable() const { return Kind == EBR_ItemKind::Throwable; }
};

namespace BRItems
{
	/** Carry capacity with no backpack and no vest. */
	constexpr float BaseCapacity = 20.f;
	constexpr float MaxBoost = 100.f;

	BATTLEROYALEFRAMEWORK_API const TArray<FBR_ItemSpec>& All();
	BATTLEROYALEFRAMEWORK_API const FBR_ItemSpec* Get(int32 Index);
	BATTLEROYALEFRAMEWORK_API int32 IndexOf(FName Id);
	/** Item index of a piece of equipment, or INDEX_NONE. */
	BATTLEROYALEFRAMEWORK_API int32 Equipment(EBR_ItemKind Kind, int32 Level);
	/** Weighted random loot pick (never ammo; ammo spawns beside guns). */
	BATTLEROYALEFRAMEWORK_API int32 RandomLootIndex(FRandomStream& Rng);
	BATTLEROYALEFRAMEWORK_API const TCHAR* KindLabel(EBR_ItemKind Kind);
}
