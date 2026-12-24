import unreal

ROOT = "/Game/CombatGym"
INPUT_DIR = f"{ROOT}/Input"
GAS_DIR = f"{ROOT}/GAS"
BP_DIR = f"{ROOT}/Blueprints"
LEVEL_PATH = f"{ROOT}/L_CombatGym"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def ensure_dir(path):
    if not eal.does_directory_exist(path):
        eal.make_directory(path)


def create_input_actions_and_imc():
    ensure_dir(INPUT_DIR)

    bindings = [
        ("IA_Debug_Pattern1",   "One"),
        ("IA_Debug_Pattern2",   "Two"),
        ("IA_Debug_Pattern3",   "Three"),
        ("IA_Debug_AutoLoop",   "Four"),
        ("IA_Debug_ToggleAI",   "F1"),
        ("IA_Debug_Slomo",      "F2"),
        ("IA_Debug_DrawHitbox", "F3"),
        ("IA_Debug_Posture90",  "F5"),
        ("IA_Debug_Posture100", "F6"),
        ("IA_Debug_GodMode",    "F7"),
        ("IA_Debug_ResetAll",   "F8"),
    ]

    created_actions = {}
    for ia_name, _ in bindings:
        ia_path = f"{INPUT_DIR}/{ia_name}"
        if eal.does_asset_exist(ia_path):
            ia = unreal.load_asset(ia_path)
        else:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", unreal.InputAction)
            ia = asset_tools.create_asset(ia_name, INPUT_DIR, unreal.InputAction, factory)
        ia.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
        ia.modify()
        eal.save_loaded_asset(ia)
        created_actions[ia_name] = ia

    imc_path = f"{INPUT_DIR}/IMC_CombatGymDebug"
    if eal.does_asset_exist(imc_path):
        imc = unreal.load_asset(imc_path)
        imc.unmap_all()
    else:
        imc_factory = unreal.DataAssetFactory()
        imc_factory.set_editor_property("data_asset_class", unreal.InputMappingContext)
        imc = asset_tools.create_asset("IMC_CombatGymDebug", INPUT_DIR, unreal.InputMappingContext, imc_factory)

    for ia_name, key_name in bindings:
        key = unreal.Key()
        key.import_text(key_name)
        imc.map_key(created_actions[ia_name], key)

    imc.modify()
    eal.save_loaded_asset(imc)
    unreal.log(f"[CombatGym] Created IMC_CombatGymDebug + {len(bindings)} IA_Debug_* assets")
    return imc, created_actions


