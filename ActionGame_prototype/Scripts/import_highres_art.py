import os
import unreal

RAW_DIR = r"C:\Users\delta\PROJECT\ActionGame\ActionGame_prototype\RawAssets"
DEST_ROOT = "/Game/HighResArt"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mat_lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

def import_file(src_path, dest_path):
    task = unreal.AssetImportTask()
    task.filename = src_path
    task.destination_path = dest_path
    task.automated = True
    task.replace_existing = True
    task.save = True
    asset_tools.import_asset_tasks([task])
    return task.imported_object_paths

def import_texture_set(folder_name):
    src_dir = os.path.join(RAW_DIR, "Textures", folder_name)
    dest_dir = f"{DEST_ROOT}/Textures/{folder_name}"
    result = {}
    for fname in os.listdir(src_dir):
        full = os.path.join(src_dir, fname)
        if not os.path.isfile(full):
            continue
        paths = import_file(full, dest_dir)
        if not paths:
            continue
        tex = unreal.load_asset(paths[0])
        if isinstance(tex, unreal.Texture2D):
            lower = fname.lower()
            if "normal" in lower:
                tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                tex.set_editor_property("srgb", False)
                result["normal"] = tex
            elif "roughness" in lower:
                tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
                tex.set_editor_property("srgb", False)
                result["roughness"] = tex
            else:
                tex.set_editor_property("srgb", True)
                result["diffuse"] = tex
            tex.modify()
            eal.save_loaded_asset(tex)
    unreal.log(f"[HighResArt] Imported texture set {folder_name}: {list(result.keys())}")
    return result

def build_pbr_material(mat_name, tex_set, tile_u, tile_v, tint_rgba, metallic_val, rough_mult, specular_val=0.6):
    mat_dir = f"{DEST_ROOT}/Materials"
    mat_path = f"{mat_dir}/{mat_name}"
    if eal.does_asset_exist(mat_path):
        eal.delete_asset(mat_path)

    mat = asset_tools.create_asset(mat_name, mat_dir, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        unreal.log_error(f"Failed to create material {mat_name}")
        return None

    # UV Tiling
    tc = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -700, 0)
    tc.set_editor_property("u_tiling", float(tile_u))
    tc.set_editor_property("v_tiling", float(tile_v))

    # BaseColor = Diffuse * Tint
    if "diffuse" in tex_set:
        diff_node = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, -240)
        diff_node.texture = tex_set["diffuse"]
        mat_lib.connect_material_expressions(tc, "", diff_node, "UVs")

        tint = mat_lib.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -420, -450)
        tint.set_editor_property("parameter_name", "TintColor")
        tint.set_editor_property("default_value", unreal.LinearColor(*tint_rgba))

        mul_col = mat_lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, -280)
        mat_lib.connect_material_expressions(diff_node, "RGB", mul_col, "A")
        mat_lib.connect_material_expressions(tint, "RGB", mul_col, "B")
        mat_lib.connect_material_property(mul_col, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Metallic
    met = mat_lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -180, -40)
    met.set_editor_property("parameter_name", "Metallic")
    met.set_editor_property("default_value", float(metallic_val))
    mat_lib.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)

    # Specular
    spec = mat_lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -180, 40)
    spec.set_editor_property("parameter_name", "Specular")
    spec.set_editor_property("default_value", float(specular_val))
    mat_lib.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)

    # Roughness = RoughTex * RoughMult
    if "roughness" in tex_set:
        r_node = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 140)
        r_node.texture = tex_set["roughness"]
        r_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
        mat_lib.connect_material_expressions(tc, "", r_node, "UVs")

        r_mult = mat_lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -420, 340)
        r_mult.set_editor_property("parameter_name", "RoughnessMult")
        r_mult.set_editor_property("default_value", float(rough_mult))

        mul_r = mat_lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 160)
        mat_lib.connect_material_expressions(r_node, "R", mul_r, "A")
        mat_lib.connect_material_expressions(r_mult, "", mul_r, "B")
        mat_lib.connect_material_property(mul_r, "", unreal.MaterialProperty.MP_ROUGHNESS)

    # Normal Map
    if "normal" in tex_set:
        n_node = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 460)
        n_node.texture = tex_set["normal"]
        n_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mat_lib.connect_material_expressions(tc, "", n_node, "UVs")
        mat_lib.connect_material_property(n_node, "RGB", unreal.MaterialProperty.MP_NORMAL)

    mat_lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[HighResArt] Created PBR material: {mat_path}")
    return mat

