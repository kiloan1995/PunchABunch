"""Shrink the source data of large textures under /Game/Fab, in place.

Uses the engine's TextureAssetActions.ResizeTextureSource (the same action as
right-click a texture > Asset Actions), so nothing is exported or reimported.
The .uasset gets smaller on disk. This cannot be undone, except by downloading
the asset from Fab again.

  8192+ -> 1024
  4096+ ->  512
  smaller textures are left alone

Run it in the open editor: Tools > Execute Python Script, or type this in the
Output Log's Python console:
  exec(open(r"C:/Arbeit/repos games/PunchABunch/Scripts/Content/shrink_fab_textures.py").read())

Set DRY_RUN = True to list what would change without touching anything.
"""
import os
import unreal

# Overridable from the npm wrapper (Scripts/shrink-textures.mjs)
ROOT = os.environ.get("PAB_SHRINK_ROOT", "/Game/Fab")
DRY_RUN = os.environ.get("PAB_SHRINK_DRY_RUN") == "1"
RULES = [(8192, 1024), (4096, 512)]  # (minimum source size, target size), largest first
GC_EVERY = 10
REPORT = unreal.Paths.project_saved_dir() + "Logs/shrink_textures.log"
_rep = open(REPORT, "w", encoding="utf-8")

def say(msg):
    _rep.write(msg + "\n"); _rep.flush()
    unreal.log_warning("[shrink] " + msg)  # warning level so commandlets show it

assets = unreal.AssetRegistryHelpers.get_asset_registry()
flt = unreal.ARFilter(package_paths=[ROOT], recursive_paths=True,
                      class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "Texture2D")])
assets.search_all_assets(True)
assets.wait_for_completion()
datas = assets.get_assets(flt)
say(f"{len(datas)} Texture2D assets under {ROOT}")

Fns = unreal.TextureAssetActionsBlueprintFns
done = skipped = failed = 0
with unreal.ScopedSlowTask(len(datas), "Shrinking Fab textures") as task:
    task.make_dialog(True)
    for i, ad in enumerate(datas):
        if task.should_cancel():
            break
        path = str(ad.package_name)
        task.enter_progress_frame(1, path)
        # "Dimensions" tag = source size (WxH), unaffected by LODBias/MaxTextureSize
        dims = str(ad.get_tag_value("Dimensions") or "0x0")
        size = max(int(v) for v in dims.split("x")[:2])
        target = next((t for m, t in RULES if size >= m), None)
        if target is None:
            skipped += 1
            continue
        if DRY_RUN:
            say(f"would resize {path}: {size} -> {target}")
            done += 1
            continue
        tex = unreal.EditorAssetLibrary.load_asset(path)
        if not tex:
            failed += 1
            continue
        if True:
            r = Fns.resize_texture_source(tex, target)
            if r == unreal.TextureAssetActionsBlueprintReturn.SUCCESS:
                # The action raises LODBias to keep the old in-game size; reset it.
                tex.set_editor_property("lod_bias", 0)
                unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)
                say(f"{path}: {size} -> {target}")
                done += 1
            elif r == unreal.TextureAssetActionsBlueprintReturn.ALREADY_DONE:
                skipped += 1
            else:
                say(f"FAILED {path} ({size})")
                failed += 1
        if i % GC_EVERY == 0:
            unreal.SystemLibrary.collect_garbage()

say(f"resized={done} skipped={skipped} failed={failed} dry_run={DRY_RUN}")
_rep.close()
