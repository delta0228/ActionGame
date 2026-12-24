import unreal

DEST_MAT_DIR = "/Game/HD2D/Materials"
MAT_NAME = "M_HD2D_PixelSprite"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mat_lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def make_expr(mat, cls, x, y):
    return mat_lib.create_material_expression(mat, cls, x, y)


def make_const(mat, val, x, y):
    c = make_expr(mat, unreal.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", float(val))
    return c


def make_const2(mat, r, g, x, y):
    c = make_expr(mat, unreal.MaterialExpressionConstant2Vector, x, y)
    c.set_editor_property("r", float(r))
    c.set_editor_property("g", float(g))
    return c


def make_scalar_param(mat, name, default_val, x, y):
    p = make_expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", float(default_val))
    return p


def make_vec_param(mat, name, rgba, x, y):
    p = make_expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    p.set_editor_property("parameter_name", name)
    p.set_editor_property("default_value", unreal.LinearColor(*rgba))
    return p


def build_hd2d_pixel_sprite_material():
    mat_path = f"{DEST_MAT_DIR}/{MAT_NAME}"
    if eal.does_asset_exist(mat_path):
        eal.delete_asset(mat_path)

    mat = asset_tools.create_asset(MAT_NAME, DEST_MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(f"Failed to create {mat_path}")

    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("opacity_mask_clip_value", 0.45)

    # Default white fallback texture for TextureObjectParameter
    fallback_tex = unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture")

    # Parameters
    pixel_res = make_scalar_param(mat, "PixelRes", 80.0, -1800, -120)
    sprite_gain = make_scalar_param(mat, "SpriteGain", 2.2, -900, -480)
    color_steps = make_scalar_param(mat, "ColorSteps", 10.0, -680, -480)
    emissive_boost = make_scalar_param(mat, "EmissiveBoost", 0.55, -240, 260)
    tint_color = make_vec_param(mat, "TintColor", (1.0, 1.0, 1.0, 1.0), -520, -620)
    outline_color = make_vec_param(mat, "OutlineColor", (0.012, 0.015, 0.028, 1.0), -340, -620)
    rim_flash = make_vec_param(mat, "RimFlashColor", (0.0, 0.0, 0.0, 1.0), -240, 400)

    # Texture Object Parameter (shared across center + 4 outline neighbor taps!)
    tex_obj = make_expr(mat, unreal.MaterialExpressionTextureObjectParameter, -1400, -480)
    tex_obj.set_editor_property("parameter_name", "SpriteTex")
    if fallback_tex:
        tex_obj.set_editor_property("texture", fallback_tex)

    # Pixel-snapped UV: (floor(UV * PixelRes) + 0.5) / PixelRes
    tc = make_expr(mat, unreal.MaterialExpressionTextureCoordinate, -1800, -280)
    mul_res = make_expr(mat, unreal.MaterialExpressionMultiply, -1580, -240)
    mat_lib.connect_material_expressions(tc, "", mul_res, "A")
    mat_lib.connect_material_expressions(pixel_res, "", mul_res, "B")

    floor_uv = make_expr(mat, unreal.MaterialExpressionFloor, -1420, -240)
    mat_lib.connect_material_expressions(mul_res, "", floor_uv, "")

    half_c = make_const(mat, 0.5, -1420, -120)
    add_half = make_expr(mat, unreal.MaterialExpressionAdd, -1260, -240)
    mat_lib.connect_material_expressions(floor_uv, "", add_half, "A")
    mat_lib.connect_material_expressions(half_c, "", add_half, "B")

    snapped_uv = make_expr(mat, unreal.MaterialExpressionDivide, -1100, -240)
    mat_lib.connect_material_expressions(add_half, "", snapped_uv, "A")
    mat_lib.connect_material_expressions(pixel_res, "", snapped_uv, "B")

    # Texel step = 1.0 / PixelRes
    one_c = make_const(mat, 1.0, -1600, 120)
    texel_step = make_expr(mat, unreal.MaterialExpressionDivide, -1440, 120)
    mat_lib.connect_material_expressions(one_c, "", texel_step, "A")
    mat_lib.connect_material_expressions(pixel_res, "", texel_step, "B")

    def sample_at_offset(dx, dy, row_y):
        if dx == 0.0 and dy == 0.0:
            uv_expr = snapped_uv
        else:
            vec_off = make_const2(mat, dx, dy, -1280, row_y + 40)
            scaled_off = make_expr(mat, unreal.MaterialExpressionMultiply, -1120, row_y + 20)
            mat_lib.connect_material_expressions(vec_off, "", scaled_off, "A")
            mat_lib.connect_material_expressions(texel_step, "", scaled_off, "B")

            uv_expr = make_expr(mat, unreal.MaterialExpressionAdd, -960, row_y)
            mat_lib.connect_material_expressions(snapped_uv, "", uv_expr, "A")
            mat_lib.connect_material_expressions(scaled_off, "", uv_expr, "B")

        samp = make_expr(mat, unreal.MaterialExpressionTextureSample, -780, row_y)
        samp.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        mat_lib.connect_material_expressions(tex_obj, "", samp, "Tex")
        mat_lib.connect_material_expressions(uv_expr, "", samp, "UVs")

        # SCS_SceneColorHDR stores InvOpacity in Alpha (1 = empty bg, 0 = opaque character)
        inv_a = make_expr(mat, unreal.MaterialExpressionOneMinus, -580, row_y + 40)
        mat_lib.connect_material_expressions(samp, "A", inv_a, "")
        return samp, inv_a

    center_samp, center_mask = sample_at_offset(0.0, 0.0, -240)
    _, left_mask = sample_at_offset(-1.0, 0.0, 80)
    _, right_mask = sample_at_offset(1.0, 0.0, 260)
    _, up_mask = sample_at_offset(0.0, -1.0, 440)
    _, down_mask = sample_at_offset(0.0, 1.0, 620)

    # Neighbor union for crisp 1px dark outline
    max_lr = make_expr(mat, unreal.MaterialExpressionMax, -380, 170)
    mat_lib.connect_material_expressions(left_mask, "", max_lr, "A")
    mat_lib.connect_material_expressions(right_mask, "", max_lr, "B")

    max_ud = make_expr(mat, unreal.MaterialExpressionMax, -380, 520)
    mat_lib.connect_material_expressions(up_mask, "", max_ud, "A")
    mat_lib.connect_material_expressions(down_mask, "", max_ud, "B")

    neighbor_mask = make_expr(mat, unreal.MaterialExpressionMax, -200, 340)
    mat_lib.connect_material_expressions(max_lr, "", neighbor_mask, "A")
    mat_lib.connect_material_expressions(max_ud, "", neighbor_mask, "B")

    final_mask = make_expr(mat, unreal.MaterialExpressionMax, -20, 260)
    mat_lib.connect_material_expressions(center_mask, "", final_mask, "A")
    mat_lib.connect_material_expressions(neighbor_mask, "", final_mask, "B")
    mat_lib.connect_material_property(final_mask, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    # Crisp 32-bit Color Processing:
    # gained = saturate(center.RGB * SpriteGain)
    mul_gain = make_expr(mat, unreal.MaterialExpressionMultiply, -560, -320)
    mat_lib.connect_material_expressions(center_samp, "RGB", mul_gain, "A")
    mat_lib.connect_material_expressions(sprite_gain, "", mul_gain, "B")

    sat_col = make_expr(mat, unreal.MaterialExpressionSaturate, -420, -320)
    mat_lib.connect_material_expressions(mul_gain, "", sat_col, "")

    # Gentle gamma lift so dark iron armor & cloak folds read clearly as 32-bit sprites
    gamma_exp = make_const(mat, 0.78, -420, -420)
    lifted_col = make_expr(mat, unreal.MaterialExpressionPower, -280, -320)
    mat_lib.connect_material_expressions(sat_col, "", lifted_col, "Base")
    mat_lib.connect_material_expressions(gamma_exp, "", lifted_col, "Exp")

    # Retro 32-bit color posterization: floor(col * ColorSteps + 0.5) / ColorSteps
    mul_steps = make_expr(mat, unreal.MaterialExpressionMultiply, -140, -320)
    mat_lib.connect_material_expressions(lifted_col, "", mul_steps, "A")
    mat_lib.connect_material_expressions(color_steps, "", mul_steps, "B")

    half_p = make_const(mat, 0.5, -140, -420)
    add_p = make_expr(mat, unreal.MaterialExpressionAdd, 0, -320)
    mat_lib.connect_material_expressions(mul_steps, "", add_p, "A")
    mat_lib.connect_material_expressions(half_p, "", add_p, "B")

    floor_p = make_expr(mat, unreal.MaterialExpressionFloor, 140, -320)
    mat_lib.connect_material_expressions(add_p, "", floor_p, "")

    poster_col = make_expr(mat, unreal.MaterialExpressionDivide, 280, -320)
    mat_lib.connect_material_expressions(floor_p, "", poster_col, "A")
    mat_lib.connect_material_expressions(color_steps, "", poster_col, "B")

    tinted_col = make_expr(mat, unreal.MaterialExpressionMultiply, 440, -320)
    mat_lib.connect_material_expressions(poster_col, "", tinted_col, "A")
    mat_lib.connect_material_expressions(tint_color, "RGB", tinted_col, "B")

    # Apply 1px dark outline: lerp(OutlineColor, TintedColor, saturate(CenterMask * 2.0))
    two_c = make_const(mat, 2.0, 260, -140)
    mask_x2 = make_expr(mat, unreal.MaterialExpressionMultiply, 420, -140)
    mat_lib.connect_material_expressions(center_mask, "", mask_x2, "A")
    mat_lib.connect_material_expressions(two_c, "", mask_x2, "B")

    mask_alpha = make_expr(mat, unreal.MaterialExpressionSaturate, 560, -140)
    mat_lib.connect_material_expressions(mask_x2, "", mask_alpha, "")

    final_col = make_expr(mat, unreal.MaterialExpressionLinearInterpolate, 720, -300)
    mat_lib.connect_material_expressions(outline_color, "RGB", final_col, "A")
    mat_lib.connect_material_expressions(tinted_col, "", final_col, "B")
    mat_lib.connect_material_expressions(mask_alpha, "", final_col, "Alpha")

    mat_lib.connect_material_property(final_col, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Matte HD-2D paper/pixel surface response
    rough_c = make_const(mat, 0.84, 720, -60)
    spec_c = make_const(mat, 0.14, 720, 20)
    met_c = make_const(mat, 0.0, 720, 100)
    mat_lib.connect_material_property(rough_c, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mat_lib.connect_material_property(spec_c, "", unreal.MaterialProperty.MP_SPECULAR)
    mat_lib.connect_material_property(met_c, "", unreal.MaterialProperty.MP_METALLIC)

    # Emissive = FinalColor * EmissiveBoost + RimFlashColor * CenterMask
    em_mul = make_expr(mat, unreal.MaterialExpressionMultiply, 860, 180)
    mat_lib.connect_material_expressions(final_col, "", em_mul, "A")
    mat_lib.connect_material_expressions(emissive_boost, "", em_mul, "B")

    rim_mul = make_expr(mat, unreal.MaterialExpressionMultiply, 860, 340)
    mat_lib.connect_material_expressions(rim_flash, "RGB", rim_mul, "A")
    mat_lib.connect_material_expressions(mask_alpha, "", rim_mul, "B")

    em_add = make_expr(mat, unreal.MaterialExpressionAdd, 1020, 240)
    mat_lib.connect_material_expressions(em_mul, "", em_add, "A")
    mat_lib.connect_material_expressions(rim_mul, "", em_add, "B")
    mat_lib.connect_material_property(em_add, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mat_lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[HD2D] Built crisp 32-bit pixel sprite material: {mat_path}")


if __name__ == "__main__":
    build_hd2d_pixel_sprite_material()
