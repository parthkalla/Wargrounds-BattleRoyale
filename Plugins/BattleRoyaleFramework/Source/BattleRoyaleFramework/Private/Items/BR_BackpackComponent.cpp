#include "Items/BR_BackpackComponent.h"
#include "Items/BR_ItemTransforms.h"
#include "Game/BR_Fx.h"
#include "Items/BR_ItemPickup.h"
#include "Items/BR_ItemTypes.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Weapons/BR_ArsenalComponent.h"

static TAutoConsoleVariable<float> CVarBRBagX(TEXT("BR.BagX"), 10.f, TEXT("Backpack front face offset from spine_03 (cm, actor forward); the pack's own depth is subtracted"));
static TAutoConsoleVariable<float> CVarBRBagZ(TEXT("BR.BagZ"), 0.f, TEXT("Backpack centre offset above spine_03 (cm)"));
static TAutoConsoleVariable<float> CVarBRHelmetX(TEXT("BR.HelmetX"), 1.f, TEXT("Helmet centre offset in front of the head bone (cm)"));
static TAutoConsoleVariable<float> CVarBRHelmetZ(TEXT("BR.HelmetZ"), 13.f, TEXT("Helmet centre offset above the head bone (cm)"));

namespace BRBackpack
{
	const TCHAR* PickupSound = TEXT("/FPSAnimationPack/SFX/General/S_Pickup.S_Pickup");

	/** Slot 0 backpack, 1 helmet, 2 vest. */
	int32 WornIndex(EBR_ItemKind Kind)
	{
		return Kind == EBR_ItemKind::Backpack ? 0 : (Kind == EBR_ItemKind::Helmet ? 1 : 2);
	}

	/** Relative transform that puts a worn prop's bounds centre at a point given in actor space (X forward, Y right, Z up). */
	bool WornTransform(const USkeletalMeshComponent* Body, EBR_ItemKind Kind, const UStaticMesh* Mesh, bool bOverVest, FName& OutBone, FTransform& OutRelative)
	{
		FVector Offset;
		switch (Kind)
		{
		case EBR_ItemKind::Helmet:   OutBone = TEXT("head");     Offset = FVector(CVarBRHelmetX.GetValueOnGameThread(), 0.f, CVarBRHelmetZ.GetValueOnGameThread()); break;
		case EBR_ItemKind::Vest:     OutBone = TEXT("spine_03"); Offset = FVector(3.f, 0.f, -2.f); break;
		default:                     OutBone = TEXT("spine_03"); Offset = FVector(CVarBRBagX.GetValueOnGameThread() - (bOverVest ? 2.5f : 0.f), 0.f, CVarBRBagZ.GetValueOnGameThread()); break;
		}
		const int32 BoneIndex = Body->GetBoneIndex(OutBone);
		if (BoneIndex == INDEX_NONE || !Mesh)
		{
			return false;
		}
		if (Kind == EBR_ItemKind::Backpack)
		{
			// Props face +Y, so their Y extent is the pack's depth; thinner packs sit closer to the back.
			Offset.X -= Mesh->GetBounds().BoxExtent.Y;
		}
		// Reference pose, not the live one: the offset is baked once, and a skydive or aim pose at that moment would skew it.
		const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
		FTransform BoneCS = FTransform::Identity;
		for (int32 B = BoneIndex; B != INDEX_NONE; B = Ref.GetParentIndex(B))
		{
			BoneCS = BoneCS * Ref.GetRefBonePose()[B];
		}
		// The mannequin (and these props) face +Y in their own space.
		const FTransform BodyToActor(FRotator(0.f, -90.f, 0.f), Body->GetRelativeLocation());
		const FTransform BoneActor = BoneCS * BodyToActor;
		const FQuat PropRot = FRotator(0.f, -90.f, 0.f).Quaternion();
		const FVector Centre = BoneActor.GetLocation() + Offset;
		const FTransform Target(PropRot, Centre - PropRot.RotateVector(Mesh->GetBounds().Origin));
		OutRelative = Target.GetRelativeTransform(BoneActor);
		OutRelative.SetScale3D(FVector::OneVector);
		return true;
	}
}

UBR_BackpackComponent::UBR_BackpackComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.f;
	SetIsReplicatedByDefault(true);
}

void UBR_BackpackComponent::BeginPlay()
{
	Super::BeginPlay();
	RefreshWornMeshes();
}

