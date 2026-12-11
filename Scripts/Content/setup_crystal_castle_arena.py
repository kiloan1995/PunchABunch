"""
Makes /Game/PAB/Maps/L_CrystalCastle (the crystal castle floating island) playable as an arena, with the same steps
as setup_custom_castle_arena.py (whose functions it reuses):
  1. an invisible ArenaFloor mesh copied from the terrain's walkable top (pond and spillway included: riders hover
     over the water); outside it, the out-of-bounds timer runs. The top ends at the lip (the cliff is its own
     section), so every top triangle counts.
  2. props lower than LOW_PROP_TOP are flown over, taller ones (rim boulders, back pillars) stay obstacles; the
     terrain never blocks riders; nothing but the floor blocks the ArenaFloor channel. Plants, the gate, floating
     rocks and spires have no collision and are left alone.
  3. 8 player starts on open ground, kept off the pond and the spillway.

Run in the open editor after build_crystal_island.py, build_crystal_gate.py, scatter_crystal_rocks.py and
scatter_crystal_plants.py, and again whenever props move.
Re-running replaces what an earlier run made (folder Gameplay/Arena, every PlayerStart).
"""
import unreal

HERE = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/"
G = {"unreal": unreal, "NO_RUN": True, "__file__": HERE + "setup_custom_castle_arena.py"}
exec(compile(open(HERE + "setup_custom_castle_arena.py", encoding="utf-8").read(), HERE + "setup_custom_castle_arena.py", "exec"), G)
island = {"unreal": unreal, "NO_BUILD": True, "__file__": HERE + "build_crystal_island.py"}
exec(compile(open(HERE + "build_crystal_island.py", encoding="utf-8").read(), HERE + "build_crystal_island.py", "exec"), island)

G.update(
    MAP_PATH="/Game/PAB/Maps/L_CrystalCastle",
    FLOOR_ASSET="/Game/PAB/Meshes/CrystalIsland/SM_CrystalCastle_ArenaFloor",
    TERRAIN_MESH="SM_CrystalIsland_Terrain",
    TERRAIN_FOLDER="CrystalIsland",
    TOP_MIN_Z=-200.0,          # the whole top counts (pond bed about -52, spillway bed at the lip about -70)
    GROUND_PROPS=(),
)
G["log"] = lambda msg: unreal.log_warning("[PAB crystal arena] " + str(msg))

# Spawns keep off the water: the pond as a grid of small boxes inside its (wobbly) shoreline, then the spillway.
STEP = 150.0
px, py = island["POND_C"]
rx, ry = island["POND_RX"] * 1.3, island["POND_RY"] * 1.3
y = py - ry
while y <= py + ry:
    x = px - rx
    while x <= px + rx:
        if island["lake_dn"](x, y) < 1.05:
            G["EXTRA_OBSTACLES"].append(("Pond", unreal.Vector(x, y, 0.0), unreal.Vector(STEP * 0.5, STEP * 0.5, 100.0)))
        x += STEP
    y += STEP
for i in range(0, island["I_MOUTH"] + 1, 4):
    cx, cy = island["CREEK_PTS"][i]
    hw = island["creek_hw"](island["CREEK_S"][i]) * 1.5
    G["EXTRA_OBSTACLES"].append(("Spillway", unreal.Vector(cx, cy, 0.0), unreal.Vector(hw, hw, 100.0)))

G["run"]()
