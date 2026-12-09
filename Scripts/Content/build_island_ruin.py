"""
Assembles an abandoned castle ruin on the north end of the floating island (gameplay north = -Y) (artboard Artboard/styles_06.jpg),
in the CURRENTLY OPEN level. Run build_floating_island.py first: pieces are dropped onto its terrain by line traces.

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file).
Re-running replaces what an earlier run made (everything in the outliner folder IslandRuin).

Pieces (Kobo_Dungeon stone set, uniformly scaled up; Stylized_Egypt block piles re-tinted to castle stone):
  - the stump of a square tower (one standing course plus jagged, leaning remnants, ~5.3 m) with a doorway facing
    inland; its east side is down to a stub and the fallen courses lie around it as slabs, piles and blocks
  - an arcade running west from the tower: two standing archways and a fallen third bay
  - a colonnade east of the tower: one intact pillar, one snapped, one toppled
  - patchy paving, rubble and ivy
Placement keeps clear of the hand-placed props in the level (rock and tree in the west, crystal, dock, lampposts).
"""
import math
import random

import unreal

SEED = 21
FOLDER = "IslandRuin"
S = 1.25            # scale of the Kobo wall pieces (182 cm course -> 2.3 m)

eal = unreal.EditorAssetLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
rng = random.Random(SEED)

K = "/Game/Kobo_Dungeon/Meshes/"
M = {
    "wall": K + "SM-Wall-01-01",          # 432 x 28 x 182 full stone course
    "wall_arch": K + "SM-Wall-02-01",     # 432 x 28 x 182 course with an arched opening
    "wall_broken_a": K + "SM-Wall-04-01",  # 432 x 28 x 290 broken top
    "wall_broken_b": K + "SM-Wall-05-01",  # 432 x 28 x 287 broken top
    "beam": K + "SM-Wall-01-02",          # 402 x 50 x 62 coping beam
    "archway": K + "SM-Wall-02-02",       # 402 x 62 x 244 arch on two low walls
    "low_broken_a": K + "SM-Wall-04-02",   # 402 x 50 x 162 wavy broken low wall
    "low_broken_b": K + "SM-Wall-05-02",
    "arch_rib": K + "SM-Arch-01",         # 55 x 361 x 198 loose arch rib
    "pillar": K + "SM-Pillar-01",         # 143 x 144 x 302
    "pillar_broken": K + "SM-Pillar-02",  # snapped pillar
    "floor_a": K + "SM-Floor-01", "floor_b": K + "SM-Floor-02", "floor_c": K + "SM-Floor-03",
    "slab_a": K + "SM-Floor-04", "slab_b": K + "SM-Floor-05",   # broken floor chunks (rubble)
    "pile": "/Game/Stylized_Egypt/Meshes/building/SM_block_01",   # 535 x 244 x 240 stacked blocks
    "pile2": "/Game/Stylized_Egypt/Meshes/building/SM_block_10",
    "block": "/Game/Stylized_Egypt/Meshes/building/SM_block_07",
    "block_s": "/Game/Stylized_Egypt/Meshes/building/SM_block_04",
    "ivy": "/Game/Orasot_Bundle/StylizedForestLandscape/Meshes/SM_Ivy",
    "ivy2": "/Game/Orasot_Bundle/StylizedForestLandscape/Meshes/SM_Ivy_2",
    "ground_ivy": "/Game/LUSH_StylizedEnvironmentSet/Foliage/GroundIvy/SM_GroundIvy_02",
    "ground_ivy2": "/Game/LUSH_StylizedEnvironmentSet/Foliage/GroundIvy/SM_GroundIvy_03",
}
STONE_TINT = "/Game/PAB/Materials/Castle/MI_Castle_StoneBlock"   # Egypt blocks re-tinted to purple-grey stone
TINTED = {"pile", "pile2", "block", "block_s"}
NO_COLLISION = {"ivy", "ivy2", "ground_ivy", "ground_ivy2", "block_s", "floor_a", "floor_b",
                "floor_c"}