UBR_DamageReceiverComponent* UBR_BackpackComponent::GetReceiver() const
{
	const AActor* Owner = GetOwner();
	return Owner ? Owner->FindComponentByClass<UBR_DamageReceiverComponent>() : nullptr;
}

float UBR_BackpackComponent::GetCapacity() const
{
	float Capacity = BRItems::BaseCapacity;
	if (const FBR_ItemSpec* Bag = BRItems::Get(BRItems::Equipment(EBR_ItemKind::Backpack, BackpackLevel)))
	{
		Capacity += Bag->Capacity;
	}
	if (const FBR_ItemSpec* Vest = BRItems::Get(BRItems::Equipment(EBR_ItemKind::Vest, VestLevel)))
	{
		Capacity += Vest->Capacity;
	}
	return Capacity;
}

float UBR_BackpackComponent::GetWeight() const
{
	float Weight = 0.f;
	for (const FBR_ItemStack& Stack : Items)
	{
		if (const FBR_ItemSpec* Spec = BRItems::Get(Stack.Item))
		{
			Weight += Spec->Weight * Stack.Count;
		}
	}
	return Weight;
}

int32 UBR_BackpackComponent::CountItem(int32 Item) const
{
	for (const FBR_ItemStack& Stack : Items)
	{
		if (Stack.Item == Item)
		{
			return Stack.Count;
		}
	}
	return 0;
}

int32 UBR_BackpackComponent::RoomFor(int32 Item) const
{
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	if (!Spec)
	{
		return 0;
	}
	if (Spec->Weight <= 0.f)
	{
		return MAX_int32;
	}
	return FMath::Max(0, FMath::FloorToInt((GetCapacity() - GetWeight()) / Spec->Weight + KINDA_SMALL_NUMBER));
}

int32 UBR_BackpackComponent::GetLevel(EBR_ItemKind Kind) const
{
	switch (Kind)
	{
	case EBR_ItemKind::Backpack: return BackpackLevel;
	case EBR_ItemKind::Helmet:   return HelmetLevel;
	case EBR_ItemKind::Vest:     return VestLevel;
	default:                     return 0;
	}
}

float UBR_BackpackComponent::GetDurabilityFraction(EBR_ItemKind Kind) const
{
	const int32 Level = GetLevel(Kind);
	const FBR_ItemSpec* Spec = BRItems::Get(BRItems::Equipment(Kind, Level));
	if (!Spec || Spec->Durability <= 0.f)
	{
		return Level > 0 ? 1.f : 0.f;
	}
	return FMath::Clamp((Kind == EBR_ItemKind::Helmet ? HelmetDurability : VestDurability) / Spec->Durability, 0.f, 1.f);
}

