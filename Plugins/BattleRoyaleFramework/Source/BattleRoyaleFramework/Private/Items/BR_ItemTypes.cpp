#include "Items/BR_ItemTypes.h"

namespace
{
	FSoftObjectPath AssetPath(const FString& PackagePath)
	{
		return FSoftObjectPath(PackagePath + TEXT(".") + FPaths::GetBaseFilename(PackagePath));
	}

	const TCHAR* PropRoot = TEXT("/Game/Assets/Prop/Meshes/");
	const TCHAR* IconRoot = TEXT("/Game/Assets/Icons/");

	FBR_ItemSpec Make(const TCHAR* Id, const TCHAR* Name, EBR_ItemKind Kind, const TCHAR* Mesh, const TCHAR* Icon, const FLinearColor& Color)
	{
		FBR_ItemSpec S;
		S.Id = Id;
		S.DisplayName = Name;
		S.Kind = Kind;
		S.Mesh = AssetPath(FString(PropRoot) + Mesh);
		if (Icon && *Icon)
		{
			S.Icon = AssetPath(FString(IconRoot) + Icon);
		}
		S.Color = Color;
		return S;
	}

	FBR_ItemSpec Ammo(const TCHAR* Id, const TCHAR* Name, const TCHAR* Mesh, const TCHAR* Icon, const FLinearColor& Color, float Weight, int32 Count)
	{
		FBR_ItemSpec S = Make(Id, Name, EBR_ItemKind::Ammo, Mesh, Icon, Color);
		S.Weight = Weight;
		S.PickupCount = Count;
		return S;
	}

