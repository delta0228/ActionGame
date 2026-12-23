import os
import unreal

RAW_DIR = r"C:\Users\delta\PROJECT\ActionGame\ActionGame_prototype\RawAssets\CC0_GLB"
DEST_ROOT = "/Game/HighResArt/CC0"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
mat_lib = unreal.MaterialEditingLibrary

def import_glbs():
    for fname in sorted(os.listdir(RAW_DIR)):
        if not fname.lower().endswith(".glb"):
            continue
        base = os.path.splitext(fname)[0]
        src = os.path.join(RAW_DIR, fname)
        dest = f"{DEST_ROOT}/{base}"
        task = unreal.AssetImportTask()
        task.filename = src
        task.destination_path = dest
        task.automated = True
        task.replace_existing = True
        task.save = True
        asset_tools.import_asset_tasks([task])

        # Inspect imported StaticMeshes & print exact paths + bounding box sizes so C++ scales them accurately!
        for p in eal.list_assets(dest, recursive=True):
            asset = unreal.load_asset(p)
            if isinstance(asset, unreal.StaticMesh):
                bounds = asset.get_bounds()
                ext = bounds.box_extent
                org = bounds.origin
                unreal.log(f"[CC0Import] MESH {base} => {p} | extent=({ext.x:.1f},{ext.y:.1f},{ext.z:.1f}) origin=({org.x:.1f},{org.y:.1f},{org.z:.1f})")

def fix_floor_material():
    # Re-tune M_GothicFloor_4K: larger stone blocks (5x5 instead of tiny 14x14 gravel!) + cool dark wet gothic slate
    mat_path = "/Game/HighResArt/Materials/M_GothicFloor_4K"
    mat = unreal.load_asset(mat_path)
    if not mat:
        return
    # Rebuild cleanly with larger tiling & moody dark cool slate tint
    tex_diff = unreal.load_asset("/Game/HighResArt/Textures/GothicFloor/GothicFloor_Diffuse")
    tex_norm = unreal.load_asset("/Game/HighResArt/Textures/GothicFloor/GothicFloor_Normal")
    tex_rough = unreal.load_asset("/Game/HighResArt/Textures/GothicFloor/GothicFloor_Roughness")
    eal.delete_asset(mat_path)
    mat = asset_tools.create_asset("M_GothicFloor_4K", "/Game/HighResArt/Materials", unreal.Material, unreal.MaterialFactoryNew())
    tc = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -700, 0)
    tc.set_editor_property("u_tiling", 6.0)
    tc.set_editor_property("v_tiling", 6.0)

    d = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, -240)
    d.texture = tex_diff
    mat_lib.connect_material_expressions(tc, "", d, "UVs")
    tint = mat_lib.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -420, -450)
    tint.set_editor_property("parameter_name", "TintColor")
    tint.set_editor_property("default_value", unreal.LinearColor(0.18, 0.21, 0.28, 1.0))
    mul = mat_lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, -280)
    mat_lib.connect_material_expressions(d, "RGB", mul, "A")
    mat_lib.connect_material_expressions(tint, "RGB", mul, "B")
    mat_lib.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)

    met = mat_lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -180, -40)
    met.set_editor_property("parameter_name", "Metallic")
    met.set_editor_property("default_value", 0.05)
    mat_lib.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)

    r = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 140)
    r.texture = tex_rough
    r.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    mat_lib.connect_material_expressions(tc, "", r, "UVs")
    rm = mat_lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -420, 320)
    rm.set_editor_property("parameter_name", "RoughnessMult")
    rm.set_editor_property("default_value", 0.62)
    mul_r = mat_lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 160)
    mat_lib.connect_material_expressions(r, "R", mul_r, "A")
    mat_lib.connect_material_expressions(rm, "", mul_r, "B")
    mat_lib.connect_material_property(mul_r, "", unreal.MaterialProperty.MP_ROUGHNESS)

    n = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 460)
    n.texture = tex_norm
    n.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    mat_lib.connect_material_expressions(tc, "", n, "UVs")
    mat_lib.connect_material_property(n, "RGB", unreal.MaterialProperty.MP_NORMAL)

    mat_lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log("[CC0Import] Rebuilt M_GothicFloor_4K (6x6 cool dark slate)")

def main():
    import_glbs()
    fix_floor_material()
    eal.save_directory(DEST_ROOT, only_if_is_dirty=False, recursive=True)
    unreal.log("[CC0Import] === ALL DONE ===")

if __name__ == "__main__":
    main()