float UBR_BackpackComponent::GetUseProgress() const
{
	const UWorld* World = GetWorld();
	if (UsingItem == INDEX_NONE || !World || UseDuration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp(static_cast<float>(World->GetTimeSeconds() - LocalUseStart) / UseDuration, 0.f, 1.f);
}

// ---------------------------------------------------------------------------------------------
// Requests

void UBR_BackpackComponent::RequestPickup(ABR_ItemPickup* Pickup)
{
	if (!Pickup)
	{
		return;
	}
	BRFx::OwnerSound(this, Cast<USoundBase>(FSoftObjectPath(BRBackpack::PickupSound).TryLoad()), 0.7f);
	if (IsServer())
	{
		ServerPickup_Implementation(Pickup);
	}
	else
	{
		ServerPickup(Pickup);
	}
}

void UBR_BackpackComponent::RequestUse(int32 Item)
{
	if (IsServer())
	{
		ServerUse_Implementation(Item);
	}
	else
	{
		ServerUse(Item);
	}
}

void UBR_BackpackComponent::RequestDrop(int32 Item, int32 Count)
{
	if (IsServer())
	{
		ServerDrop_Implementation(Item, Count);
	}
	else
	{
		ServerDrop(Item, Count);
	}
}

void UBR_BackpackComponent::RequestDropEquipment(EBR_ItemKind Kind)
{
	if (IsServer())
	{
		ServerDropEquipment_Implementation(static_cast<uint8>(Kind));
	}
	else
	{
		ServerDropEquipment(static_cast<uint8>(Kind));
	}
}

void UBR_BackpackComponent::RequestCancelUse()
{
	if (IsServer())
	{
		ServerCancelUse_Implementation();
	}
	else
	{
		ServerCancelUse();
	}
}

// ---------------------------------------------------------------------------------------------
// Server

void UBR_BackpackComponent::ServerPickup_Implementation(ABR_ItemPickup* Pickup)
{
	APawn* Pawn = GetOwningPawn();
	const FBR_ItemSpec* Spec = Pickup ? BRItems::Get(Pickup->GetItem()) : nullptr;
	if (!Spec || !Pawn)
	{
		return;
	}
	if (Spec->IsEquipment())
	{
		const int32 Item = Pickup->GetItem();
		const float Durability = Pickup->GetDurability();
		if (Spec->Kind == EBR_ItemKind::Backpack)
		{
			// A smaller bag must still hold everything carried.
			const FBR_ItemSpec* Vest = BRItems::Get(BRItems::Equipment(EBR_ItemKind::Vest, VestLevel));
			const float NewCapacity = BRItems::BaseCapacity + Spec->Capacity + (Vest ? Vest->Capacity : 0.f);
			if (GetWeight() > NewCapacity)
			{
				return;
			}
		}
		if (Pickup->Take(Pawn, 1) > 0)
		{
			Equip(Item, Durability);
		}
		return;
	}
	const int32 Room = FMath::Min(RoomFor(Pickup->GetItem()), Pickup->GetCount());
	if (Room <= 0)
	{
		return;
	}
	const int32 Item = Pickup->GetItem();
	const int32 Taken = Pickup->Take(Pawn, Room);
	AddItem(Item, Taken);
}

void UBR_BackpackComponent::ServerUse_Implementation(int32 Item)
{
	UWorld* World = GetWorld();
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	if (!World || !Spec || !CanUse(Item))
	{
		return;
	}
	if (UsingItem == Item)
	{
		return;
	}
	UsingItem = Item;
	UseDuration = Spec->UseTime;
	UseEndTime = World->GetTimeSeconds() + Spec->UseTime;
	OnRep_UsingItem();
}

void UBR_BackpackComponent::ServerCancelUse_Implementation()
{
	UsingItem = INDEX_NONE;
	OnRep_UsingItem();
}

void UBR_BackpackComponent::ServerDrop_Implementation(int32 Item, int32 Count)
{
	DropItem(Item, Count);
}

void UBR_BackpackComponent::ServerDropEquipment_Implementation(uint8 KindValue)
{
	const EBR_ItemKind Kind = static_cast<EBR_ItemKind>(KindValue);
	const int32 Level = GetLevel(Kind);
	const int32 Item = BRItems::Equipment(Kind, Level);
	if (Level <= 0 || Item == INDEX_NONE)
	{
		return;
	}
	float Durability = -1.f;
	switch (Kind)
	{
	case EBR_ItemKind::Backpack:
	{
		BackpackLevel = 0;
		// Whatever no longer fits falls out with the bag.
		const float Capacity = GetCapacity();
		for (int32 i = Items.Num() - 1; i >= 0 && GetWeight() > Capacity; --i)
		{
			const FBR_ItemSpec* Spec = BRItems::Get(Items[i].Item);
			if (!Spec || Spec->Weight <= 0.f)
			{
				continue;
			}
			const int32 Excess = FMath::Min(Items[i].Count, FMath::CeilToInt((GetWeight() - Capacity) / Spec->Weight));
			DropItem(Items[i].Item, Excess);
		}
		break;
	}
	case EBR_ItemKind::Helmet:
		Durability = HelmetDurability;
		HelmetLevel = 0;
		HelmetDurability = 0.f;
		break;
	case EBR_ItemKind::Vest:
		Durability = VestDurability;
		VestLevel = 0;
		VestDurability = 0.f;
		break;
	default:
		return;
	}
	if (const APawn* Pawn = GetOwningPawn())
	{
		ABR_ItemPickup::SpawnDrop(GetWorld(), Item, 1, Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 80.f, GetOwner(), Durability);
	}
	OnRep_Equipment();
}

int32 UBR_BackpackComponent::AddItem(int32 Item, int32 Count)
{
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	if (!IsServer() || !Spec || Count <= 0 || Spec->IsEquipment())
	{
		return 0;
	}
	const int32 Added = FMath::Min(Count, RoomFor(Item));
	if (Added <= 0)
	{
		return 0;
	}
	for (FBR_ItemStack& Stack : Items)
	{
		if (Stack.Item == Item)
		{
			Stack.Count += Added;
			OnRep_Items();
			return Added;
		}
	}
	FBR_ItemStack& Stack = Items.AddDefaulted_GetRef();
	Stack.Item = Item;
	Stack.Count = Added;
	Items.Sort([](const FBR_ItemStack& A, const FBR_ItemStack& B) { return A.Item < B.Item; });
	OnRep_Items();
	return Added;
}

int32 UBR_BackpackComponent::RemoveItem(int32 Item, int32 Count)
{
	if (!IsServer() || Count <= 0)
	{
		return 0;
	}
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		if (Items[i].Item == Item)
		{
			const int32 Removed = FMath::Min(Count, Items[i].Count);
			Items[i].Count -= Removed;
			if (Items[i].Count <= 0)
			{
				Items.RemoveAt(i);
			}
			OnRep_Items();
			return Removed;
		}
	}
	return 0;
}

