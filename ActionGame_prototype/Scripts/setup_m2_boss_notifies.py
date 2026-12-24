import unreal

DEST_DIR = "/Game/CombatGym/Animations"
TRACK_NAME = "M2_GAS_CombatFrames"

eal = unreal.EditorAssetLibrary
anim_lib = unreal.AnimationLibrary


def make_tag(tag_str):
    t = unreal.GameplayTag()
    t.import_text(f'(TagName="{tag_str}")')
    return t


def build_montage_with_notifies(src_path, dest_name, windows):
    """
    Duplicates a source Paragon montage cleanly into /Game/CombatGym/Animations/
    and places UAnimNotifyState_BossAttackPhase tracks.
    windows: list of (start_sec, duration_sec, tag_str, is_active, is_second_hit)
    """
    if not eal.does_directory_exist(DEST_DIR):
        eal.make_directory(DEST_DIR)

    dest_path = f"{DEST_DIR}/{dest_name}"
    if eal.does_asset_exist(dest_path):
        eal.delete_asset(dest_path)

    if not eal.duplicate_asset(src_path, dest_path):
        raise RuntimeError(f"Failed to duplicate {src_path} -> {dest_path}")

    montage = unreal.load_asset(dest_path)
    if not montage:
        raise RuntimeError(f"Failed to load {dest_path}")

    if anim_lib.is_valid_anim_notify_track_name(montage, TRACK_NAME):
        anim_lib.remove_animation_notify_track(montage, TRACK_NAME)
    anim_lib.add_animation_notify_track(montage, TRACK_NAME, unreal.LinearColor(1.0, 0.35, 0.15, 1.0))

    notify_cls = unreal.load_class(None, "/Script/ActionGame_prototype.AnimNotifyState_BossAttackPhase")
    if not notify_cls:
        raise RuntimeError("Missing UAnimNotifyState_BossAttackPhase class")

    play_len = montage.get_play_length()
    for start_s, dur_s, tag_str, is_active, is_second in windows:
        clamped_start = min(start_s, max(0.0, play_len - 0.05))
        clamped_dur = min(dur_s, max(0.04, play_len - clamped_start - 0.01))
        ns = anim_lib.add_animation_notify_state_event(montage, TRACK_NAME, clamped_start, clamped_dur, notify_cls)
        if ns:
            ns.set_editor_property("phase_tag", make_tag(tag_str))
            ns.set_editor_property("is_active_strike_window", bool(is_active))
            ns.set_editor_property("is_second_hit", bool(is_second))

    montage.modify()
    eal.save_loaded_asset(montage)
    unreal.log(f"[M2Notify] Built {dest_path} (PlayLen={play_len:.2f}s) with {len(windows)} phase notifies")


def main():
    # Pattern 2A: Fast Double Slash Hit 1 (0.39s raw @0.82x = 0.48s Windup -> 0.18s raw @1.50x = 0.12s Active)
    build_montage_with_notifies(
        "/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryA_Montage",
        "AM_Boss_DoubleSlashA_M2",
        [
            (0.00, 0.39, "Boss.State.Windup", False, False),
            (0.39, 0.18, "Boss.State.Active", True,  False),
        ]
    )

    # Pattern 2B: Fast Double Slash Hit 2 (0.28s raw @0.90x = 0.31s quick follow-up -> 0.18s raw @1.50x = 0.12s Active)
    build_montage_with_notifies(
        "/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryB_Montage",
        "AM_Boss_DoubleSlashB_M2",
        [
            (0.00, 0.28, "Boss.State.Windup", False, True),
            (0.28, 0.18, "Boss.State.Active", True,  True),
        ]
    )

    # Pattern 3: Unblockable Red Thrust (0.385s raw @0.48x = 0.80s Windup -> 0.24s raw @1.75x = 0.14s Active Lunge)
    build_montage_with_notifies(
        "/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryC_Montage",
        "AM_Boss_RedThrust_M2",
        [
            (0.00, 0.385, "Boss.State.Windup", False, False),
            (0.385, 0.24, "Boss.State.Active", True,  False),
        ]
    )

    unreal.log("[M2Notify] All 3 Boss pattern montages synced with UAnimNotifyState_BossAttackPhase!")


if __name__ == "__main__":
    main()
