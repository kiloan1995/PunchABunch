"""
Writes an index of every static mesh in the project (all of /Game, every subfolder) to Saved/AssetIndex.

It reads only the asset registry (no mesh is loaded, nothing is rendered), so it takes seconds and runs anywhere:
  - in the open editor: Tools > Execute Python Script, or over the Unreal MCP server (execute_python),
  - headless with the editor closed: Scripts/Content/build_asset_index.ps1 (npm run asset-index).

Output:
  index.jsonl   one JSON object per line and mesh: object path, pack (top folder), folder, mesh name,
                approx. size in cm [x, y, z], triangles / vertices (LOD0), LOD count, material slots,
                nanite, collision primitives, default collision profile
  packs.txt     one line per pack: mesh count and a few example meshes, for a quick overview

Pivot offsets, material paths and pictures are not in the index: get them per mesh over the Unreal MCP server
(StaticMeshToolset.GetBounds / GetMaterialSlots, EditorAppToolset.GetAssetThumbnails).
PAB_INDEX_ROOT limits it to one content folder (default /Game).
"""
import json
import os

import unreal

ROOT = os.environ.get("PAB_INDEX_ROOT", "/Game")
OUT_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "AssetIndex")


def _int(value):
    try:
        return int(value)
    except (TypeError, ValueError):
        return None


def _size(value):
    # Registry tag "ApproxSize" looks like "146x193x419" (cm, bounding box).
    try:
        return [int(v) for v in str(value).split("x")]
    except ValueError:
        return None


def build():
    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    reg.wait_for_completion()
    flt = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "StaticMesh")],
                          package_paths=[ROOT], recursive_paths=True)
    entries = []
    for data in reg.get_assets(flt):
        pkg = str(data.package_name)
        rel = pkg[len("/Game"):].strip("/").split("/")[:-1] if pkg.startswith("/Game/") else pkg.strip("/").split("/")[:-1]
        tag = data.get_tag_value
        entries.append({
            "object": "%s.%s" % (pkg, data.asset_name),
            "pack": rel[0] if rel else "",
            "folder": "/".join(rel[1:]),
            "mesh": str(data.asset_name),
            "size_cm": _size(tag("ApproxSize")),
            "triangles": _int(tag("Triangles")),
            "vertices": _int(tag("Vertices")),
            "lods": _int(tag("LODs")),
            "materials": _int(tag("Materials")),
            "nanite": tag("NaniteEnabled") == "True",
            "collision_prims": _int(tag("CollisionPrims")),
            "collision": tag("DefaultCollision"),
        })
    entries.sort(key=lambda e: e["object"].lower())

    os.makedirs(OUT_DIR, exist_ok=True)
    with open(os.path.join(OUT_DIR, "index.jsonl"), "w", encoding="utf-8") as f:
        for e in entries:
            f.write(json.dumps(e, ensure_ascii=False) + "\n")

    packs = {}
    for e in entries:
        packs.setdefault(e["pack"], []).append(e["mesh"])
    with open(os.path.join(OUT_DIR, "packs.txt"), "w", encoding="utf-8") as f:
        for pack in sorted(packs, key=str.lower):
            meshes = packs[pack]
            f.write("%-40s %5d  %s\n" % (pack or "(root)", len(meshes), ", ".join(meshes[:6])))

    msg = "PABINDEX %d static meshes in %d packs under %s -> %s" % (len(entries), len(packs), ROOT, OUT_DIR)
    unreal.log_warning(msg)
    return msg


RESULT = build()
RESULT
