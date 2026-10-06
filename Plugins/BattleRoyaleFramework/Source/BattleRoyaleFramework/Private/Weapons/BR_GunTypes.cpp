#include "Weapons/BR_GunTypes.h"

namespace
{
	const TCHAR* KinemationMesh = TEXT("/FPSAnimationPack/Meshes/Weapons/");
	const TCHAR* KinemationSfx = TEXT("/FPSAnimationPack/SFX/");

	FSoftObjectPath AssetPath(const FString& PackagePath)
	{
		return FSoftObjectPath(PackagePath + TEXT(".") + FPaths::GetBaseFilename(PackagePath));
	}

	FBR_GunSpec Make(const TCHAR* Id, const TCHAR* Name, EBR_GunClass Class)
	{
		FBR_GunSpec S;
		S.Id = Id;
		S.DisplayName = Name;
		S.Class = Class;
		switch (Class)
		{
		case EBR_GunClass::AR:      S.AdsFov = 62.f; break;
		case EBR_GunClass::SMG:     S.AdsFov = 70.f; S.HipSpread = 2.f; S.RecoilPitch = 0.3f; S.Range = 20000.f; break;
		case EBR_GunClass::LMG:     S.AdsFov = 62.f; S.HipSpread = 3.5f; S.RecoilPitch = 0.4f; break;
		case EBR_GunClass::DMR:     S.AdsFov = 40.f; S.bAutomatic = false; S.HipSpread = 3.f; S.AdsSpread = 0.15f; S.RecoilPitch = 1.2f; S.Range = 80000.f; break;
		case EBR_GunClass::Sniper:  S.AdsFov = 22.f; S.bAutomatic = false; S.bBoltAction = true; S.HipSpread = 5.f; S.AdsSpread = 0.02f; S.RecoilPitch = 2.5f; S.Range = 120000.f; S.HeadshotMultiplier = 2.5f; break;
		case EBR_GunClass::Shotgun: S.AdsFov = 78.f; S.bAutomatic = false; S.bBoltAction = true; S.HipSpread = 5.5f; S.AdsSpread = 4.f; S.RecoilPitch = 2.f; S.Pellets = 9; S.Range = 6000.f; S.HeadshotMultiplier = 1.5f; break;
		case EBR_GunClass::Pistol:  S.AdsFov = 78.f; S.bAutomatic = false; S.HipSpread = 2.f; S.AdsSpread = 0.5f; S.RecoilPitch = 0.8f; S.Range = 15000.f; S.ReloadTime = 1.6f; break;
		}
		return S;
	}

	/** Kinemation FPS pack meshes: barrel along +Y, grip at the root. */
	FBR_GunSpec Kin(const TCHAR* Id, const TCHAR* Name, EBR_GunClass Class, const TCHAR* Mesh, const TCHAR* Fire, const TCHAR* Reload, float MuzzleX, float MuzzleZ = 3.f, float SightZ = 5.5f)
	{
		FBR_GunSpec S = Make(Id, Name, Class);
		S.Mesh = AssetPath(FString(KinemationMesh) + Mesh);
		S.FireSound = AssetPath(FString(KinemationSfx) + Fire);
		if (Reload && *Reload)
		{
			S.ReloadSound = AssetPath(FString(KinemationSfx) + Reload);
		}
		S.MeshRotation = FRotator(0.f, -90.f, 0.f);
		S.MuzzlePoint = FVector(MuzzleX, 0.f, MuzzleZ);
		S.SightPoint = FVector(0.f, 0.f, SightZ);
		S.OpticPoint = FVector(6.f, 0.f, SightZ - 2.f);
		if (Class == EBR_GunClass::Pistol)
		{
			S.EyeRelief = 48.f;
		}
		return S;
	}

