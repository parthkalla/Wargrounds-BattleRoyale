"""
BattleRoyaleFramework — Generate organized Blueprint assets INTO THE PLUGIN CONTENT.

Target mount: /BattleRoyaleFramework/...
Disk path:    Plugins/BattleRoyaleFramework/Content/...

How to run (Unreal Editor):
  1. Enable: Python Editor Script Plugin + Editor Scripting Utilities
  2. Restart Editor if needed
  3. Output Log:
       py "D:/Wargrounds/Plugins/BattleRoyaleFramework/Content/Editor/Generate_BR_Blueprints.py"
  4. Content Browser → show Plugin content → BattleRoyaleFramework
"""

import unreal


# Plugin content root (NOT /Game/)
ROOT = "/BattleRoyaleFramework"

FOLDERS = [
    f"{ROOT}/Blueprints/Game",
    f"{ROOT}/Blueprints/Character",
    f"{ROOT}/Blueprints/Actors",
    f"{ROOT}/Blueprints/Vehicles",
    f"{ROOT}/Blueprints/UI",
    f"{ROOT}/Data/MatchRules",
    f"{ROOT}/Data/Weapons",
    f"{ROOT}/Data/Loot",
    f"{ROOT}/Data/Powers",
    f"{ROOT}/Data/Animations",
    f"{ROOT}/Data/Zones",
    f"{ROOT}/Maps",
]


BLUEPRINTS = [
    (f"{ROOT}/Blueprints/Game/BP_BR_GameMode",           "/Script/BattleRoyaleFramework.BR_GameMode"),
    (f"{ROOT}/Blueprints/Game/BP_BR_GameState",          "/Script/BattleRoyaleFramework.BR_GameState"),
    (f"{ROOT}/Blueprints/Game/BP_BR_PlayerController",   "/Script/BattleRoyaleFramework.BR_PlayerController"),
    (f"{ROOT}/Blueprints/Game/BP_BR_PlayerState",        "/Script/BattleRoyaleFramework.BR_PlayerState"),
    (f"{ROOT}/Blueprints/Game/BP_BR_HUD",                "/Script/BattleRoyaleFramework.BR_HUD"),
    (f"{ROOT}/Blueprints/Character/BP_BR_Character",     "/Script/BattleRoyaleFramework.BR_Character"),
    (f"{ROOT}/Blueprints/Actors/BP_BR_Aeroplane",        "/Script/BattleRoyaleFramework.BR_Aeroplane"),
    (f"{ROOT}/Blueprints/Actors/BP_BR_LootPickup",       "/Script/BattleRoyaleFramework.LootPickup"),
    (f"{ROOT}/Blueprints/Actors/BP_BR_LootSpawnZone",    "/Script/BattleRoyaleFramework.BR_LootSpawnZone"),
    (f"{ROOT}/Blueprints/Actors/BP_BR_VehicleSpawner",   "/Script/BattleRoyaleFramework.BR_VehicleSpawner"),
    (f"{ROOT}/Blueprints/Vehicles/BP_BR_Vehicle_Base",       "/Script/BattleRoyaleFramework.BR_VehicleBase"),
    (f"{ROOT}/Blueprints/Vehicles/BP_BR_Vehicle_Tank",       "/Script/BattleRoyaleFramework.BR_Vehicle_Tank"),
    (f"{ROOT}/Blueprints/Vehicles/BP_BR_Vehicle_Helicopter", "/Script/BattleRoyaleFramework.BR_Vehicle_Helicopter"),
    (f"{ROOT}/Blueprints/Vehicles/BP_BR_Vehicle_FighterJet", "/Script/BattleRoyaleFramework.BR_Vehicle_FighterJet"),
]


