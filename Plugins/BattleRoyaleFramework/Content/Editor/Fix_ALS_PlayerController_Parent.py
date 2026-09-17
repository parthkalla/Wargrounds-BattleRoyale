"""
Fix ALS_Player_Controller parent after MTPSCombat was disabled.
Reparents to ABR_PlayerController (BattleRoyaleFramework).
"""
import unreal

ALS_PC = "/BattleRoyaleFramework/AdvancedLocomotionV4/Blueprints/CharacterLogic/ALS_Player_Controller"
NEW_PARENT = "/Script/BattleRoyaleFramework.BR_PlayerController"


def main():
    unreal.log("========== Fix ALS PlayerController Parent START ==========")

    parent_cls = unreal.load_class(None, NEW_PARENT)
    if not parent_cls:
        # Alternate load path
        parent_cls = unreal.EditorAssetLibrary.load_blueprint_class(NEW_PARENT) if hasattr(unreal.EditorAssetLibrary, "load_blueprint_class") else None
    if not parent_cls:
        parent_cls = unreal.load_object(None, NEW_PARENT)

    if not parent_cls:
        unreal.log_error(f"[BR] Could not load parent class: {NEW_PARENT}")
        unreal.log("========== Fix ALS PlayerController Parent FAIL ==========")
        return

    unreal.log(f"[BR] New parent: {parent_cls.get_name()}")

    bp = unreal.EditorAssetLibrary.load_asset(ALS_PC)
    if not bp:
        unreal.log_error(f"[BR] Could not load asset: {ALS_PC}")
        unreal.log("========== Fix ALS PlayerController Parent FAIL ==========")
        return

    ok = unreal.BlueprintEditorLibrary.reparent_blueprint(bp, parent_cls)
    unreal.log(f"[BR] reparent_blueprint returned: {ok}")

    compiled = unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    unreal.log(f"[BR] compile_blueprint returned: {compiled}")

    saved = unreal.EditorAssetLibrary.save_asset(ALS_PC, only_if_is_dirty=False)
    unreal.log(f"[BR] save_asset returned: {saved}")

    # Verify
    gen = bp.generated_class() if hasattr(bp, "generated_class") else None
    if gen:
        unreal.log(f"[BR] Generated class: {gen.get_name()} parent={gen.get_super_class().get_name() if gen.get_super_class() else 'None'}")

    unreal.log("========== Fix ALS PlayerController Parent END ==========")


if __name__ == "__main__":
    main()
