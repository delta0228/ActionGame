import unreal

SRC_MONTAGE = "/Game/ParagonGreystone/Characters/Heroes/Greystone/Animations/Attack_PrimaryC_Montage"
DEST_DIR = "/Game/CombatGym/Animations"
DEST_MONTAGE = f"{DEST_DIR}/AM_Boss_Overhead_M1"
TRACK_NAME = "M1_GAS_CombatFrames"

eal = unreal.EditorAssetLibrary
anim_lib = unreal.AnimationLibrary


def make_tag(tag_str):
    t = unreal.GameplayTag()
    t.import_text(f'(TagName="{tag_str}")')
    return t


def setup_m1_overhead_montage():
    if not eal.does_directory_exist(DEST_DIR):
        eal.make_directory(DEST_DIR)

    if eal.does_asset_exist(DEST_MONTAGE):
        eal.delete_asset(DEST_MONTAGE)

    ok = eal.duplicate_asset(SRC_MONTAGE, DEST_MONTAGE)
    if not ok:
        raise RuntimeError(f"Failed to duplicate {SRC_MONTAGE} -> {DEST_MONTAGE}")

    montage = unreal.load_asset(DEST_MONTAGE)
    if not montage:
        raise RuntimeError(f"Failed to load {DEST_MONTAGE}")

    # Clean previous custom track if present and create dedicated M1 GAS notify track
    if anim_lib.is_valid_anim_notify_track_name(montage, TRACK_NAME):
        anim_lib.remove_animation_notify_track(montage, TRACK_NAME)
    anim_lib.add_animation_notify_track(montage, TRACK_NAME, unreal.LinearColor(1.0, 0.78, 0.15, 1.0))

    notify_cls = unreal.load_class(None, "/Script/ActionGame_prototype.AnimNotifyState_BossAttackPhase")
    if not notify_cls:
        raise RuntimeError("Could not find UAnimNotifyState_BossAttackPhase C++ class!")

    # M1 Gate Exact Timing (ROADMAP.md):
    # Wind-Up: 0.00s -> 0.385s raw @ 0.55x PlayRate = 0.700s wall-clock Windup (Boss.State.Windup, Yellow)
    # Active : 0.385s -> 0.555s raw @ 1.70x PlayRate = 0.100s wall-clock Active (Boss.State.Active, Red blade sweep)
    windup_ns = anim_lib.add_animation_notify_state_event(montage, TRACK_NAME, 0.00, 0.385, notify_cls)
    if windup_ns:
        windup_ns.set_editor_property("phase_tag", make_tag("Boss.State.Windup"))
        windup_ns.set_editor_property("is_active_strike_window", False)
        windup_ns.set_editor_property("is_second_hit", False)

    active_ns = anim_lib.add_animation_notify_state_event(montage, TRACK_NAME, 0.385, 0.170, notify_cls)
    if active_ns:
        active_ns.set_editor_property("phase_tag", make_tag("Boss.State.Active"))
        active_ns.set_editor_property("is_active_strike_window", True)
        active_ns.set_editor_property("is_second_hit", False)

    montage.modify()
    eal.save_loaded_asset(montage)
    unreal.log(f"[M1Notify] Configured {DEST_MONTAGE}: Windup(0.00-0.385s @0.55x = 0.70s) + Active(0.385-0.555s @1.70x = 0.10s)")


if __name__ == "__main__":
    setup_m1_overhead_montage()