def log(msg):
    unreal.log_warning("[PAB ruin] " + str(msg))


_cache = {}


def mesh(key):
    if key not in _cache:
        m = unreal.load_asset(M[key])
        if m is None:
            raise RuntimeError("missing mesh " + M[key])
        b = m.get_bounding_box()
        _cache[key] = (m, b.min, b.max)
    return _cache[key]


def size(key):
    _, mn, mx = mesh(key)
    return mx.x - mn.x, mx.y - mn.y, mx.z - mn.z


# ---------------------------------------------------------------- ground
spawned = []


def ground(x, y):
    """Terrain height at (x, y), or None off the island. Ignores ruin pieces already placed."""
    hit = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, 2000.0), unreal.Vector(x, y, -1500.0),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, spawned, unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    t = hit.to_tuple()
    blocking, loc = t[0], t[4]
    return loc.z if blocking else None


def ground_min(points, sink=15.0):
    hs = [ground(x, y) for x, y in points]
    hs = [h for h in hs if h is not None]
    return (min(hs) if hs else 0.0) - sink


def footprint(cx, cy, yaw, half_len, half_w=0.0, n=5):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    pts = []
    for i in range(n):
        t = -half_len + 2 * half_len * i / (n - 1)
        for w in ((-half_w, half_w) if half_w else (0.0,)):
            pts.append((cx + c * t - s * w, cy + s * t + c * w))
    return pts


# ---------------------------------------------------------------- placing
def place(key, pos, yaw=0.0, scale=S, pitch=0.0, roll=0.0, anchor="bottom", label=None, sub=""):
    """anchor 'bottom': pos is where the bottom centre of the mesh bounds goes; 'center': the bounds centre."""
    m, mn, mx = mesh(key)
    sc = scale if isinstance(scale, (tuple, list)) else (scale, scale, scale)
    rot = unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)
    az = mn.z if anchor == "bottom" else (mn.z + mx.z) * 0.5
    local = unreal.Vector((mn.x + mx.x) * 0.5 * sc[0], (mn.y + mx.y) * 0.5 * sc[1], az * sc[2])
    off = unreal.MathLibrary.greater_greater_vector_rotator(local, rot)
    a = actor_sub.spawn_actor_from_object(m, unreal.Vector(*pos) - off, rot)
    a.set_actor_scale3d(unreal.Vector(*sc))
    a.set_actor_label("Ruin_" + (label or key))
    a.set_folder_path(FOLDER + ("/" + sub if sub else ""))
    comp = a.static_mesh_component
    if key in TINTED:
        tint = unreal.load_asset(STONE_TINT)
        for i in range(comp.get_num_materials()):
            comp.set_material(i, tint)
    if key in NO_COLLISION:
        comp.set_collision_profile_name("NoCollision")
    spawned.append(a)
    return a


def wall_on_ground(key, cx, cy, yaw, z=None, scale=S, label=None, sub="Walls"):
    """Wall pieces run along their local X. Drops them on the lowest terrain point under their length."""
    lx, ly, lz = size(key)
    if z is None:
        z = ground_min(footprint(cx, cy, yaw, lx * scale * 0.5, ly * scale * 0.5))
    place(key, (cx, cy, z), yaw, scale, label=label, sub=sub)
    return z