	TArray<FBR_GunSpec> Build()
	{
		TArray<FBR_GunSpec> G;
		using C = EBR_GunClass;

		// Assault rifles.
		{
			FBR_GunSpec S = Make(TEXT("M416"), TEXT("M416"), C::AR);
			S.Mesh = AssetPath(TEXT("/Game/Assets/Weapons/Meshes/M416/Gun/SKM_Weapon_M4"));
			S.FireSound = AssetPath(TEXT("/Game/Assets/Audio/Wave_Fire_M4"));
			S.ReloadSound = AssetPath(TEXT("/FPSAnimationPack/SFX/MX16A4/SC_MX16A4_Reload_Tac"));
			S.GripPoint = FVector(8.f, 0.f, -2.f);
			S.MuzzlePoint = FVector(64.f, 0.f, 10.f);
			S.SightPoint = FVector(4.3f, 0.f, 12.2f);
			S.OpticPoint = FVector(8.f, 0.f, 12.3f);
			S.BuiltInSight = TEXT("HoloSight");
			S.Damage = 24.f; S.RPM = 700.f; S.MagSize = 30;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Make(TEXT("AKM"), TEXT("AKM"), C::AR);
			S.Mesh = AssetPath(TEXT("/Game/Assets/Weapons/Meshes/AK47/Gun/SKM_Weapon_AK"));
			S.FireSound = AssetPath(TEXT("/Game/Assets/Audio/Wave_Fire_AK"));
			S.ReloadSound = AssetPath(TEXT("/FPSAnimationPack/SFX/AK/S_AKX200_Reload_Tac_Full"));
			S.MuzzlePoint = FVector(61.f, 0.f, 5.f);
			S.SightPoint = FVector(41.f, 0.f, 12.4f);
			S.EyeRelief = 53.f;
			S.OpticPoint = FVector(8.f, 0.f, 10.5f);
			S.Damage = 29.f; S.RPM = 600.f; S.MagSize = 30; S.RecoilPitch = 0.6f; S.RecoilYaw = 0.3f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("AKX12"), TEXT("AKX-12"), C::AR, TEXT("AKX/SKM_AKX12"), TEXT("AK/SC_AKX200_Fire"), TEXT("AK/S_AKX200_Reload_Tac_Full"), 51.f, 3.f, 5.75f);
			S.Damage = 27.f; S.RPM = 650.f; S.RecoilPitch = 0.55f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("MX16"), TEXT("MX16-A4"), C::AR, TEXT("MX16A4/SKM_MX16A4"), TEXT("MX16A4/SC_MX16A4_Fire"), TEXT("MX16A4/SC_MX16A4_Reload_Tac"), 59.f, 3.f, 6.5f);
			S.Damage = 23.f; S.RPM = 780.f; S.RecoilPitch = 0.4f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("ASVAL"), TEXT("AS VAL"), C::AR, TEXT("ASVal/SKM_AS_Val"), TEXT("ASVal/SC_Val_Fire"), TEXT("ASVal/S_AS_VAL_Reload_Tac_Full"), 60.f, 2.f, 4.f);
			S.Damage = 21.f; S.RPM = 900.f; S.MagSize = 20; S.RecoilPitch = 0.35f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("G3"), TEXT("G3"), C::AR, TEXT("G3/SKM_G3"), TEXT("G3/SC_G3_Fire"), TEXT("G3/S_G3A3_Reload_Tac"), 54.f);
			S.Damage = 33.f; S.RPM = 500.f; S.MagSize = 20; S.RecoilPitch = 0.8f;
			G.Add(S);
		}

		// SMGs.
		{
			FBR_GunSpec S = Kin(TEXT("MP5"), TEXT("MPS-5"), C::SMG, TEXT("MPS5/SKM_MPS5"), TEXT("MPS5/SC_MPS5_Fire"), TEXT("MPS5/S_MPS5_Reload_Tac_Full"), 34.f, 2.f, 5.27f);
			S.Damage = 18.f; S.RPM = 850.f; S.MagSize = 30; S.ReloadTime = 2.f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("P90"), TEXT("PDW-90"), C::SMG, TEXT("PDW90/SKM_PDW90"), TEXT("MPS5/SC_MPS5_Fire"), TEXT("PDW90/S_PDW90_Tactical_Reload_Full"), 45.f, 6.f, 9.8f);
			S.Damage = 16.f; S.RPM = 900.f; S.MagSize = 50; S.ReloadTime = 2.6f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("VECTOR"), TEXT("STRIKER-V"), C::SMG, TEXT("Striker-V/SKM_Striker-V"), TEXT("Striker-V/SC_Striker-V_Fire"), TEXT("Striker-V/S_Striker-V_Reload_Tac_Full"), 49.f, 3.f, 8.5f);
			S.Damage = 17.f; S.RPM = 1100.f; S.MagSize = 25; S.ReloadTime = 1.9f;
			G.Add(S);
		}

		// LMG.
		{
			FBR_GunSpec S = Kin(TEXT("MGX5"), TEXT("MG-X5"), C::LMG, TEXT("MGX5/SKM_MGX5"), TEXT("MGX5/SC_MGX5_Fire"), TEXT("MGX5/S_MGX5_Reload_Tac_Full"), 64.f, 3.f, 5.6f);
			// Eye at the pack's AimPoint, behind the feed cover.
			S.SightPoint.X = -13.6f;
			S.Damage = 26.f; S.RPM = 750.f; S.MagSize = 100; S.ReloadTime = 5.f;
			G.Add(S);
		}

		// DMRs.
		{
			FBR_GunSpec S = Kin(TEXT("MK14"), TEXT("MK14 EBR"), C::DMR, TEXT("Mk14EBR/SKM_MK14"), TEXT("Mk14EBR/SC_Mk14EBR_Fire"), TEXT("Mk14EBR/S_MK14_Reload_Tac_Full"), 62.f, 2.f, 3.6f);
			S.Damage = 55.f; S.RPM = 400.f; S.MagSize = 20; S.ReloadTime = 2.8f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("SVD"), TEXT("SVD"), C::DMR, TEXT("SVD/SKM_SVD"), TEXT("SVD/SC_SVD_fire"), TEXT("SVD/S_SVD_Reload_Tac"), 83.f, 3.f, 5.7f);
			S.Damage = 62.f; S.RPM = 300.f; S.MagSize = 10; S.ReloadTime = 3.f; S.AdsFov = 30.f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("M14"), TEXT("M14"), C::DMR, TEXT("M14/SKM_M14"), TEXT("Mk14EBR/SC_Mk14EBR_Fire"), TEXT("Mk14EBR/S_MK14_Reload_Tac_Full"), 62.f, 1.f, 3.f);
			// This mesh's barrel runs along -Y, unlike the rest of the pack.
			S.MeshRotation = FRotator(0.f, 90.f, 0.f);
			S.Damage = 50.f; S.RPM = 420.f; S.MagSize = 20; S.ReloadTime = 2.8f;
			G.Add(S);
		}

		// Bolt-action snipers.
		{
			FBR_GunSpec S = Kin(TEXT("KAR98K"), TEXT("KAR98K"), C::Sniper, TEXT("Kar98K/SKM_Kar98K"), TEXT("Kar98K/SC_Kar98k_Fire"), TEXT("Kar98K/S_Mosin_Reload_Bullet_Insert"), 71.f, 2.f, 2.2f);
			S.Damage = 90.f; S.RPM = 45.f; S.MagSize = 5; S.ReloadTime = 3.6f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("L96X"), TEXT("L96X"), C::Sniper, TEXT("L96X/SKM_L96X"), TEXT("L96X/SC_L96X_Fire"), TEXT("L96X/S_L96X_Reload_Wet_Full"), 82.f, 3.f, 6.4f);
			S.Damage = 100.f; S.RPM = 40.f; S.MagSize = 5; S.ReloadTime = 3.4f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Make(TEXT("AWM"), TEXT("AWM"), C::Sniper);
			S.Mesh = AssetPath(TEXT("/Game/Assets/Weapons/Meshes/AWM/Gun/SKM_Weapon_AWM"));
			S.FireSound = AssetPath(TEXT("/Game/Assets/Audio/Wave_Fire_AWM"));
			S.ReloadSound = AssetPath(TEXT("/FPSAnimationPack/SFX/L96X/S_L96X_Reload_Wet_Full"));
			S.MuzzlePoint = FVector(92.f, 0.f, 9.f);
			S.SightPoint = FVector(10.f, 0.f, 15.f);
			S.OpticPoint = FVector(10.f, 0.f, 10.9f);
			S.Damage = 120.f; S.RPM = 38.f; S.MagSize = 5; S.ReloadTime = 3.8f; S.AdsFov = 16.f;
			G.Add(S);
		}

		// Shotguns.
		{
			FBR_GunSpec S = Kin(TEXT("DRAKE12"), TEXT("DRAKE-12"), C::Shotgun, TEXT("Drake-12/SKM_Drake-12"), TEXT("Drake-12/SC_Drake-12_Fire"), TEXT("Drake-12/S_Drake-12_Reload_Dry_Full"), 71.f, 3.f, 5.6f);
			S.Damage = 12.f; S.RPM = 70.f; S.MagSize = 6; S.ReloadTime = 3.f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("KSG"), TEXT("KXG-12"), C::Shotgun, TEXT("KXG12/SKM_KXG12"), TEXT("KXG12/SC_KXG12_Fire"), TEXT("KXG12/S_KXG12_Reload_Start"), 33.f, 5.f, 10.f);
			S.Damage = 11.f; S.RPM = 80.f; S.MagSize = 12; S.ReloadTime = 3.4f;
			G.Add(S);
		}

		// Pistols.
		{
			FBR_GunSpec S = Kin(TEXT("M1911"), TEXT("M1911"), C::Pistol, TEXT("M1911/SKM_M1911A1"), TEXT("X18/SC_X18_Fire"), TEXT("M1911/S_M1911_Reload_Tac_Sound"), 13.f, 2.f, 1.6f);
			S.Damage = 24.f; S.RPM = 380.f; S.MagSize = 8;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("X18"), TEXT("X18"), C::Pistol, TEXT("X18/SKM_SK_X18"), TEXT("X18/SC_X18_Fire"), TEXT("X18/S_X18_Reload_Tac_Full"), 11.f, 2.f, 3.f);
			S.Damage = 18.f; S.RPM = 900.f; S.MagSize = 17; S.bAutomatic = true; S.RecoilPitch = 0.45f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("DEAGLE"), TEXT("DGL-50"), C::Pistol, TEXT("DGL50/SKM_DGL50"), TEXT("DGL50/SC_DGL50_Fire"), TEXT("DGL50/S_DGL50_Reload_Wet_Full"), 20.f, 2.f, 4.f);
			S.Damage = 45.f; S.RPM = 200.f; S.MagSize = 7; S.RecoilPitch = 1.8f;
			G.Add(S);
		}
		{
			FBR_GunSpec S = Kin(TEXT("VIPER357"), TEXT("VIPER .357"), C::Pistol, TEXT("Viper-357/SKM_Viper-357"), TEXT("Viper-357/SC_Pytohn_Fire"), TEXT("Viper-357/S_Viper-357_Reload_Empty_Full"), 20.f, 2.f, 2.2f);
			S.Damage = 52.f; S.RPM = 150.f; S.MagSize = 6; S.RecoilPitch = 2.f; S.ReloadTime = 2.6f;
			G.Add(S);
		}

		struct FAmmoOf { const TCHAR* Gun; const TCHAR* Ammo; };
		static const FAmmoOf AmmoTable[] =
		{
			{ TEXT("M416"), TEXT("Ammo556") }, { TEXT("AKM"), TEXT("Ammo762") }, { TEXT("AKX12"), TEXT("Ammo762") },
			{ TEXT("MX16"), TEXT("Ammo556") }, { TEXT("ASVAL"), TEXT("Ammo9mm") }, { TEXT("G3"), TEXT("Ammo762") },
			{ TEXT("MP5"), TEXT("Ammo9mm") }, { TEXT("P90"), TEXT("Ammo9mm") }, { TEXT("VECTOR"), TEXT("Ammo45") },
			{ TEXT("MGX5"), TEXT("Ammo556") }, { TEXT("MK14"), TEXT("Ammo762") }, { TEXT("SVD"), TEXT("Ammo762") },
			{ TEXT("M14"), TEXT("Ammo762") }, { TEXT("KAR98K"), TEXT("Ammo762") }, { TEXT("L96X"), TEXT("Ammo300") },
			{ TEXT("AWM"), TEXT("Ammo300") }, { TEXT("DRAKE12"), TEXT("Ammo12g") }, { TEXT("KSG"), TEXT("Ammo12g") },
			{ TEXT("M1911"), TEXT("Ammo45") }, { TEXT("X18"), TEXT("Ammo9mm") }, { TEXT("DEAGLE"), TEXT("Ammo45") },
			{ TEXT("VIPER357"), TEXT("Ammo45") },
		};
		for (FBR_GunSpec& S : G)
		{
			for (const FAmmoOf& A : AmmoTable)
			{
				if (S.Id == FName(A.Gun))
				{
					S.Ammo = A.Ammo;
				}
			}
		}

		// Left palm on the handguard, measured on side-view renders (canonical space).
		struct FSupportOf { const TCHAR* Gun; FVector Point; };
		static const FSupportOf SupportTable[] =
		{
			{ TEXT("M416"), FVector(33.f, 0.f, 1.f) }, { TEXT("AKM"), FVector(33.f, 0.f, 2.f) }, { TEXT("AKX12"), FVector(32.f, 0.f, -2.f) },
			{ TEXT("MX16"), FVector(28.f, 0.f, -3.f) }, { TEXT("ASVAL"), FVector(30.f, 0.f, -3.f) }, { TEXT("G3"), FVector(32.f, 0.f, -3.f) },
			{ TEXT("MP5"), FVector(24.f, 0.f, -3.5f) }, { TEXT("P90"), FVector(32.f, 0.f, -4.f) }, { TEXT("VECTOR"), FVector(32.f, 0.f, -3.f) },
			{ TEXT("MGX5"), FVector(35.f, 0.f, -3.f) }, { TEXT("MK14"), FVector(35.f, 0.f, -3.f) }, { TEXT("SVD"), FVector(38.f, 0.f, -3.f) },
			{ TEXT("M14"), FVector(32.f, 0.f, -4.f) }, { TEXT("KAR98K"), FVector(30.f, 0.f, -3.f) }, { TEXT("L96X"), FVector(30.f, 0.f, -5.f) },
			{ TEXT("AWM"), FVector(25.f, 0.f, 0.f) }, { TEXT("DRAKE12"), FVector(28.f, 0.f, -3.f) }, { TEXT("KSG"), FVector(24.f, 0.f, -2.f) },
			{ TEXT("M1911"), FVector(1.f, -3.5f, -4.f) }, { TEXT("X18"), FVector(1.f, -3.5f, -4.f) }, { TEXT("DEAGLE"), FVector(1.f, -3.5f, -4.f) },
			{ TEXT("VIPER357"), FVector(1.f, -3.5f, -4.f) },
		};
		for (FBR_GunSpec& S : G)
		{
			for (const FSupportOf& P : SupportTable)
			{
				if (S.Id == FName(P.Gun))
				{
					S.SupportPoint = P.Point;
				}
			}
		}
		return G;
	}
}

