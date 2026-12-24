import os
import unreal

RAW_GLB = r"C:\Users\delta\PROJECT\ActionGame\ActionGame_prototype\RawAssets\CC0_GLB"
RAW_SFX = r"C:\Users\delta\PROJECT\ActionGame\ActionGame_prototype\RawAssets\SFX"
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

def import_one(src, dest):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest
    task.automated = True
    task.replace_existing = True
    task.save = True
    asset_tools.import_asset_tasks([task])
    return task.imported_object_paths

for name in ["Boss_GreatHelm", "Player_KnightHelm"]:
    src = os.path.join(RAW_GLB, f"{name}.glb")
    if os.path.exists(src):
        dest = f"/Game/HighResArt/CC0/{name}"
        import_one(src, dest)
        for p in eal.list_assets(dest, recursive=True):
            a = unreal.load_asset(p)
            if isinstance(a, unreal.StaticMesh):
                b = a.get_bounds()
                unreal.log(f"[HelmImport] MESH {name} => {p} | extent=({b.box_extent.x:.1f},{b.box_extent.y:.1f},{b.box_extent.z:.1f})")

for fname in sorted(os.listdir(RAW_SFX)):
    if fname.lower().endswith(".wav"):
        paths = import_one(os.path.join(RAW_SFX, fname), "/Game/HighResArt/Audio")
        unreal.log(f"[HelmImport] AUDIO {fname} => {paths}")

eal.save_directory("/Game/HighResArt", only_if_is_dirty=False, recursive=True)
unreal.log("[HelmImport] === ALL DONE ===")