# ---------------------------------------------------------------- tower
def build_tower(cx, cy, yaw):
    lx, ly, lz = size("wall")
    L, T, H = lx * S, ly * S, lz * S
    off = (L - T) * 0.5
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

    def side_pos(side):          # side: 'N' (+X), 'S' (-X), 'E' (+Y), 'W' (-Y) in the tower's own frame
        dx, dy = {"N": (off, 0), "S": (-off, 0), "E": (0, off), "W": (0, -off)}[side]
        wyaw = yaw + (90.0 if side in "NS" else 0.0)
        return cx + c * dx - s * dy, cy + s * dx + c * dy, wyaw

    z0 = ground_min(footprint(cx, cy, yaw, L * 0.5, L * 0.5), sink=25.0)
    # The tower has mostly fallen: one standing course plus jagged, leaning remnants, under ~5.5 m in total.
    # Entries: (mesh, length scale, height scale, lean in degrees). None = gone. The +Y (E) side is down to a
    # low wavy stub; the fallen courses lie around the base (see build()).
    courses = [
        {"N": ("wall", 1.0, 1.0, 0.0), "S": ("wall_arch", 1.0, 1.0, 0.0),
         "E": ("low_broken_a", 0.9, 0.8, 2.0), "W": ("wall", 1.0, 1.0, 0.0)},
        {"N": ("wall_broken_a", 0.85, 0.85, 4.0), "S": ("wall_broken_b", 0.55, 0.55, -3.0),
         "E": None, "W": ("wall_broken_b", 0.7, 0.7, -5.0)},
    ]
    for k, course in enumerate(courses):
        for side, entry in course.items():
            if entry is None:
                continue
            key, sl, sh, lean = entry
            x, y, wyaw = side_pos(side)
            # broken remnants sit off-centre on the course below, so the break looks uneven
            shift = rng.uniform(-1.0, 1.0) * (1.0 - sl) * L * 0.5
            x += math.cos(math.radians(wyaw)) * shift
            y += math.sin(math.radians(wyaw)) * shift
            place(key, (x, y, z0 + k * H - (6.0 if k else 0.0)), wyaw + rng.uniform(-1.5, 1.5),
                  (S * sl, S, S * sh), roll=lean, label="Tower_%d%s" % (k, side), sub="Tower")
    # floor inside
    place("floor_c", (cx, cy, z0 + 18), yaw, (L / 442.0 * 0.95, L / 403.0 * 0.95, 1.0), label="Tower_Floor",
          sub="Tower")
    return z0, (c, s, off, L, H)


# ---------------------------------------------------------------- scatter helpers
def rubble_at(x, y, n, radius, keys=("block", "block_s", "slab_a", "slab_b", "pile2"), scale=(0.35, 0.7)):
    for _ in range(n):
        a = rng.uniform(0, math.tau)
        r = radius * math.sqrt(rng.random())
        px, py = x + math.cos(a) * r, y + math.sin(a) * r
        g = ground(px, py)
        if g is None:
            continue
        key = rng.choice(keys)
        sc = rng.uniform(*scale)
        place(key, (px, py, g - 12.0 * sc), rng.uniform(0, 360), sc, pitch=rng.uniform(-14, 14),
              roll=rng.uniform(-14, 14), sub="Rubble")


def ivy_on_wall(x, y, wyaw, z, side=1.0, n=2, spread=200.0, height=(40.0, 250.0)):
    """Flat ivy patches stuck to a wall face (wall runs along wyaw; side picks the face)."""
    c, s = math.cos(math.radians(wyaw)), math.sin(math.radians(wyaw))
    nx, ny = -s * side, c * side                  # face normal
    for _ in range(n):
        t = rng.uniform(-spread, spread)
        px, py = x + c * t + nx * 24.0, y + s * t + ny * 24.0
        key = rng.choice(["ivy", "ivy2"])
        sc = rng.uniform(1.4, 2.4)
        # patch lies in XY; roll 90 stands it up in the wall plane, facing the normal
        place(key, (px, py, z + rng.uniform(*height)), wyaw + (0 if side > 0 else 180), sc, roll=90.0,
              anchor="center", sub="Ivy")


def vine_from_top(x, y, wyaw, ztop, side=1.0, scale=(0.6, 0.9)):
    """Ivy spilling down from a broken wall top (the Egypt vine meshes have yellow leaves: off-palette)."""
    ivy_on_wall(x, y, wyaw, ztop, side=side, n=2, spread=150.0, height=(-170.0, -50.0))