def create_blueprint_asset(bp_name, dest_dir, parent_class):
    bp_path = f"{dest_dir}/{bp_name}"
    if eal.does_asset_exist(bp_path):
        return unreal.load_asset(bp_path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    bp = asset_tools.create_asset(bp_name, dest_dir, unreal.Blueprint, factory)
    return bp


def create_debug_gameplay_effects():
    ensure_dir(GAS_DIR)

    # Note: GameplayEffect Modifiers struct fields in UE5 Python can vary across versions;
    # we create clean Instant GameplayEffect Blueprints and configure Modifiers where exposed,
    # while UCombatDebugComponent also verifies/runs GAS-compliant SetByCaller specs safely.
    ge_posture_bp = create_blueprint_asset("GE_Debug_SetPosture", GAS_DIR, unreal.GameplayEffect)
    if ge_posture_bp:
        cdo = unreal.get_default_object(ge_posture_bp.generated_class())
        cdo.set_editor_property("duration_policy", unreal.GameplayEffectDurationType.INSTANT)
        try:
            mod = unreal.GameplayModifierInfo()
            attr = unreal.GameplayAttribute()
            attr.import_text("ActionAttributeSet.Posture")
            mod.set_editor_property("attribute", attr)
            mod.set_editor_property("modifier_op", unreal.GameplayModOp.OVERRIDE)

            sbc = unreal.SetByCallerFloat()
            tag = unreal.GameplayTag()
            tag.import_text('(TagName="Data.Debug.SetPosture")')
            sbc.set_editor_property("data_tag", tag)

            mag = unreal.GameplayEffectModifierMagnitude()
            mag.set_editor_property("magnitude_calculation_type", unreal.GameplayEffectMagnitudeCalculation.SET_BY_CALLER)
            mag.set_editor_property("set_by_caller_float", sbc)
            mod.set_editor_property("modifier_magnitude", mag)
            cdo.set_editor_property("modifiers", [mod])
            unreal.log("[CombatGym] Configured GE_Debug_SetPosture SetByCaller modifier cleanly")
        except Exception as e:
            unreal.log_warning(f"[CombatGym] GE_Debug_SetPosture modifier partial setup (safe C++ GAS spec fallback active): {e}")
        unreal.BlueprintEditorLibrary.compile_blueprint(ge_posture_bp)
        eal.save_loaded_asset(ge_posture_bp)

    ge_reset_bp = create_blueprint_asset("GE_Debug_FullReset", GAS_DIR, unreal.GameplayEffect)
    if ge_reset_bp:
        cdo = unreal.get_default_object(ge_reset_bp.generated_class())
        cdo.set_editor_property("duration_policy", unreal.GameplayEffectDurationType.INSTANT)
        try:
            mod_hp = unreal.GameplayModifierInfo()
            attr_hp = unreal.GameplayAttribute()
            attr_hp.import_text("ActionAttributeSet.Health")
            mod_hp.set_editor_property("attribute", attr_hp)
            mod_hp.set_editor_property("modifier_op", unreal.GameplayModOp.OVERRIDE)
            sbc_hp = unreal.SetByCallerFloat()
            tag_hp = unreal.GameplayTag()
            tag_hp.import_text('(TagName="Data.Debug.SetHealth")')
            sbc_hp.set_editor_property("data_tag", tag_hp)
            mag_hp = unreal.GameplayEffectModifierMagnitude()
            mag_hp.set_editor_property("magnitude_calculation_type", unreal.GameplayEffectMagnitudeCalculation.SET_BY_CALLER)
            mag_hp.set_editor_property("set_by_caller_float", sbc_hp)
            mod_hp.set_editor_property("modifier_magnitude", mag_hp)

            mod_pos = unreal.GameplayModifierInfo()
            attr_pos = unreal.GameplayAttribute()
            attr_pos.import_text("ActionAttributeSet.Posture")
            mod_pos.set_editor_property("attribute", attr_pos)
            mod_pos.set_editor_property("modifier_op", unreal.GameplayModOp.OVERRIDE)
            sf = unreal.ScalableFloat()
            sf.set_editor_property("value", 0.0)
            mag_pos = unreal.GameplayEffectModifierMagnitude()
            mag_pos.set_editor_property("magnitude_calculation_type", unreal.GameplayEffectMagnitudeCalculation.SCALABLE_FLOAT)
            mag_pos.set_editor_property("scalable_float_magnitude", sf)
            mod_pos.set_editor_property("modifier_magnitude", mag_pos)

            cdo.set_editor_property("modifiers", [mod_hp, mod_pos])
            unreal.log("[CombatGym] Configured GE_Debug_FullReset modifiers cleanly")
        except Exception as e:
            unreal.log_warning(f"[CombatGym] GE_Debug_FullReset modifier partial setup (safe C++ GAS spec fallback active): {e}")
        unreal.BlueprintEditorLibrary.compile_blueprint(ge_reset_bp)
        eal.save_loaded_asset(ge_reset_bp)

    return ge_posture_bp, ge_reset_bp


def create_combat_gym_blueprints():
    ensure_dir(BP_DIR)

    pc_cls = unreal.load_class(None, "/Script/ActionGame_prototype.CombatGymPlayerController")
    gm_cls = unreal.load_class(None, "/Script/ActionGame_prototype.CombatGymGameMode")

    pc_bp = create_blueprint_asset("PC_CombatGym", BP_DIR, pc_cls)
    if pc_bp:
        unreal.BlueprintEditorLibrary.compile_blueprint(pc_bp)
        eal.save_loaded_asset(pc_bp)

    gm_bp = create_blueprint_asset("GM_CombatGym", BP_DIR, gm_cls)
    if gm_bp:
        gm_cdo = unreal.get_default_object(gm_bp.generated_class())
        if pc_bp:
            gm_cdo.set_editor_property("player_controller_class", pc_bp.generated_class())
        pawn_bp = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
        if pawn_bp:
            gm_cdo.set_editor_property("default_pawn_class", pawn_bp.generated_class())
        unreal.BlueprintEditorLibrary.compile_blueprint(gm_bp)
        eal.save_loaded_asset(gm_bp)

    unreal.log("[CombatGym] Created PC_CombatGym and GM_CombatGym Blueprints")
    return pc_bp, gm_bp


def build_combat_gym_level(gm_bp):
    ensure_dir(ROOT)
    if eal.does_asset_exist(LEVEL_PATH):
        level_subsys.load_level(LEVEL_PATH)
        for existing in list(actor_subsys.get_all_level_actors()):
            try:
                actor_subsys.destroy_actor(existing)
            except Exception:
                pass
    else:
        ok = level_subsys.new_level(LEVEL_PATH)
        if not ok:
            raise RuntimeError(f"Failed to create new level at {LEVEL_PATH}")

    # 1. Neutral Bright Daylight Lighting (Zero dark fog, zero vignette post-process!)
    sun = actor_subsys.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 600), unreal.Rotator(-50, -35, 0))
    sun.set_actor_label("Neutral_DirectionalLight")
    sun_comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    if sun_comp:
        sun_comp.set_editor_property("intensity", 5.0)
        sun_comp.set_editor_property("light_color", unreal.Color(255, 252, 245, 255))

    sky = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 700))
    sky.set_actor_label("Neutral_SkyLight")
    sky_comp = sky.get_component_by_class(unreal.SkyLightComponent)
    if sky_comp:
        sky_comp.set_editor_property("intensity", 1.2)
        sky_comp.set_editor_property("real_time_capture", True)

    atmo = actor_subsys.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    atmo.set_actor_label("Neutral_SkyAtmosphere")

    # 2. 1m x 1m Grid Floor (80m x 80m using WorldGridMaterial: 100cm = 1m exact grid)
    cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
    grid_mat = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
    floor = actor_subsys.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(1200, 600, -25))
    floor.set_actor_label("Floor_1mGrid_80x80m")
    floor.set_actor_scale3d(unreal.Vector(80.0, 80.0, 0.5))
    floor_smc = floor.get_component_by_class(unreal.StaticMeshComponent)
    if floor_smc and cube_mesh:
        floor_smc.set_static_mesh(cube_mesh)
        if grid_mat:
            floor_smc.set_material(0, grid_mat)

    # 3. 2 PlayerStarts side-by-side (ready for Phase 4 2-Player Listen Server Co-op!)
    ps1 = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-260, -90, 105), unreal.Rotator(0, 0, 0))
    ps1.set_actor_label("PlayerStart_P1")
    ps2 = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-260, 90, 105), unreal.Rotator(0, 0, 0))
    ps2.set_actor_label("PlayerStart_P2_CoopReady")

    # 4. Zone A (Parry Sandbag Boss: AI OFF) & Zone B (Live Sparring Boss: AI ON)
    boss_cls = unreal.load_class(None, "/Script/ActionGame_prototype.ActionBossCharacter")
    if boss_cls:
        boss_a = actor_subsys.spawn_actor_from_class(boss_cls, unreal.Vector(140, 0, 140), unreal.Rotator(0, 180, 0))
        boss_a.set_actor_label("Boss_ZoneA_Sandbag")
        boss_a.set_editor_property("ai_enabled", False)

        boss_b = actor_subsys.spawn_actor_from_class(boss_cls, unreal.Vector(2850, 1200, 140), unreal.Rotator(0, 180, 0))
        boss_b.set_actor_label("Boss_ZoneB_Sparring")
        boss_b.set_editor_property("ai_enabled", True)

    # 5. Readable 3D Floor Labels for Zone A & Zone B (oriented cleanly toward quarter-view camera)
    def spawn_zone_label(name, loc, text_str, color_rgba):
        lbl = actor_subsys.spawn_actor_from_class(unreal.TextRenderActor, loc, unreal.Rotator(90, 135, 0))
        lbl.set_actor_label(name)
        tr = lbl.get_component_by_class(unreal.TextRenderComponent)
        if tr:
            tr.set_editor_property("text", unreal.Text(text_str))
            tr.set_editor_property("world_size", 36.0)
            tr.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
            tr.set_editor_property("text_render_color", unreal.Color(*color_rgba))

    spawn_zone_label("Label_ZoneA", unreal.Vector(180, -340, 4), "ZONE A: PARRY SANDBAG (AI OFF)\n[1/2/3] Pattern | [4] Loop | [F5/F6] Posture", (255, 220, 60, 255))
    spawn_zone_label("Label_ZoneB", unreal.Vector(2850, 900, 4), "ZONE B: LIVE SPARRING (AI ON)\n[F1] Toggle AI | [F2] Slomo | [F8] Reset", (80, 220, 255, 255))

    # 6. Assign GM_CombatGym as WorldSettings DefaultGameMode override
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world and gm_bp:
        ws = world.get_world_settings()
        if ws:
            ws.set_editor_property("default_game_mode", gm_bp.generated_class())

    level_subsys.save_current_level()
    unreal.log(f"[CombatGym] Built and saved complete L_CombatGym at {LEVEL_PATH}")


def main():
    create_input_actions_and_imc()
    create_debug_gameplay_effects()
    _, gm_bp = create_combat_gym_blueprints()
    build_combat_gym_level(gm_bp)
    unreal.log("[CombatGym] ALL COMBAT GYM ASSETS & LEVEL READY!")


if __name__ == "__main__":
    main()
