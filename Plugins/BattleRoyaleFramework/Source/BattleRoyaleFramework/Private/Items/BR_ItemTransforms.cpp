#include "Items/BR_ItemTransforms.h"
#include "Items/BR_ItemTypes.h"
#include "Weapons/BR_GunTypes.h"
#include "UObject/UObjectGlobals.h"

namespace BRItemTransforms
{
	static uint32 Version = 1;
	static TWeakObjectPtr<const UBR_ItemTransforms> Cached;
	static bool bTried = false;

	static FTransform Lookup(const TMap<FName, FTransform>* Map, FName Id)
	{
		const FTransform* Found = Map ? Map->Find(Id) : nullptr;
		return Found ? *Found : FTransform::Identity;
	}
}

const UBR_ItemTransforms* UBR_ItemTransforms::Get()
{
	using namespace BRItemTransforms;
	if (!Cached.IsValid() && !bTried)
	{
		bTried = true;
		Cached = LoadObject<UBR_ItemTransforms>(nullptr, TEXT("/Game/BR_Tuning/DA_BR_ItemTransforms.DA_BR_ItemTransforms"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Cached.IsValid())
		{
			const_cast<UBR_ItemTransforms*>(Cached.Get())->AddToRoot();
		}
	}
	return Cached.Get();
}

FTransform UBR_ItemTransforms::GunInHandFor(FName Id)
{
	const UBR_ItemTransforms* T = Get();
	return BRItemTransforms::Lookup(T ? &T->GunInHand : nullptr, Id);
}

FTransform UBR_ItemTransforms::GunHolsteredFor(FName Id)
{
	const UBR_ItemTransforms* T = Get();
	return BRItemTransforms::Lookup(T ? &T->GunHolstered : nullptr, Id);
}

FTransform UBR_ItemTransforms::AttachmentFor(FName Id)
{
	const UBR_ItemTransforms* T = Get();
	return BRItemTransforms::Lookup(T ? &T->Attachments : nullptr, Id);
}

FTransform UBR_ItemTransforms::WornFor(FName Id)
{
	const UBR_ItemTransforms* T = Get();
	return BRItemTransforms::Lookup(T ? &T->Worn : nullptr, Id);
}

FTransform UBR_ItemTransforms::ThrowableFor(FName Id)
{
	const UBR_ItemTransforms* T = Get();
	return BRItemTransforms::Lookup(T ? &T->ThrowableInHand : nullptr, Id);
}

FTransform UBR_ItemTransforms::ParachuteOffset()
{
	const UBR_ItemTransforms* T = Get();
	return T ? T->Parachute : FTransform::Identity;
}

uint32 UBR_ItemTransforms::GetVersion()
{
	return BRItemTransforms::Version;
}

void UBR_ItemTransforms::FillMissingEntries()
{
	for (const FBR_GunSpec& Gun : BRGuns::All())
	{
		GunInHand.FindOrAdd(Gun.Id, FTransform::Identity);
		GunHolstered.FindOrAdd(Gun.Id, FTransform::Identity);
	}
	for (const FBR_ItemSpec& Item : BRItems::All())
	{
		if (Item.IsAttachment())
		{
			Attachments.FindOrAdd(Item.Id, FTransform::Identity);
		}
		else if (Item.IsEquipment())
		{
			Worn.FindOrAdd(Item.Id, FTransform::Identity);
		}
		else if (Item.IsThrowable())
		{
			ThrowableInHand.FindOrAdd(Item.Id, FTransform::Identity);
		}
	}
	GunInHand.KeySort(FNameLexicalLess());
	GunHolstered.KeySort(FNameLexicalLess());
	Attachments.KeySort(FNameLexicalLess());
	Worn.KeySort(FNameLexicalLess());
	ThrowableInHand.KeySort(FNameLexicalLess());
	MarkPackageDirty();
	++BRItemTransforms::Version;
}

#if WITH_EDITOR
void UBR_ItemTransforms::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	++BRItemTransforms::Version;
}
#endif