def ground_ivy(x, y, n, radius):
    for _ in range(n):
        a = rng.uniform(0, math.tau)
        r = radius * math.sqrt(rng.random())
        px, py = x + math.cos(a) * r, y + math.sin(a) * r
        g = ground(px, py)
        if g is not None:
            place(rng.choice(["ground_ivy", "ground_ivy2"]), (px, py, g + 2.0), rng.uniform(0, 360),
                  rng.uniform(0.8, 1.4), sub="Ivy")


# ---------------------------------------------------------------- the ruin
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    island = [a for a in actor_sub.get_all_level_actors() if a.get_actor_label() == "FloatingIsland_Terrain"]
    if not island:
        raise RuntimeError("FloatingIsland_Terrain not found: run build_floating_island.py first")

    # Gameplay north is -Y: the ruin sits on the -Y end of the island, between the main crack's tip (~634, -652)
    # in the east and the hand-placed rock and tree (~-1600, -200) in the west.

    # --- tower. Its frame's +X ("N" side) faces the north edge, the doorway ("S") faces into the island (+Y),
    # and the collapsed side ("E", frame +Y) faces world +X.
    TX, TY, TYAW = -250.0, -980.0, -84.0
    z0, (c, s, off, L, H) = build_tower(TX, TY, TYAW)

    def local(dx, dy):                 # tower frame -> world
        return TX + c * dx - s * dy, TY + s * dx + c * dy

    # --- what fell off the tower: wall slabs lying where they toppled, piles, blocks and a beam all around
    ex, ey = local(0, off + 110)       # foot of the collapsed east side
    rubble_at(ex, ey, 12, 260.0, scale=(0.35, 0.75))
    px, py = local(-120, off + 170)
    place("pile", (px, py, ground(px, py) - 30), TYAW + 25, 0.55, sub="Rubble")
    px, py = local(150, off + 60)
    place("pile2", (px, py, ground(px, py) - 25), TYAW - 40, 0.6, sub="Rubble")
    # a whole course fell outwards on the east side and lies flat, cracked in two
    for i, (dx, dy, yw, rl) in enumerate([(-110, off + 330, 8.0, 84.0), (170, off + 300, -14.0, 78.0)]):
        px, py = local(dx, dy)
        place("wall_broken_a" if i else "wall", (px, py, ground(px, py) + 12.0), TYAW + yw, (S * 0.55, S, S),
              roll=rl, anchor="center", label="Tower_FallenCourse%d" % i, sub="Rubble")
    # a slab leaning against the west wall, another toppled north towards the edge
    px, py = local(-40, -off - 150)
    place("wall_broken_b", (px, py, ground(px, py) + 90.0), TYAW + 4.0, (S * 0.5, S, S * 0.7), roll=-58.0,
          anchor="center", label="Tower_LeaningSlab", sub="Rubble")
    px, py = local(off + 170, 90)
    place("wall", (px, py, ground(px, py) + 14.0), TYAW + 96.0, (S * 0.45, S, S * 0.8), roll=86.0,
          anchor="center", label="Tower_FallenSlab", sub="Rubble")
    # the old coping beam, snapped off and lying by the door
    px, py = local(-off - 170, 150)
    place("beam", (px, py, ground(px, py) + 20.0), TYAW + 70.0, S, pitch=4.0, anchor="center",
          label="Tower_FallenBeam", sub="Rubble")
    # loose blocks in a ring around the base, and some inside the shell
    for dx, dy, n, r in [(off + 120, -150, 4, 150.0), (-40, -off - 140, 4, 160.0), (-off - 120, -180, 3, 130.0),
                         (0, 0, 5, 180.0)]:
        rubble_at(*local(dx, dy), n, r, keys=("block", "block_s", "slab_a", "slab_b"), scale=(0.3, 0.6))

    for side in ("N", "W", "S"):
        dx, dy = {"N": (off, 0), "W": (0, -off), "S": (-off, 0)}[side]
        wx, wy = local(dx, dy)
        wyaw = TYAW + (90.0 if side in "NS" else 0.0)
        face = {"N": -1.0, "W": -1.0, "S": 1.0}[side]     # outward face
        ivy_on_wall(wx, wy, wyaw, z0, side=face, n=2, spread=200.0, height=(20, 200))
        vine_from_top(wx, wy, wyaw, z0 + H + 120.0, side=face, scale=(0.7, 1.0))

    # --- paving: patchy, half-sunk tiles in front of the tower door
    for _ in range(10):
        px, py = local(rng.uniform(-off - 160, -off + 30), rng.uniform(-260, 260))
        g = ground(px, py)
        if g is None:
            continue
        place(rng.choice(["floor_a", "floor_b", "floor_c"]), (px, py, g - 3.0), TYAW + rng.choice([0, 90, 180, 270])
              + rng.uniform(-6, 6), rng.uniform(0.35, 0.55), pitch=rng.uniform(-2, 2), roll=rng.uniform(-2, 2),
              sub="Paving")

    # --- arcade running west from the tower's west wall: two archways, the third bay collapsed
    AYAW = 165.0
    sa = 1.2
    al = size("archway")[0] * sa
    ac, as_ = math.cos(math.radians(AYAW)), math.sin(math.radians(AYAW))
    ax0, ay0 = -810.0, -830.0
    for i in range(2):
        ax, ay = ax0 + ac * al * i, ay0 + as_ * al * i
        z = wall_on_ground("archway", ax, ay, AYAW + i * 2.0, scale=sa, label="Arcade_%d" % i, sub="Arcade")
        top = z + size("archway")[2] * sa
        if i == 0:   # coping beam still lying on the first arch
            place("beam", (ax, ay, top - 6), AYAW - 2, sa, label="Arcade_Coping", sub="Arcade")
        ivy_on_wall(ax, ay, AYAW, z, side=1.0, n=2, spread=200.0, height=(20, 160))
        vine_from_top(ax + rng.uniform(-120, 120), ay, AYAW, top, side=-1.0)
    bx, by = ax0 + ac * al * 1.6, ay0 + as_ * al * 1.6
    wall_on_ground("low_broken_a", bx, by, AYAW + 8, scale=sa, label="Arcade_Stub", sub="Arcade")
    gx, gy = bx + 300, by + 200        # the fallen arch lies on the inland side, away from the edge
    place("arch_rib", (gx, gy, ground(gx, gy) + 22), AYAW + 60, sa, roll=86.0, anchor="center",
          label="Arcade_FallenArch", sub="Arcade")
    rubble_at(bx + 150, by + 60, 6, 200.0)
    # --- colonnade east of the tower: an intact pillar, a snapped one nearer the edge, a toppled one inland
    px, py = 300.0, -830.0
    gz = ground_min(footprint(px, py, 0, 80, 80, 3), sink=20.0)
    place("pillar", (px, py, gz), 10.0, 1.3, label="Column", sub="Colonnade")
    ground_ivy(px, py, 2, 140.0)
    # SM-Pillar-02 is modelled as two parts with a gap (the top floats when upright): lying down it reads as a
    # column that fell and broke in two
    px, py = 480.0, -1060.0
    place("pillar_broken", (px, py, ground(px, py) + 70.0), 105.0, 1.3, pitch=88.0, anchor="center",
          label="Column_Broken", sub="Colonnade")
    ground_ivy(px, py, 2, 140.0)
    fx, fy = 170.0, -560.0
    place("pillar", (fx, fy, ground(fx, fy) + 78.0), 10.0, 1.3, pitch=88.0, anchor="center",
          label="Column_Fallen", sub="Colonnade")
    rubble_at(480.0, -1120.0, 3, 140.0, keys=("block_s", "slab_a"), scale=(0.3, 0.5))

    ground_ivy(TX, TY + 300, 4, 380.0)
    ground_ivy(ax0 - 300, ay0 + 80, 3, 280.0)
    log("ruin: %d actors" % len(spawned))
    return len(spawned)


build()