void UBR_BackpackComponent::DropEverything()
{
	const APawn* Pawn = GetOwningPawn();
	if (!IsServer() || !Pawn)
	{
		return;
	}
	const TArray<FBR_ItemStack> Copy = Items;
	for (const FBR_ItemStack& Stack : Copy)
	{
		DropItem(Stack.Item, Stack.Count);
	}
	for (const EBR_ItemKind Kind : { EBR_ItemKind::Backpack, EBR_ItemKind::Helmet, EBR_ItemKind::Vest })
	{
		if (GetLevel(Kind) > 0)
		{
			ServerDropEquipment_Implementation(static_cast<uint8>(Kind));
		}
	}
}

void UBR_BackpackComponent::DropItem(int32 Item, int32 Count)
{
	const APawn* Pawn = GetOwningPawn();
	if (!IsServer() || !Pawn)
	{
		return;
	}
	const int32 Removed = RemoveItem(Item, Count);
	if (Removed > 0)
	{
		const FVector Offset = FRotator(0.f, FMath::FRandRange(-40.f, 40.f), 0.f).RotateVector(Pawn->GetActorForwardVector()) * 80.f;
		ABR_ItemPickup::SpawnDrop(GetWorld(), Item, Removed, Pawn->GetActorLocation() + Offset, GetOwner());
	}
	if (UsingItem == Item && CountItem(Item) <= 0)
	{
		UsingItem = INDEX_NONE;
		OnRep_UsingItem();
	}
}

bool UBR_BackpackComponent::Equip(int32 Item, float Durability)
{
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	const APawn* Pawn = GetOwningPawn();
	if (!IsServer() || !Spec || !Spec->IsEquipment() || !Pawn)
	{
		return false;
	}
	const int32 OldLevel = GetLevel(Spec->Kind);
	const int32 OldItem = BRItems::Equipment(Spec->Kind, OldLevel);
	float OldDurability = -1.f;
	switch (Spec->Kind)
	{
	case EBR_ItemKind::Backpack:
		BackpackLevel = Spec->Level;
		break;
	case EBR_ItemKind::Helmet:
		OldDurability = HelmetDurability;
		HelmetLevel = Spec->Level;
		HelmetDurability = Durability >= 0.f ? Durability : Spec->Durability;
		break;
	case EBR_ItemKind::Vest:
		OldDurability = VestDurability;
		VestLevel = Spec->Level;
		VestDurability = Durability >= 0.f ? Durability : Spec->Durability;
		break;
	default:
		break;
	}
	if (OldLevel > 0 && OldItem != INDEX_NONE)
	{
		ABR_ItemPickup::SpawnDrop(GetWorld(), OldItem, 1, Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * 80.f, GetOwner(), OldDurability);
	}
	OnRep_Equipment();
	return true;
}

float UBR_BackpackComponent::AbsorbDamage(float Damage, bool bHead)
{
	if (!IsServer() || Damage <= 0.f)
	{
		return Damage;
	}
	const EBR_ItemKind Kind = bHead ? EBR_ItemKind::Helmet : EBR_ItemKind::Vest;
	int32& Level = bHead ? HelmetLevel : VestLevel;
	float& Durability = bHead ? HelmetDurability : VestDurability;
	const FBR_ItemSpec* Spec = BRItems::Get(BRItems::Equipment(Kind, Level));
	if (!Spec || Durability <= 0.f)
	{
		return Damage;
	}
	const float Blocked = Damage * Spec->Reduction;
	Durability -= Damage;
	if (Durability <= 0.f)
	{
		Durability = 0.f;
		Level = 0;
		OnRep_Equipment();
	}
	return Damage - Blocked;
}

