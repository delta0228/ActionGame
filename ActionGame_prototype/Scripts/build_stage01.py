import unreal

STAGE_DIR = "/Game/Stages"
LEVEL_PATH = f"{STAGE_DIR}/L_Stage01_Cathedral"
GM_BP_PATH = f"{STAGE_DIR}/GM_Stage01"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def main():
    if not eal.does_directory_exist(STAGE_DIR):
        eal.make_directory(STAGE_DIR)

    # Create or load GM_Stage01 Blueprint (child of AActionStageGameMode)
    gm_cls = unreal.load_class(None, "/Script/ActionGame_prototype.ActionStageGameMode")
    if eal.does_asset_exist(GM_BP_PATH):
        gm_bp = unreal.load_asset(GM_BP_PATH)
    else:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", gm_cls)
        gm_bp = asset_tools.create_asset("GM_Stage01", STAGE_DIR, unreal.Blueprint, factory)
        unreal.BlueprintEditorLibrary.compile_blueprint(gm_bp)
        eal.save_loaded_asset(gm_bp)

    if eal.does_asset_exist(LEVEL_PATH):
        level_subsys.load_level(LEVEL_PATH)
        for existing in list(actor_subsys.get_all_level_actors()):
            try:
                actor_subsys.destroy_actor(existing)
            except Exception:
                pass
    else:
        if not level_subsys.new_level(LEVEL_PATH):
            raise RuntimeError(f"Failed to create {LEVEL_PATH}")

    # Moody Gothic Night Moonlight + Low SkyLight (no bright noon SkyAtmosphere!)
    dl = actor_subsys.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 600), unreal.Rotator(-44, -38, 0))
    dl.set_actor_label("Cathedral_Moonlight")
    dlc = dl.get_component_by_class(unreal.DirectionalLightComponent)
    if dlc:
        dlc.set_editor_property("intensity", 2.4)
        dlc.set_editor_property("light_color", unreal.Color(122, 174, 255, 255))

    sl = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 700))
    sl.set_actor_label("Cathedral_SkyLight")
    slc = sl.get_component_by_class(unreal.SkyLightComponent)
    if slc:
        slc.set_editor_property("intensity", 0.45)
        slc.set_editor_property("light_color", unreal.Color(66, 92, 148, 255))

    # 2 PlayerStarts side-by-side (Co-op Ready!)
    p1 = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-300, -80, 100), unreal.Rotator(0, 0, 0))
    p1.set_actor_label("PlayerStart_Stage01_P1")
    p2 = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-300, 80, 100), unreal.Rotator(0, 0, 0))
    p2.set_actor_label("PlayerStart_Stage01_P2")

    world = unreal.EditorLevelLibrary.get_editor_world()
    if world and gm_bp:
        ws = world.get_world_settings()
        if ws:
            ws.set_editor_property("default_game_mode", gm_bp.generated_class())

    level_subsys.save_current_level()
    unreal.log(f"[M4Stage] Built and saved playable Stage 1 campaign level at {LEVEL_PATH}")


if __name__ == "__main__":
    main()