namespace BRGuns
{
	const TArray<FBR_GunSpec>& All()
	{
		static const TArray<FBR_GunSpec> Guns = Build();
		return Guns;
	}

	const FBR_GunSpec* Get(int32 Index)
	{
		const TArray<FBR_GunSpec>& Guns = All();
		return Guns.IsValidIndex(Index) ? &Guns[Index] : nullptr;
	}

	int32 IndexOf(FName Id)
	{
		const TArray<FBR_GunSpec>& Guns = All();
		for (int32 i = 0; i < Guns.Num(); ++i)
		{
			if (Guns[i].Id == Id)
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	const TCHAR* ClassLabel(EBR_GunClass Class)
	{
		switch (Class)
		{
		case EBR_GunClass::AR:      return TEXT("AR");
		case EBR_GunClass::SMG:     return TEXT("SMG");
		case EBR_GunClass::LMG:     return TEXT("LMG");
		case EBR_GunClass::DMR:     return TEXT("DMR");
		case EBR_GunClass::Sniper:  return TEXT("SNIPER");
		case EBR_GunClass::Shotgun: return TEXT("SHOTGUN");
		case EBR_GunClass::Pistol:  return TEXT("PISTOL");
		}
		return TEXT("");
	}

	int32 RandomLootIndex(FRandomStream& Rng)
	{
		static const float ClassWeight[] = { 30.f, 20.f, 5.f, 10.f, 7.f, 12.f, 16.f };
		const TArray<FBR_GunSpec>& Guns = All();
		TArray<int32, TInlineAllocator<8>> PerClass;
		PerClass.SetNumZeroed(7);
		for (const FBR_GunSpec& S : Guns)
		{
			++PerClass[(int32)S.Class];
		}
		float Total = 0.f;
		for (const FBR_GunSpec& S : Guns)
		{
			Total += ClassWeight[(int32)S.Class] / PerClass[(int32)S.Class];
		}
		float Pick = Rng.FRandRange(0.f, Total);
		for (int32 i = 0; i < Guns.Num(); ++i)
		{
			Pick -= ClassWeight[(int32)Guns[i].Class] / PerClass[(int32)Guns[i].Class];
			if (Pick <= 0.f)
			{
				return i;
			}
		}
		return Guns.Num() - 1;
	}
}