DATA_ASSETS = [
    (f"{ROOT}/Data/MatchRules/DA_MatchRules_Classic_Solo",  "/Script/BattleRoyaleFramework.DA_BR_MatchRules"),
    (f"{ROOT}/Data/MatchRules/DA_MatchRules_Classic_Trio",  "/Script/BattleRoyaleFramework.DA_BR_MatchRules"),
    (f"{ROOT}/Data/MatchRules/DA_MatchRules_Classic_Squad", "/Script/BattleRoyaleFramework.DA_BR_MatchRules"),
    (f"{ROOT}/Data/MatchRules/DA_MatchRules_Powers_Squad",  "/Script/BattleRoyaleFramework.DA_BR_MatchRules"),
    (f"{ROOT}/Data/MatchRules/DA_MatchRules_WarGrounds",    "/Script/BattleRoyaleFramework.DA_BR_MatchRules"),
    (f"{ROOT}/Data/Weapons/DA_WeaponStats_AssaultRifle", "/Script/BattleRoyaleFramework.DA_BR_WeaponStats"),
    (f"{ROOT}/Data/Weapons/DA_WeaponStats_SMG",          "/Script/BattleRoyaleFramework.DA_BR_WeaponStats"),
    (f"{ROOT}/Data/Weapons/DA_WeaponStats_Pistol",       "/Script/BattleRoyaleFramework.DA_BR_WeaponStats"),
    (f"{ROOT}/Data/Weapons/DA_WeaponStats_Sniper",       "/Script/BattleRoyaleFramework.DA_BR_WeaponStats"),
    (f"{ROOT}/Data/Loot/DA_Loot_AssaultRifle", "/Script/BattleRoyaleFramework.DA_BR_LootItem"),
    (f"{ROOT}/Data/Loot/DA_Loot_SMG",          "/Script/BattleRoyaleFramework.DA_BR_LootItem"),
    (f"{ROOT}/Data/Loot/DA_Loot_Pistol",       "/Script/BattleRoyaleFramework.DA_BR_LootItem"),
    (f"{ROOT}/Data/Loot/DA_Loot_Sniper",       "/Script/BattleRoyaleFramework.DA_BR_LootItem"),
    (f"{ROOT}/Data/Loot/DA_Loot_Power_Dash",   "/Script/BattleRoyaleFramework.DA_BR_LootItem"),
    (f"{ROOT}/Data/Powers/DA_Power_Dash",        "/Script/BattleRoyaleFramework.DA_BR_Power"),
    (f"{ROOT}/Data/Powers/DA_Power_ShieldBurst", "/Script/BattleRoyaleFramework.DA_BR_Power"),
    (f"{ROOT}/Data/Powers/DA_Power_HealAura",    "/Script/BattleRoyaleFramework.DA_BR_Power"),
    (f"{ROOT}/Data/Animations/DA_CharacterAnims_Default", "/Script/BattleRoyaleFramework.DA_BR_CharacterAnims"),
]


def _ensure_folder(path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)
        unreal.log(f"[BR] Created folder: {path}")


def _asset_exists(path: str) -> bool:
    return unreal.EditorAssetLibrary.does_asset_exist(path)


def _load_class(class_path: str):
    cls = unreal.load_class(None, class_path)
    if cls is None:
        cls = unreal.find_object(None, class_path)
    return cls


def create_blueprint(asset_path: str, parent_class_path: str) -> bool:
    if _asset_exists(asset_path):
        unreal.log_warning(f"[BR] Skip existing BP: {asset_path}")
        return False

    parent = _load_class(parent_class_path)
    if parent is None:
        unreal.log_error(f"[BR] Parent class not found: {parent_class_path}")
        return False

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)

    asset_name = asset_path.split("/")[-1]
    package_path = "/".join(asset_path.split("/")[:-1])

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    bp = asset_tools.create_asset(asset_name, package_path, unreal.Blueprint, factory)
    if bp is None:
        unreal.log_error(f"[BR] Failed to create BP: {asset_path}")
        return False

    unreal.EditorAssetLibrary.save_asset(asset_path)
    unreal.log(f"[BR] Created BP: {asset_path}")
    return True


def create_data_asset(asset_path: str, class_path: str) -> bool:
    if _asset_exists(asset_path):
        unreal.log_warning(f"[BR] Skip existing DA: {asset_path}")
        return False

    da_class = _load_class(class_path)
    if da_class is None:
        unreal.log_error(f"[BR] DataAsset class not found: {class_path}")
        return False

    factory = unreal.DataAssetFactory()
    try:
        factory.set_editor_property("data_asset_class", da_class)
    except Exception:
        try:
            factory.set_editor_property("DataAssetClass", da_class)
        except Exception as ex:
            unreal.log_error(f"[BR] Could not set DataAsset factory class: {ex}")
            return False

    asset_name = asset_path.split("/")[-1]
    package_path = "/".join(asset_path.split("/")[:-1])

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset = asset_tools.create_asset(asset_name, package_path, da_class, factory)
    if asset is None:
        unreal.log_error(f"[BR] Failed to create DA: {asset_path}")
        return False

    unreal.EditorAssetLibrary.save_asset(asset_path)
    unreal.log(f"[BR] Created DA: {asset_path}")
    return True


def wire_gamemode_hints():
    unreal.log("[BR] Open /BattleRoyaleFramework/Blueprints/Game/BP_BR_GameMode and set:")
    unreal.log("     MatchRules -> DA_MatchRules_Classic_Solo (or Trio/Squad/WarGrounds)")
    unreal.log("     Default Pawn Class -> BP_BR_Character")
    unreal.log("     Player Controller Class -> BP_BR_PlayerController")
    unreal.log("     Map World Settings GameMode Override -> BP_BR_GameMode")


def main():
    unreal.log("========== BR Plugin Content Generator START ==========")
    unreal.log(f"[BR] Target plugin content root: {ROOT}")

    for folder in FOLDERS:
        _ensure_folder(folder)

    created_bp = 0
    for path, parent in BLUEPRINTS:
        if create_blueprint(path, parent):
            created_bp += 1

    created_da = 0
    for path, cls in DATA_ASSETS:
        if create_data_asset(path, cls):
            created_da += 1

    wire_gamemode_hints()
    unreal.EditorAssetLibrary.save_directory(ROOT)
    unreal.log(f"[BR] Done. BPs created: {created_bp}, DataAssets: {created_da}")
    unreal.log("========== BR Plugin Content Generator END ==========")


if __name__ == "__main__":
    main()