bool UBR_BackpackComponent::CanUse(int32 Item) const
{
	const FBR_ItemSpec* Spec = BRItems::Get(Item);
	const ABR_Character* C = Cast<ABR_Character>(GetOwner());
	const UBR_DamageReceiverComponent* Receiver = GetReceiver();
	if (!Spec || !Spec->IsUsable() || !C || !Receiver || CountItem(Item) <= 0)
	{
		return false;
	}
	if (Receiver->bIsDead || Receiver->bIsKnocked)
	{
		return false;
	}
	if ((C->SkydiveComponent && C->SkydiveComponent->bIsSkydiving) || (C->SwimComponent && C->SwimComponent->IsSwimming()) || C->GetAttachParentActor())
	{
		return false;
	}
	if (Spec->Kind == EBR_ItemKind::Heal && Receiver->GetHealth() >= FMath::Min(Spec->HealCap, Receiver->MaxHealth) - 0.5f)
	{
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------------------------
// Tick

void UBR_BackpackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	RefreshWornMeshes();
	if (IsServer())
	{
		TickUse(DeltaTime);
		TickBoost(DeltaTime);
	}
	if (IsLocallyControlled() && GetOwningPlayerController())
	{
		FocusTimer -= DeltaTime;
		if (FocusTimer <= 0.f)
		{
			UpdateFocus();
			FocusTimer = 0.15f;
		}
		TickQuickUse();
		if (WornMeshes.IsValidIndex(1) && WornMeshes[1])
		{
			const UBR_ArsenalComponent* Arsenal = GetOwner()->FindComponentByClass<UBR_ArsenalComponent>();
			const bool bShowHelmet = HelmetLevel > 0 && !(Arsenal && Arsenal->GetIronAlpha() > 0.4f);
			if (WornMeshes[1]->IsVisible() != bShowHelmet)
			{
				WornMeshes[1]->SetVisibility(bShowHelmet);
			}
		}
	}
}

void UBR_BackpackComponent::TickQuickUse()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}
	static const TCHAR* HealIds[3] = { TEXT("Bandage"), TEXT("FirstAid"), TEXT("MedKit") };
	static const TCHAR* BoostIds[3] = { TEXT("EnergyDrink"), TEXT("Painkiller"), TEXT("Adrenaline") };
	const FKey Keys[4] = { EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero };
	for (int32 i = 0; i < 4; ++i)
	{
		if (!PC->WasInputKeyJustPressed(Keys[i]))
		{
			continue;
		}
		int32 Item = INDEX_NONE;
		if (i < 3)
		{
			Item = BRItems::IndexOf(FName(HealIds[i]));
		}
		else
		{
			for (const TCHAR* Id : BoostIds)
			{
				const int32 Candidate = BRItems::IndexOf(FName(Id));
				if (CountItem(Candidate) > 0)
				{
					Item = Candidate;
					break;
				}
			}
		}
		if (UsingItem != INDEX_NONE && UsingItem == Item)
		{
			RequestCancelUse();
		}
		else if (Item != INDEX_NONE && CountItem(Item) > 0)
		{
			RequestUse(Item);
		}
		return;
	}
}

void UBR_BackpackComponent::TickUse(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (UsingItem == INDEX_NONE || !World)
	{
		return;
	}
	const ABR_Character* C = Cast<ABR_Character>(GetOwner());
	const UBR_ArsenalComponent* Arsenal = C ? C->ArsenalComponent.Get() : nullptr;
	const bool bInterrupted = !CanUse(UsingItem) || (C && C->IsSprinting()) || (Arsenal && Arsenal->IsAiming());
	if (bInterrupted)
	{
		UsingItem = INDEX_NONE;
		OnRep_UsingItem();
		return;
	}
	if (World->GetTimeSeconds() < UseEndTime)
	{
		return;
	}
	const FBR_ItemSpec* Spec = BRItems::Get(UsingItem);
	if (Spec && RemoveItem(UsingItem, 1) > 0)
	{
		if (Spec->Kind == EBR_ItemKind::Heal)
		{
			if (UBR_DamageReceiverComponent* Receiver = GetReceiver())
			{
				Receiver->Heal(Spec->HealAmount, Spec->HealCap);
			}
		}
		else
		{
			Boost = FMath::Min(BRItems::MaxBoost, Boost + Spec->BoostAmount);
		}
	}
	UsingItem = INDEX_NONE;
	OnRep_UsingItem();
}

