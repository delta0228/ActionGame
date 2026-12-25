import unreal

MAT_DIR = "/Game/NetherworldPolish/Materials"
ANIM_DIR = "/Game/NetherworldPolish/Animations"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mat_lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def ensure_dir(path):
    if not eal.does_directory_exist(path):
        eal.make_directory(path)


def expr(mat, cls, x, y):
    return mat_lib.create_material_expression(mat, cls, x, y)


def const1(mat, v, x, y):
    c = expr(mat, unreal.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", float(v))
    return c


def const3(mat, r, g, b, x, y):
    c = expr(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    c.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return c


def scalar(mat, name, val, x, y):
    p = expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", float(val))
    return p


def vec(mat, name, rgba, x, y):
    p = expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", unreal.LinearColor(*rgba))
    return p


def link(a, a_out, b, b_in):
    mat_lib.connect_material_expressions(a, a_out, b, b_in)


def mask_ch(mat, src, r=False, g=False, b=False, x=0, y=0):
    m = expr(mat, unreal.MaterialExpressionComponentMask, x, y)
    m.set_editor_property("r", r)
    m.set_editor_property("g", g)
    m.set_editor_property("b", b)
    m.set_editor_property("a", False)
    link(src, "", m, "")
    return m


def add(mat, a, b, x, y):
    n = expr(mat, unreal.MaterialExpressionAdd, x, y)
    link(a, "", n, "A")
    link(b, "", n, "B")
    return n


def sub(mat, a, b, x, y):
    n = expr(mat, unreal.MaterialExpressionSubtract, x, y)
    link(a, "", n, "A")
    link(b, "", n, "B")
    return n


def mul(mat, a, b, x, y):
    n = expr(mat, unreal.MaterialExpressionMultiply, x, y)
    link(a, "", n, "A")
    link(b, "", n, "B")
    return n


def sat(mat, a, x, y):
    n = expr(mat, unreal.MaterialExpressionSaturate, x, y)
    link(a, "", n, "")
    return n


def lerp(mat, a, b, alpha, x, y):
    n = expr(mat, unreal.MaterialExpressionLinearInterpolate, x, y)
    link(a, "", n, "A")
    link(b, "", n, "B")
    link(alpha, "", n, "Alpha")
    return n


def build_telegraph_decal_material():
    """
    Pure UE5-node Filling Ground Telegraph Decal Material (MD_DeferredDecal):
    - ShapeMode = 0 -> Radial Circle expanding from 0..1 with crisp glowing outer ring
    - ShapeMode = 1 -> Linear Thrust Corridor filling 0..1 along U with glowing side borders
    """
    ensure_dir(MAT_DIR)
    mat_name = "M_TelegraphDecal_Fill"
    mat_path = f"{MAT_DIR}/{mat_name}"
    if eal.does_asset_exist(mat_path):
        eal.delete_asset(mat_path)

    mat = asset_tools.create_asset(mat_name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)

    tc = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1800, 0)
    fill_prog = scalar(mat, "FillProgress", 0.65, -1400, -320)
    shape_mode = scalar(mat, "ShapeMode", 0.0, -400, 320)
    global_op = scalar(mat, "GlobalOpacity", 0.90, -180, 420)
    tele_col = vec(mat, "TelegraphColor", (1.0, 0.12, 0.10, 1.0), -600, -520)
    em_mult = scalar(mat, "EmissiveMult", 5.0, -600, -340)

    # --- Circle Mode: p = (UV - 0.5) * 2.0, r = sqrt(dot(p, p)) ---
    p_centered = mul(mat, sub(mat, tc, const1(mat, 0.5, -1650, -120), -1500, -100), const1(mat, 2.0, -1500, -20), -1350, -100)
    dp = expr(mat, unreal.MaterialExpressionDotProduct, -1180, -100)
    link(p_centered, "", dp, "A")
    link(p_centered, "", dp, "B")
    r = expr(mat, unreal.MaterialExpressionSquareRoot, -1020, -100)
    link(dp, "", r, "")

    outer_bounds = sat(mat, mul(mat, sub(mat, const1(mat, 1.0, -1020, -220), r, -860, -180), const1(mat, 28.0, -860, -80), -720, -160), -580, -160)
    outer_ring = mul(mat, sat(mat, mul(mat, sub(mat, r, const1(mat, 0.90, -860, -320), -720, -300), const1(mat, 24.0, -720, -220), -580, -280), -440, -280), outer_bounds, -320, -240)
    fill_circle = mul(mat, sat(mat, mul(mat, sub(mat, fill_prog, r, -720, -420), const1(mat, 28.0, -720, -360), -580, -400), -440, -400), outer_bounds, -320, -360)

    # Crisp leading edge ring racing outward from center -> outer_ring (Netherworld Covenant / Hades feel!)
    abs_lead_r = expr(mat, unreal.MaterialExpressionAbs, -580, -520)
    link(sub(mat, r, fill_prog, -720, -520), "", abs_lead_r, "")
    lead_ring = mul(mat, sat(mat, mul(mat, sub(mat, const1(mat, 0.045, -580, -600), abs_lead_r, -440, -540), const1(mat, 28.0, -440, -480), -320, -520), -200, -520), outer_bounds, -80, -480)

    circle_mask = sat(mat,
        add(mat,
            add(mat,
                add(mat, mul(mat, outer_bounds, const1(mat, 0.14, -440, -120), -300, -140),
                    mul(mat, fill_circle, const1(mat, 0.28, -240, -320), -140, -320), -140, -200),
                mul(mat, outer_ring, const1(mat, 0.92, -240, -220), -140, -240), -20, -200),
            mul(mat, lead_ring, const1(mat, 0.88, -20, -420), 60, -380), 80, -260),
        160, -200)

    # --- Corridor Box Mode: With (-90, 0, 0) Decal, U = Width (Actor Right), (1 - V) = Length (Boss -> Tip) ---
    u_ch = mask_ch(mat, tc, r=True, x=-1520, y=180)
    v_ch = mask_ch(mat, tc, g=True, x=-1520, y=300)
    fwd_axis = sub(mat, const1(mat, 1.0, -1440, 260), v_ch, -1340, 260)

    abs_u = expr(mat, unreal.MaterialExpressionAbs, -1240, 140)
    link(sub(mat, u_ch, const1(mat, 0.5, -1440, 180), -1360, 140), "", abs_u, "")
    edge_u = sat(mat, mul(mat, sub(mat, abs_u, const1(mat, 0.42, -1180, 180), -1060, 140), const1(mat, 22.0, -1060, 200), -920, 140), -780, 140)

    abs_v = expr(mat, unreal.MaterialExpressionAbs, -1240, 340)
    link(sub(mat, v_ch, const1(mat, 0.5, -1440, 380), -1360, 340), "", abs_v, "")
    edge_v = sat(mat, mul(mat, sub(mat, abs_v, const1(mat, 0.47, -1180, 380), -1060, 340), const1(mat, 24.0, -1060, 400), -920, 340), -780, 340)

    fill_box = sat(mat, mul(mat, sub(mat, fill_prog, fwd_axis, -1060, 40), const1(mat, 24.0, -1060, 100), -920, 40), -780, 40)
    abs_lead_f = expr(mat, unreal.MaterialExpressionAbs, -920, -40)
    link(sub(mat, fwd_axis, fill_prog, -1060, -40), "", abs_lead_f, "")
    lead_bar = sat(mat, mul(mat, sub(mat, const1(mat, 0.035, -920, -100), abs_lead_f, -780, -40), const1(mat, 30.0, -780, 10), -640, -40), -500, -40)

    box_border = sat(mat, add(mat, edge_v, edge_u, -620, 220), -480, 220)
    box_mask = sat(mat,
        add(mat,
            add(mat,
                add(mat, const1(mat, 0.14, -480, 40), mul(mat, fill_box, const1(mat, 0.28, -620, 80), -480, 100), -320, 80),
                mul(mat, box_border, const1(mat, 0.94, -480, 280), -320, 220), -140, 140),
            mul(mat, lead_bar, const1(mat, 0.90, -320, -40), -140, 20), 20, 120),
        160, 140)

    final_mask = lerp(mat, circle_mask, box_mask, shape_mode, 320, 0)
    final_op = mul(mat, final_mask, global_op, 520, 120)
    mat_lib.connect_material_property(final_op, "", unreal.MaterialProperty.MP_OPACITY)

    # Crisp HDR glow only on borders & leading edge so inner fill stays readable and translucent!
    em_scale = add(mat, const1(mat, 0.45, 280, -340), mul(mat, final_mask, const1(mat, 1.35, 280, -240), 420, -260), 560, -280)
    em_base = expr(mat, unreal.MaterialExpressionMultiply, 420, -440)
    link(tele_col, "RGB", em_base, "A")
    link(em_mult, "", em_base, "B")
    em_final = mul(mat, em_base, em_scale, 700, -340)

    mat_lib.connect_material_property(em_final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mat_lib.connect_material_property(tele_col, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    mat_lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[NetherworldPolish] Built pure-node Filling Telegraph Decal: {mat_path}")


def build_stylized_sanctum_floor_material():
    """
    Pure UE5-node Stylized Dark Obsidian Flagstone Floor:
    - Large calm slate slabs with crisp mortar grooves (ZERO noisy gravel!)
    - Broad low-frequency wet puddle specular zones for glowing spark & torch reflections
    """
    ensure_dir(MAT_DIR)
    mat_name = "M_StylizedSanctumFloor"
    mat_path = f"{MAT_DIR}/{mat_name}"
    if eal.does_asset_exist(mat_path):
        eal.delete_asset(mat_path)

    mat = asset_tools.create_asset(mat_name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())

    tc = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1800, 0)
    tiling_u = scalar(mat, "SlabTilingU", 16.0, -1800, 120)
    tiling_v = scalar(mat, "SlabTilingV", 28.0, -1800, 220)

    # Staggered Gothic rectangular flagstones (brick-bond offset on alternating rows!)
    u_raw0 = mask_ch(mat, tc, r=True, x=-1620, y=-60)
    v_raw0 = mask_ch(mat, tc, g=True, x=-1620, y=60)
    u_scaled = mul(mat, u_raw0, tiling_u, -1460, -60)
    v_scaled = mul(mat, v_raw0, tiling_v, -1460, 60)

    row_idx = expr(mat, unreal.MaterialExpressionFloor, -1300, 120)
    link(v_scaled, "", row_idx, "")
    row_half = expr(mat, unreal.MaterialExpressionFrac, -1140, 120)
    link(mul(mat, row_idx, const1(mat, 0.5, -1300, 220), -1220, 120), "", row_half, "")
    u_stagger = add(mat, u_scaled, row_half, -1040, -60)

    frac_u = expr(mat, unreal.MaterialExpressionFrac, -900, -60)
    link(u_stagger, "", frac_u, "")
    frac_v = expr(mat, unreal.MaterialExpressionFrac, -900, 60)
    link(v_scaled, "", frac_v, "")

    fx = expr(mat, unreal.MaterialExpressionAbs, -740, -60)
    link(sub(mat, frac_u, const1(mat, 0.5, -840, -120), -820, -60), "", fx, "")
    fy = expr(mat, unreal.MaterialExpressionAbs, -740, 60)
    link(sub(mat, frac_v, const1(mat, 0.5, -840, 120), -820, 60), "", fy, "")

    max_xy = expr(mat, unreal.MaterialExpressionMax, -580, 0)
    link(fx, "", max_xy, "A")
    link(fy, "", max_xy, "B")

    # SlabMask = saturate((0.482 - max_xy) * 55.0) -> subtle dark mortar seams between rectangular flagstones
    slab_mask = sat(mat, mul(mat, sub(mat, const1(mat, 0.482, -580, -100), max_xy, -420, -20), const1(mat, 55.0, -420, 80), -260, -20), -100, -20)

    # Broad calm wet puddle zones across sanctum floor (low-frequency sine/cosine!)
    u_raw = mask_ch(mat, tc, r=True, x=-1380, y=300)
    v_raw = mask_ch(mat, tc, g=True, x=-1380, y=400)
    wave_a = expr(mat, unreal.MaterialExpressionSine, -1040, 300)
    link(add(mat, mul(mat, u_raw, const1(mat, 2.2, -1260, 260), -1180, 280), mul(mat, v_raw, const1(mat, 1.5, -1260, 360), -1180, 360), -1100, 300), "", wave_a, "")
    wave_b = expr(mat, unreal.MaterialExpressionCosine, -1040, 420)
    link(sub(mat, mul(mat, v_raw, const1(mat, 2.0, -1260, 460), -1180, 440), mul(mat, u_raw, const1(mat, 1.3, -1260, 540), -1180, 520), -1100, 420), "", wave_b, "")

    puddle_mask = sat(mat, add(mat, mul(mat, mul(mat, wave_a, wave_b, -860, 360), const1(mat, 1.8, -860, 460), -700, 360), const1(mat, 0.15, -700, 460), -540, 360), -380, 360)

    # Dark Obsidian Indigo Colors (calm Tier 1 background so character silhouettes pop!)
    mortar_col = const3(mat, 0.015, 0.019, 0.028, -100, -320)
    dry_slate  = const3(mat, 0.042, 0.050, 0.068, -320, -240)
    wet_slate  = const3(mat, 0.023, 0.029, 0.042, -320, -140)
    slab_col   = lerp(mat, dry_slate, wet_slate, puddle_mask, -100, -180)
    base_col   = lerp(mat, mortar_col, slab_col, slab_mask, 160, -180)

    # Roughness: dry matte stone (0.64) vs wet reflective puddles (0.14) vs mortar (0.90)
    slab_rough = lerp(mat, const1(mat, 0.64, -220, 240), const1(mat, 0.14, -220, 320), puddle_mask, -40, 260)
    final_rough = lerp(mat, const1(mat, 0.90, -40, 160), slab_rough, slab_mask, 160, 200)

    mat_lib.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mat_lib.connect_material_property(final_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mat_lib.connect_material_property(const1(mat, 0.60, 160, 320), "", unreal.MaterialProperty.MP_SPECULAR)
    mat_lib.connect_material_property(const1(mat, 0.06, 160, 400), "", unreal.MaterialProperty.MP_METALLIC)

    mat_lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[NetherworldPolish] Built pure-node Stylized Obsidian Flagstone Floor: {mat_path}")


def create_montage_from_sequence(seq_path, montage_name, blend_in=0.04, blend_out=0.14):
    ensure_dir(ANIM_DIR)
    dest_path = f"{ANIM_DIR}/{montage_name}"
    if eal.does_asset_exist(dest_path):
        eal.delete_asset(dest_path)

    seq = unreal.load_asset(seq_path)
    if not seq:
        unreal.log_warning(f"[NetherworldPolish] Missing source AnimSequence: {seq_path}")
        return None

    factory = unreal.AnimMontageFactory()
    factory.set_editor_property("source_animation", seq)
    factory.set_editor_property("target_skeleton", seq.get_skeleton())
    montage = asset_tools.create_asset(montage_name, ANIM_DIR, unreal.AnimMontage, factory)
    if montage:
        try:
            bi = montage.get_editor_property("blend_in")
            bi.set_editor_property("blend_time", float(blend_in))
            montage.set_editor_property("blend_in", bi)
            bo = montage.get_editor_property("blend_out")
            bo.set_editor_property("blend_time", float(blend_out))
            montage.set_editor_property("blend_out", bo)
        except Exception as e:
            unreal.log_warning(f"[NetherworldPolish] BlendTime note on {montage_name}: {e}")
        montage.modify()
        eal.save_loaded_asset(montage)
        unreal.log(f"[NetherworldPolish] Created responsive Montage {dest_path} (PlayLen={montage.get_play_length():.2f}s)")
    return montage


def main():
    build_telegraph_decal_material()
    build_stylized_sanctum_floor_material()

    create_montage_from_sequence("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/Ability_RMB", "AM_Player_Deflect", 0.03, 0.12)
    create_montage_from_sequence("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/Sprint_Fwd_Start", "AM_Player_QuickStep", 0.03, 0.10)
    create_montage_from_sequence("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/Ability_R", "AM_Player_Execute", 0.05, 0.18)
    create_montage_from_sequence("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/Hitreact_Fwd", "AM_Player_HitReact", 0.03, 0.12)
    create_montage_from_sequence("/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Deflect_InPlace", "AM_Boss_Parried", 0.03, 0.16)

    unreal.log("[NetherworldPolish] === ALL TELEGRAPH DECAL, STYLIZED FLOOR & 5 MONTAGES READY ===")


if __name__ == "__main__":
    main()
