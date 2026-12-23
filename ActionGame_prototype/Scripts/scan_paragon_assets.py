import unreal

eal = unreal.EditorAssetLibrary

def scan_paragon():
    all_assets = eal.list_assets("/Game", recursive=True)
    paragon = [p for p in all_assets if "paragon" in p.lower() or "greystone" in p.lower() or "kwang" in p.lower()]
    unreal.log(f"[ParagonScan] Total Paragon-related assets found: {len(paragon)}")
    buckets = {"SkeletalMesh": [], "AnimBlueprint": [], "AnimMontage": [], "AnimSequence": [], "ParticleSystem": [], "SoundCue": []}
    for p in paragon:
        ad = eal.find_asset_data(p)
        cls = str(ad.asset_class_path.asset_name)
        if cls in buckets:
            buckets[cls].append(p)
    for k, items in buckets.items():
        unreal.log(f"[ParagonScan] === {k} ({len(items)}) ===")
        for item in items[:30]:
            unreal.log(f"[ParagonScan]   {item}")

if __name__ == "__main__":
    scan_paragon()