	TArray<FBR_ItemSpec> Build()
	{
		using K = EBR_ItemKind;
		TArray<FBR_ItemSpec> I;
		const FLinearColor AmmoGold(0.95f, 0.75f, 0.3f);

		I.Add(Ammo(TEXT("Ammo556"), TEXT("5.56mm"), TEXT("Ammo/M_Prop_AmmoBox_556"), TEXT("Ammo/icon_ammo_556mm"), FLinearColor(0.55f, 0.85f, 0.35f), 0.5f, 30));
		I.Add(Ammo(TEXT("Ammo762"), TEXT("7.62mm"), TEXT("Ammo/M_Prop_AmmoBox_762"), TEXT("Ammo/icon_ammo_762mm"), FLinearColor(1.f, 0.55f, 0.25f), 0.7f, 30));
		I.Add(Ammo(TEXT("Ammo9mm"), TEXT("9mm"), TEXT("Ammo/M_Prop_AmmoBox_556"), nullptr, FLinearColor(0.95f, 0.9f, 0.4f), 0.375f, 30));
		I.Add(Ammo(TEXT("Ammo45"), TEXT(".45 ACP"), TEXT("Ammo/M_Prop_AmmoBox_762"), nullptr, FLinearColor(0.7f, 0.5f, 0.95f), 0.4f, 25));
		I.Add(Ammo(TEXT("Ammo12g"), TEXT("12 Gauge"), TEXT("Ammo/M_Prop_AmmoBox_762"), nullptr, FLinearColor(0.95f, 0.3f, 0.3f), 1.25f, 10));
		I.Add(Ammo(TEXT("Ammo300"), TEXT(".300 Magnum"), TEXT("Ammo/M_Prop_AmmoBox_556"), nullptr, AmmoGold, 1.f, 10));

		{
			FBR_ItemSpec S = Make(TEXT("Bandage"), TEXT("Bandage"), K::Heal, TEXT("Health/M_Prop_Health_Bandage"), TEXT("Health/icon_Heal_Bandage"), FLinearColor(0.9f, 0.9f, 0.9f));
			S.Weight = 2.f; S.PickupCount = 5; S.UseTime = 4.f; S.HealAmount = 10.f; S.HealCap = 75.f;
			I.Add(S);
		}
		{
			FBR_ItemSpec S = Make(TEXT("FirstAid"), TEXT("First Aid Kit"), K::Heal, TEXT("Health/M_Prop_Health_FirstAidPack"), TEXT("Health/icon_Heal_FirstAid"), FLinearColor(0.95f, 0.35f, 0.3f));
			S.Weight = 10.f; S.UseTime = 6.f; S.HealAmount = 75.f; S.HealCap = 75.f;
			I.Add(S);
		}
		{
			FBR_ItemSpec S = Make(TEXT("MedKit"), TEXT("Med Kit"), K::Heal, TEXT("Health/M_Prop_Health_MedKit"), TEXT("Health/icon_Heal_MedKit"), FLinearColor(1.f, 0.2f, 0.2f));
			S.Weight = 20.f; S.UseTime = 8.f; S.HealAmount = 100.f; S.HealCap = 100.f;
			I.Add(S);
		}
		{
			FBR_ItemSpec S = Make(TEXT("EnergyDrink"), TEXT("Energy Drink"), K::Boost, TEXT("Boost/M_Prop_Boost_Drink"), TEXT("Health/icon_Boost_EnergyDrink"), FLinearColor(0.35f, 0.75f, 1.f));
			S.Weight = 4.f; S.UseTime = 4.f; S.BoostAmount = 40.f;
			I.Add(S);
		}
		{
			FBR_ItemSpec S = Make(TEXT("Painkiller"), TEXT("Painkiller"), K::Boost, TEXT("Boost/M_Prop_Boost_PillsJar"), TEXT("Health/icon_Boost_PainKiller"), FLinearColor(0.35f, 0.9f, 0.75f));
			S.Weight = 10.f; S.UseTime = 6.f; S.BoostAmount = 60.f;
			I.Add(S);
		}
		{
			FBR_ItemSpec S = Make(TEXT("Adrenaline"), TEXT("Adrenaline Syringe"), K::Boost, TEXT("Boost/M_Prop_Boost_Injection"), TEXT("Health/icon_Boost_AdrenalineSyringe"), FLinearColor(1.f, 0.85f, 0.2f));
			S.Weight = 20.f; S.UseTime = 8.f; S.BoostAmount = 100.f;
			I.Add(S);
		}

		{
			const TCHAR* NadeIcon = TEXT("/Game/UI/Icons/grenade-xxl.grenade-xxl");
			FBR_ItemSpec Frag = Make(TEXT("FragGrenade"), TEXT("Frag Grenade"), K::Throwable, TEXT(""), nullptr, FLinearColor(0.55f, 0.75f, 0.35f));
			Frag.Mesh = FSoftObjectPath(TEXT("/Game/DreamscapeSeries/DreamscapeCastle/Meshes/Props/Combat/SM_CannonBall.SM_CannonBall"));
			Frag.MeshScale = 0.11f; Frag.Icon = FSoftObjectPath(NadeIcon); Frag.Weight = 12.f;
			I.Add(Frag);

			FBR_ItemSpec Molotov = Make(TEXT("Molotov"), TEXT("Molotov Cocktail"), K::Throwable, TEXT(""), nullptr, FLinearColor(1.f, 0.5f, 0.15f));
			Molotov.Mesh = FSoftObjectPath(TEXT("/Game/Ghost_Town_VOL4/Meshes/Set_Dressing/SM_GlassBottle_01.SM_GlassBottle_01"));
			Molotov.Icon = FSoftObjectPath(NadeIcon); Molotov.Weight = 12.f;
			I.Add(Molotov);

			FBR_ItemSpec Smoke = Make(TEXT("SmokeGrenade"), TEXT("Smoke Grenade"), K::Throwable, TEXT(""), nullptr, FLinearColor(0.75f, 0.8f, 0.85f));
			Smoke.Mesh = FSoftObjectPath(TEXT("/Game/ModularNeighborhood/Models/Props/House_Props/SM_Drinks_Can_01.SM_Drinks_Can_01"));
			Smoke.MeshScale = 0.75f; Smoke.Icon = FSoftObjectPath(NadeIcon); Smoke.Weight = 10.f;
			I.Add(Smoke);
		}

		static const TCHAR* BagIcons[3] = { TEXT("Equipment/icon_equipment_Back_E_01"), TEXT("Equipment/icon_equipment_Back_F_02"), TEXT("Equipment/icon_equipment_Back_C_01") };
		static const TCHAR* HelmetIcons[3] = { TEXT("Equipment/icon_equipment_Head_E_02"), TEXT("Equipment/icon_equipment_Head_F_02"), TEXT("Equipment/icon_equipment_Head_G_01") };
		static const TCHAR* VestIcons[3] = { TEXT("Equipment/icon_equipment_Armor_E_01_Lv1"), TEXT("Equipment/icon_equipment_Armor_D_01_Lv2"), TEXT("Equipment/icon_equipment_Armor_C_01_Lv3") };
		static const FLinearColor LevelColors[3] = { FLinearColor(0.85f, 0.85f, 0.85f), FLinearColor(0.35f, 0.65f, 1.f), FLinearColor(0.75f, 0.4f, 1.f) };
		static const float BagCapacity[3] = { 150.f, 200.f, 250.f };
		static const float HelmetDurability[3] = { 80.f, 150.f, 230.f };
		static const float VestDurability[3] = { 200.f, 220.f, 250.f };
		static const float Reduction[3] = { 0.3f, 0.4f, 0.55f };
		for (int32 L = 0; L < 3; ++L)
		{
			const FString Lv = FString::Printf(TEXT("%d"), L + 1);
			FBR_ItemSpec Bag = Make(*(TEXT("Backpack") + Lv), *(TEXT("Backpack (Lv.") + Lv + TEXT(")")), K::Backpack,
				*(TEXT("Backpack/M_Prop_Backpack") + Lv + TEXT("_Female")), BagIcons[L], LevelColors[L]);
			Bag.Level = L + 1; Bag.Weight = 0.f; Bag.Capacity = BagCapacity[L];
			I.Add(Bag);

			FBR_ItemSpec Helmet = Make(*(TEXT("Helmet") + Lv), *(TEXT("Helmet (Lv.") + Lv + TEXT(")")), K::Helmet,
				*(TEXT("Helmet/M_Prop_Helmet") + Lv), HelmetIcons[L], LevelColors[L]);
			Helmet.Level = L + 1; Helmet.Weight = 0.f; Helmet.Durability = HelmetDurability[L]; Helmet.Reduction = Reduction[L];
			I.Add(Helmet);

			FBR_ItemSpec Vest = Make(*(TEXT("Vest") + Lv), *(TEXT("Police Vest (Lv.") + Lv + TEXT(")")), K::Vest,
				*(TEXT("Armor/M_Prop_Armor") + Lv + TEXT("_Female")), VestIcons[L], LevelColors[L]);
			Vest.Level = L + 1; Vest.Weight = 0.f; Vest.Capacity = 50.f; Vest.Durability = VestDurability[L]; Vest.Reduction = Reduction[L];
			I.Add(Vest);
		}

		{
			const FString AccRoot = TEXT("/Game/Assets/Weapons/Meshes/Accessories/");
			const FLinearColor AccColor(0.95f, 0.8f, 0.45f);
			auto Acc = [&](const TCHAR* Id, const TCHAR* Name, EBR_AttachSlot Slot, const TCHAR* Mesh, const TCHAR* Icon)
			{
				FBR_ItemSpec S = Make(Id, Name, K::Attachment, TEXT(""), Icon, AccColor);
				S.Mesh = AssetPath(AccRoot + Mesh);
				S.AttachSlot = Slot;
				S.Weight = 1.f;
				return S;
			};
			FBR_ItemSpec Holo = Acc(TEXT("HoloSight"), TEXT("Holographic Sight"), EBR_AttachSlot::Sight, TEXT("Sight/M_Acc_Sight_EOTech"), TEXT("Accessories/icon_attach_Upper_Holosight"));
			Holo.LensHeight = 5.4f; Holo.EyeRelief = 24.f;
			I.Add(Holo);
			FBR_ItemSpec Acog = Acc(TEXT("Scope4x"), TEXT("4x ACOG Scope"), EBR_AttachSlot::Sight, TEXT("Sight/M_Acc_Sight_ACOG"), TEXT("Accessories/icon_attach_Upper_ACOG_01"));
			Acog.LensHeight = 4.4f; Acog.EyeRelief = 14.f; Acog.ScopeFov = 20.f;
			I.Add(Acog);
			FBR_ItemSpec Supp = Acc(TEXT("Suppressor"), TEXT("Suppressor"), EBR_AttachSlot::Muzzle, TEXT("Muzzle/M_Acc_Muzzle_Silencer_Rifle"), TEXT("Accessories/icon_attach_Muzzle_Suppressor_Large"));
			Supp.bSuppressor = true; Supp.RecoilScale = 0.9f;
			I.Add(Supp);
			FBR_ItemSpec Comp = Acc(TEXT("Compensator"), TEXT("Compensator"), EBR_AttachSlot::Muzzle, TEXT("Muzzle/M_Acc_Muzzle_Compensator_Rifle"), TEXT("Accessories/icon_attach_Muzzle_Compensator_Large"));
			Comp.RecoilScale = 0.75f;
			I.Add(Comp);
			FBR_ItemSpec Grip = Acc(TEXT("Foregrip"), TEXT("Vertical Foregrip"), EBR_AttachSlot::Grip, TEXT("Grip/M_Acc_VerticalGrip"), TEXT("Accessories/icon_attach_Lower_Foregrip"));
			Grip.RecoilScale = 0.8f;
			I.Add(Grip);
		}
		return I;
	}
}