def build_emissive_material(mat_name):
    mat_dir = f"{DEST_ROOT}/Materials"
    mat_path = f"{mat_dir}/{mat_name}"
    if eal.does_asset_exist(mat_path):
        eal.delete_asset(mat_path)

    mat = asset_tools.create_asset(mat_name, mat_dir, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("two_sided", True)

    col = mat_lib.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -320, 0)
    col.set_editor_property("parameter_name", "EmissiveColor")
    col.set_editor_property("default_value", unreal.LinearColor(6.0, 3.2, 0.4, 1.0))

    op = mat_lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -320, 180)
    op.set_editor_property("parameter_name", "Opacity")
    op.set_editor_property("default_value", 0.85)

    mul = mat_lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -120, 40)
    mat_lib.connect_material_expressions(col, "RGB", mul, "A")
    mat_lib.connect_material_expressions(op, "", mul, "B")
    mat_lib.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mat_lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log(f"[HighResArt] Created Emissive Additive material: {mat_path}")
    return mat

def import_gltf_models():
    models_root = os.path.join(RAW_DIR, "Models")
    imported_meshes = []
    for folder in os.listdir(models_root):
        fdir = os.path.join(models_root, folder)
        if not os.path.isdir(fdir):
            continue
        for fname in os.listdir(fdir):
            if fname.lower().endswith(".gltf"):
                src = os.path.join(fdir, fname)
                dest = f"{DEST_ROOT}/Models/{folder}"
                paths = import_file(src, dest)
                unreal.log(f"[HighResArt] Imported glTF {folder}: {paths}")
                for p in eal.list_assets(dest, recursive=True):
                    asset = unreal.load_asset(p)
                    if isinstance(asset, unreal.StaticMesh):
                        try:
                            ns = asset.get_editor_property("nanite_settings")
                            ns.enabled = True
                            asset.set_editor_property("nanite_settings", ns)
                            asset.modify()
                            eal.save_loaded_asset(asset)
                        except Exception as e:
                            unreal.log_warning(f"Nanite toggle skipped on {p}: {e}")
                        imported_meshes.append(p)
    unreal.log(f"[HighResArt] ALL IMPORTED STATIC MESHES: {imported_meshes}")

def main():
    floor_tex = import_texture_set("GothicFloor")
    pillar_tex = import_texture_set("GothicPillar")
    iron_tex = import_texture_set("DarkIron")
    velvet_tex = import_texture_set("CrimsonVelvet")

    build_pbr_material("M_GothicFloor_4K", floor_tex, 14.0, 14.0, (0.34, 0.36, 0.44, 1.0), 0.12, 0.42, 0.80)
    build_pbr_material("M_GothicPillar_4K", pillar_tex, 2.5, 4.5, (0.36, 0.38, 0.46, 1.0), 0.05, 0.82, 0.50)
    build_pbr_material("M_DarkIronArmor_4K", iron_tex, 2.5, 2.5, (0.32, 0.35, 0.42, 1.0), 0.88, 0.44, 0.75)
    build_pbr_material("M_CrimsonVelvet_2K", velvet_tex, 3.0, 3.0, (0.58, 0.055, 0.075, 1.0), 0.0, 0.88, 0.35)
    build_emissive_material("M_EmissiveVFX")

    import_gltf_models()
    eal.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)
    unreal.log("[HighResArt] === ALL DONE ===")

if __name__ == "__main__":
    main()