void UBR_BackpackComponent::TickBoost(float DeltaTime)
{
	if (Boost <= 0.f)
	{
		BoostHealAccumulator = 0.f;
		return;
	}
	// Drains fully in about three minutes; heals faster while the meter is high.
	Boost = FMath::Max(0.f, Boost - DeltaTime * 0.55f);
	BoostHealAccumulator += DeltaTime * (Boost > 60.f ? 1.2f : (Boost > 20.f ? 0.8f : 0.4f));
	if (BoostHealAccumulator >= 1.f)
	{
		if (UBR_DamageReceiverComponent* Receiver = GetReceiver())
		{
			Receiver->Heal(FMath::FloorToFloat(BoostHealAccumulator), Receiver->MaxHealth);
		}
		BoostHealAccumulator -= FMath::FloorToFloat(BoostHealAccumulator);
	}
}

void UBR_BackpackComponent::UpdateFocus()
{
	FocusedItem = nullptr;
	FocusDistance = 1.e9f;
	const APawn* Pawn = GetOwningPawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		return;
	}
	const FVector Feet = Pawn->GetActorLocation() - FVector(0.f, 0.f, 60.f);
	for (TActorIterator<ABR_ItemPickup> It(World); It; ++It)
	{
		const float D = static_cast<float>(FVector::Dist(It->GetActorLocation(), Feet));
		if (D < ABR_ItemPickup::PickupRange && D < FocusDistance)
		{
			FocusDistance = D;
			FocusedItem = *It;
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Visuals

void UBR_BackpackComponent::OnRep_Items()
{
}

void UBR_BackpackComponent::OnRep_Equipment()
{
	RefreshWornMeshes();
}

void UBR_BackpackComponent::OnRep_UsingItem()
{
	if (const UWorld* World = GetWorld())
	{
		LocalUseStart = World->GetTimeSeconds();
	}
	const FBR_ItemSpec* Spec = BRItems::Get(UsingItem);
	UseDuration = Spec ? Spec->UseTime : 0.f;
}

void UBR_BackpackComponent::RefreshWornMeshes()
{
	ACharacter* C = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = C ? C->GetMesh() : nullptr;
	if (!Body || !Body->GetSkeletalMeshAsset() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (WornMeshes.Num() != 3)
	{
		WornMeshes.SetNum(3);
	}
	const FVector4f Tune(CVarBRBagX.GetValueOnGameThread() - (VestLevel > 0 ? 2.5f : 0.f), CVarBRBagZ.GetValueOnGameThread(), CVarBRHelmetX.GetValueOnGameThread(), CVarBRHelmetZ.GetValueOnGameThread());
	if (Tune != WornTuneApplied || WornBodyAsset.Get() != Body->GetSkeletalMeshAsset() || WornTuneVersion != UBR_ItemTransforms::GetVersion())
	{
		WornTuneApplied = Tune;
		WornTuneVersion = UBR_ItemTransforms::GetVersion();
		WornBodyAsset = Body->GetSkeletalMeshAsset();
		WornLevels[0] = WornLevels[1] = WornLevels[2] = -1;
	}
	static const EBR_ItemKind Kinds[3] = { EBR_ItemKind::Backpack, EBR_ItemKind::Helmet, EBR_ItemKind::Vest };
	for (int32 i = 0; i < 3; ++i)
	{
		const int32 Level = GetLevel(Kinds[i]);
		TObjectPtr<UStaticMeshComponent>& Mesh = WornMeshes[i];
		if (Level == WornLevels[i] && (Level == 0 || Mesh))
		{
			continue;
		}
		WornLevels[i] = Level;
		const FBR_ItemSpec* Spec = BRItems::Get(BRItems::Equipment(Kinds[i], Level));
		UStaticMesh* SM = Spec ? Cast<UStaticMesh>(Spec->Mesh.TryLoad()) : nullptr;
		if (!SM)
		{
			if (Mesh)
			{
				Mesh->SetVisibility(false);
			}
			continue;
		}
		if (!Mesh)
		{
			Mesh = NewObject<UStaticMeshComponent>(C);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->RegisterComponent();
		}
		FName Bone;
		FTransform Relative;
		if (!BRBackpack::WornTransform(Body, Kinds[i], SM, VestLevel > 0, Bone, Relative))
		{
			continue;
		}
		Mesh->SetStaticMesh(SM);
		Mesh->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bone);
		Mesh->SetRelativeTransform(UBR_ItemTransforms::WornFor(Spec->Id) * Relative);
		Mesh->SetVisibility(true);
	}
}

void UBR_BackpackComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_BackpackComponent, Items);
	DOREPLIFETIME(UBR_BackpackComponent, BackpackLevel);
	DOREPLIFETIME(UBR_BackpackComponent, HelmetLevel);
	DOREPLIFETIME(UBR_BackpackComponent, VestLevel);
	DOREPLIFETIME(UBR_BackpackComponent, HelmetDurability);
	DOREPLIFETIME(UBR_BackpackComponent, VestDurability);
	DOREPLIFETIME(UBR_BackpackComponent, Boost);
	DOREPLIFETIME(UBR_BackpackComponent, UsingItem);
}

