import os
import unreal

PROJECT_DIR = r"C:\Users\delta\PROJECT\ActionGame\ActionGame_prototype"
DATA_DIR = os.path.join(PROJECT_DIR, "Data")
SFX_DIR = os.path.join(PROJECT_DIR, "RawAssets", "SFX")
DEST_DATA = "/Game/Data"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary

def import_csv_datatable(csv_name, asset_name, struct_path):
    src = os.path.join(DATA_DIR, csv_name)
    full_asset = f"{DEST_DATA}/{asset_name}"
    if eal.does_asset_exist(full_asset):
        eal.delete_asset(full_asset)

    row_struct = unreal.load_object(None, struct_path)
    if not row_struct:
        unreal.log_error(f"[DataImport] Could not find struct: {struct_path}")
        return None

    csv_factory = unreal.CSVImportFactory()
    csv_factory.automated_import_settings.import_row_struct = row_struct

    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = DEST_DATA
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.factory = csv_factory
    asset_tools.import_asset_tasks([task])

    dt = unreal.load_asset(full_asset)
    if dt:
        eal.save_loaded_asset(dt)
        unreal.log(f"[DataImport] Imported DataTable: {full_asset} (rows={len(unreal.DataTableFunctionLibrary.get_data_table_row_names(dt))})")
    return dt

def create_character_da(asset_name, display_name, is_boss, max_hp, max_posture, max_soul, start_soul, move_speed, decay_rate, decay_delay, skill_dt, boss_dt):
    full_path = f"{DEST_DATA}/{asset_name}"
    if eal.does_asset_exist(full_path):
        eal.delete_asset(full_path)

    da_class = unreal.load_class(None, "/Script/ActionGame_prototype.ActionCharacterConfigDataAsset")
    if not da_class:
        unreal.log_error("[DataImport] Could not load ActionCharacterConfigDataAsset class!")
        return None

    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", da_class)
    da = asset_tools.create_asset(asset_name, DEST_DATA, da_class, factory)
    if not da:
        unreal.log_error(f"[DataImport] Failed to create {full_path}")
        return None

    da.set_editor_property("display_name", display_name)
    da.set_editor_property("is_boss", is_boss)
    da.set_editor_property("max_health", float(max_hp))
    da.set_editor_property("max_posture", float(max_posture))
    da.set_editor_property("max_soul", float(max_soul))
    da.set_editor_property("starting_soul", float(start_soul))
    da.set_editor_property("move_speed", float(move_speed))
    da.set_editor_property("posture_decay_rate", float(decay_rate))
    da.set_editor_property("posture_decay_delay", float(decay_delay))
    if skill_dt:
        da.set_editor_property("skill_data_table", skill_dt)
    if boss_dt:
        da.set_editor_property("boss_pattern_data_table", boss_dt)

    da.modify()
    eal.save_loaded_asset(da)
    unreal.log(f"[DataImport] Created PrimaryDataAsset: {full_path}")
    return da

def import_extra_sfx():
    if not os.path.isdir(SFX_DIR):
        return
    for fname in ["SFX_CathedralAmbience.wav", "SFX_StoneFootstep.wav"]:
        src = os.path.join(SFX_DIR, fname)
        if os.path.exists(src):
            task = unreal.AssetImportTask()
            task.filename = src
            task.destination_path = "/Game/HighResArt/Audio"
            task.automated = True
            task.replace_existing = True
            task.save = True
            asset_tools.import_asset_tasks([task])
            unreal.log(f"[DataImport] Imported audio: {fname}")

def main():
    skill_dt = import_csv_datatable(
        "DT_PlayerSkills.csv",
        "DT_PlayerSkills",
        "/Script/ActionGame_prototype.ActionSkillDataRow"
    )
    boss_dt = import_csv_datatable(
        "DT_BossPatterns.csv",
        "DT_BossPatterns",
        "/Script/ActionGame_prototype.ActionBossPatternRow"
    )
    create_character_da(
        "DA_Executioner", "EXECUTIONER", False,
        100.0, 100.0, 100.0, 35.0, 560.0, 18.0, 2.5,
        skill_dt, None
    )
    create_character_da(
        "DA_Boss_GreatswordKnight", "GREATSWORD KNIGHT", True,
        600.0, 100.0, 0.0, 0.0, 300.0, 8.0, 3.5,
        None, boss_dt
    )
    import_extra_sfx()
    eal.save_directory(DEST_DATA, only_if_is_dirty=False, recursive=True)
    eal.save_directory("/Game/HighResArt/Audio", only_if_is_dirty=False, recursive=True)
    unreal.log("[DataImport] === PHASE 0 DATA PIPELINE COMPLETE ===")

if __name__ == "__main__":
    main()
