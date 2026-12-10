"""
Makes /Game/PAB/Maps/L_FloatingDesert (the desert oasis island) playable as an arena, with the same steps as
setup_custom_castle_arena.py (whose functions it reuses):
  1. an invisible ArenaFloor mesh copied from the terrain's walkable top (lake and creek included: riders hover over
     the water); outside it, the out-of-bounds timer runs
  2. props lower than LOW_PROP_TOP are flown over, taller ones (temples, columns, statues, palms, big rocks) stay
     obstacles; the terrain never blocks riders; nothing but the floor blocks the ArenaFloor channel
  3. 8 player starts on open ground, kept off the lake

Run in the open editor after build_desert_island.py and dress_desert_island.py, and again whenever props move.
Re-running replaces what an earlier run made (folder Gameplay/Arena, every PlayerStart).
"""
import unreal

HERE = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/"
G = {"unreal": unreal, "NO_RUN": True, "__file__": HERE + "setup_custom_castle_arena.py"}
exec(compile(open(HERE + "setup_custom_castle_arena.py", encoding="utf-8").read(), HERE + "setup_custom_castle_arena.py", "exec"), G)
island = {"unreal": unreal, "NO_BUILD": True, "__file__": HERE + "build_desert_island.py"}
exec(compile(open(HERE + "build_desert_island.py", encoding="utf-8").read(), HERE + "build_desert_island.py", "exec"), island)

G.update(
    MAP_PATH="/Game/PAB/Maps/L_FloatingDesert",
    FLOOR_ASSET="/Game/PAB/Meshes/DesertIsland/SM_FloatingDesert_ArenaFloor",
    TERRAIN_MESH="SM_DesertIsland_Terrain",
    TERRAIN_FOLDER="DesertIsland",
    TOP_MIN_Z=-100.0,          # the whole top counts (the lake bowl reaches -56, the creek bed about -85)
    GROUND_PROPS=(),
)
G["log"] = lambda msg: unreal.log_warning("[PAB desert arena] " + str(msg))
lx, ly = island["LAKE_C"]
r = island["LAKE_R"] * 1.4
G["EXTRA_OBSTACLES"] = [("Lake", unreal.Vector(lx, ly, 0.0), unreal.Vector(r, r, 100.0))]
for i in range(0, island["I_MOUTH"], 4):         # and off the creek
    cx, cy = island["CREEK_PTS"][i]
    hw = island["creek_hw"](island["CREEK_S"][i]) * 1.5
    G["EXTRA_OBSTACLES"].append(("Creek", unreal.Vector(cx, cy, 0.0), unreal.Vector(hw, hw, 100.0)))
_rules = G["apply_collision_rules"]


def _rules_with_trunks(*args):
    """Palms block riders only with their trunk at hover height: keep spawns clear of the trunk, not the crown."""
    out = []
    for label, o, e in _rules(*args):
        if "Palm" in label or "tree" in label:
            e = unreal.Vector(60.0, 60.0, e.z)
        out.append((label, o, e))
    return out


G["apply_collision_rules"] = _rules_with_trunks
G["run"]()