namespace BRItems
{
	const TArray<FBR_ItemSpec>& All()
	{
		static const TArray<FBR_ItemSpec> Items = Build();
		return Items;
	}

	const FBR_ItemSpec* Get(int32 Index)
	{
		const TArray<FBR_ItemSpec>& Items = All();
		return Items.IsValidIndex(Index) ? &Items[Index] : nullptr;
	}

	int32 IndexOf(FName Id)
	{
		const TArray<FBR_ItemSpec>& Items = All();
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			if (Items[i].Id == Id)
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	int32 Equipment(EBR_ItemKind Kind, int32 Level)
	{
		const TArray<FBR_ItemSpec>& Items = All();
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			if (Items[i].Kind == Kind && Items[i].Level == Level)
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	int32 RandomLootIndex(FRandomStream& Rng)
	{
		struct FWeighted { const TCHAR* Id; float Weight; };
		static const FWeighted Table[] =
		{
			{ TEXT("Bandage"), 14.f }, { TEXT("FirstAid"), 7.f }, { TEXT("MedKit"), 1.5f },
			{ TEXT("EnergyDrink"), 8.f }, { TEXT("Painkiller"), 5.f }, { TEXT("Adrenaline"), 1.f },
			{ TEXT("Backpack1"), 7.f }, { TEXT("Backpack2"), 4.f }, { TEXT("Backpack3"), 1.2f },
			{ TEXT("Helmet1"), 7.f }, { TEXT("Helmet2"), 4.f }, { TEXT("Helmet3"), 1.f },
			{ TEXT("Vest1"), 7.f }, { TEXT("Vest2"), 4.f }, { TEXT("Vest3"), 1.f },
			{ TEXT("FragGrenade"), 7.f }, { TEXT("Molotov"), 5.f }, { TEXT("SmokeGrenade"), 5.f },
			{ TEXT("HoloSight"), 6.f }, { TEXT("Scope4x"), 3.f }, { TEXT("Suppressor"), 3.f },
			{ TEXT("Compensator"), 5.f }, { TEXT("Foregrip"), 5.f },
		};
		float Total = 0.f;
		for (const FWeighted& W : Table)
		{
			Total += W.Weight;
		}
		float Roll = Rng.FRandRange(0.f, Total);
		for (const FWeighted& W : Table)
		{
			Roll -= W.Weight;
			if (Roll <= 0.f)
			{
				return IndexOf(W.Id);
			}
		}
		return IndexOf(TEXT("Bandage"));
	}

	const TCHAR* KindLabel(EBR_ItemKind Kind)
	{
		switch (Kind)
		{
		case EBR_ItemKind::Ammo:     return TEXT("AMMO");
		case EBR_ItemKind::Heal:     return TEXT("HEAL");
		case EBR_ItemKind::Boost:    return TEXT("BOOST");
		case EBR_ItemKind::Backpack: return TEXT("BACKPACK");
		case EBR_ItemKind::Helmet:   return TEXT("HELMET");
		case EBR_ItemKind::Vest:     return TEXT("VEST");
		case EBR_ItemKind::Throwable: return TEXT("THROWABLE");
		case EBR_ItemKind::Attachment: return TEXT("ATTACHMENT");
		}
		return TEXT("");
	}
}