// ---------------------------------------------------------------------------------------------
// Debug

namespace BRBackpackDebug
{
	UBR_BackpackComponent* LocalBackpack(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		return Pawn ? Pawn->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
	}

	/** BR.GiveItem <id> [count] — equipment ids equip directly. */
	void GiveItem(const TArray<FString>& Args, UWorld* World)
	{
		UBR_BackpackComponent* Bag = LocalBackpack(World);
		if (!Bag || Args.Num() == 0)
		{
			return;
		}
		for (int32 i = 0; i < Args.Num(); ++i)
		{
			const int32 Item = BRItems::IndexOf(FName(*Args[i]));
			const FBR_ItemSpec* Spec = BRItems::Get(Item);
			if (!Spec)
			{
				continue;
			}
			int32 Count = Spec->PickupCount;
			if (i + 1 < Args.Num() && Args[i + 1].IsNumeric())
			{
				Count = FCString::Atoi(*Args[++i]);
			}
			if (Spec->IsEquipment())
			{
				Bag->Equip(Item);
			}
			else
			{
				Bag->AddItem(Item, Count);
			}
		}
	}

	/** BR.SpawnItems — one of every item in a ring around the player. */
	void SpawnItems(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			return;
		}
		const TArray<FBR_ItemSpec>& All = BRItems::All();
		const float Radius = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 220.f;
		for (int32 i = 0; i < All.Num(); ++i)
		{
			const float Angle = 2.f * PI * i / All.Num();
			const FVector At = Pawn->GetActorLocation() + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius;
			ABR_ItemPickup::SpawnDrop(World, i, All[i].PickupCount, At, Pawn);
		}
	}

	void UseItem(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_BackpackComponent* Bag = LocalBackpack(World))
		{
			if (Args.Num() > 0)
			{
				Bag->RequestUse(BRItems::IndexOf(FName(*Args[0])));
			}
		}
	}

	void Damage(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UBR_DamageReceiverComponent* Receiver = Pawn ? Pawn->FindComponentByClass<UBR_DamageReceiverComponent>() : nullptr;
		if (Receiver)
		{
			float Amount = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 50.f;
			if (UBR_BackpackComponent* Bag = Pawn->FindComponentByClass<UBR_BackpackComponent>())
			{
				Amount = Bag->AbsorbDamage(Amount, Args.Num() > 1 && Args[1] == TEXT("head"));
			}
			Receiver->ReceiveDamage(Amount, FVector::ForwardVector, true);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs GiveItemCmd(TEXT("BR.GiveItem"), TEXT("BR.GiveItem <id> [count] ..."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GiveItem));
	static FAutoConsoleCommandWithWorldAndArgs SpawnItemsCmd(TEXT("BR.SpawnItems"), TEXT("BR.SpawnItems [radius]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnItems));
	static FAutoConsoleCommandWithWorldAndArgs UseItemCmd(TEXT("BR.UseItem"), TEXT("BR.UseItem <id>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&UseItem));
	static FAutoConsoleCommandWithWorldAndArgs DamageCmd(TEXT("BR.DebugDamage"), TEXT("BR.DebugDamage <amount> [head]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Damage));
}
