"""
Set dressing and lighting for the desert island in the CURRENTLY OPEN level (L_FloatingDesert), on top of
build_desert_island.py's terrain and the hand-placed temples. Mood: a magical, abandoned oasis
(Artboard/styles_05.jpg plus the desert/oasis references): warm low sun, long soft shadows, haze in the distance,
turquoise water, golden light at the temples.

Run in the open editor after build_desert_island.py (Tools > Execute Python Script, or exec over the MCP server).
Re-running replaces everything it made: actors in the outliner folders DesertDressing and DesertLighting.
Hand-placed actors are never touched; every spot is checked with a ground trace, so nothing lands on the temples,
in the water or off the island (except what is meant to: lily pads, cliff ledges, hanging vines).

  A  Oasis      palm groups, reeds and water plants on the shore and the creek banks, lily pads, sandbanks and
                stones in the shallows, green ground cover and flowers on the damp ground around the water
  B  Left temple (colonnade, west)   broken column stumps, fallen columns, wall remnants, sandstone blocks and
                rubble, sand drifts against the ruins, palms behind it
  C  Right temple (dome, east)       statues and columns at the entrance, braziers with fire, lanterns, wall
                remnants and blocks, sand drifts, warm point lights and a golden light on the dome
  D  Island edge rock formations and stacks on the rim, ledges sticking out of the cliff, dry shrubs and twigs
                (the project has no cactus asset), vines hanging over the edge
  Lighting      warm low sun with soft shadows, sky light, sky atmosphere, height fog (haze below and in the
                distance), post process (warm grade, vignette), fireflies over the water
"""
import math
import random

import unreal

SEED = 23
FOLDER = "DesertDressing"
LIGHT_FOLDER = "DesertLighting"
OLD_LIGHT_FOLDER = "PreviewLighting"
MAT_DIR = "/Game/PAB/Materials/DesertIsland"
MAT_SAND_DRIFT = MAT_DIR + "/M_SandDrift"
MAT_BOULDER = MAT_DIR + "/M_DesertBoulder"
BUILD_SCRIPT = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/build_desert_island.py"

EGY = "/Game/Stylized_Egypt/Meshes/"
KOBO = "/Game/Kobo_Nature/Meshes/"
LUSH = "/Game/LUSH_StylizedEnvironmentSet/Foliage/"
SHX = "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Grass_Flowers_Foliage/Meshes/"
ORA_DESERT = "/Game/Orasot_Bundle/Stylized_Landscape_5_Bioms/Biom_Desert/StaticMeshes/"
ORA_FOREST = "/Game/Orasot_Bundle/StylizedForestLandscape/Meshes/"
ORA_LOWPOLY = "/Game/Orasot_Bundle/LowPolyForestVol2/StaticMeshes/Environment/"

PALMS = [(EGY + "plants/SM_tree_01", (0.26, 0.44))]          # the pack's palm, as on the hand-placed ones
REED_TALL = LUSH + "Grass/SM_Grass_Tiny"                        # stretched upwards it reads as reeds
REEDS = [(REED_TALL, (0.7, 1.0))] * 5 + [(EGY + "plants/SM_bush_02", (0.18, 0.26)), (SHX + "SM_Fol_Plant_17", (1.0, 1.3))]
LILY = LUSH + "Plants/SM_LilyPad"
TARO = [LUSH + "Plants/SM_Plant_Taro_01", LUSH + "Plants/SM_Plant_Taro_02"]
GREEN_COVER = [(LUSH + "Grass/SM_Grass_Tiny", (0.7, 1.1)), (EGY + "plants/SM_bush_02", (0.25, 0.4)),
               (KOBO + "SM-Plants/SM-Plants-06", (0.7, 1.0))]
FLOWERS = [(LUSH + "Flowers/SM_FlowerClump_%s_0%d" % (c, i), (0.6, 0.9)) for c in "ACD" for i in (1, 2)] + \
          [(SHX + "SM_Fol_Flower_Clump_4", (0.8, 1.1))]
DRY = [(ORA_DESERT + "SM_Bush_many_2", (0.45, 0.7)), (EGY + "plants/SM_bush_03", (0.45, 0.7)),
       (EGY + "plants/SM_grass", (0.9, 1.4)), (EGY + "plants/SM_bush_01", (0.3, 0.45))]
TWIGS = [(ORA_FOREST + "SM_Twig_2", (0.6, 0.9)), (ORA_FOREST + "SM_Twig_3", (0.5, 0.8)),
         (ORA_LOWPOLY + "SM_Env_fallen_branch_6", (0.5, 0.8)), (ORA_LOWPOLY + "SM_Env_fallen_branch_8", (0.4, 0.6))]
VINES = [EGY + "plants/SM_vine_01", EGY + "plants/SM_vine_04", EGY + "plants/SM_vine_05"]
STONE = EGY + "stones/SM_stone_%02d"
BLOCKS = [EGY + "building/SM_block_%02d" % i for i in (2, 3, 4, 5, 6, 7, 8)]
COLUMN = EGY + "building/SM_building_column_02"
COLUMN_FANCY = EGY + "building/SM_building_column_01"
CAPITAL = EGY + "building/SM_building_part_07"
WALLS = [EGY + "building/SM_wall_%02d" % i for i in (3, 4, 5, 8, 9)]
WALL_CORNER = EGY + "building/SM_wall_corner_04"
STATUE = EGY + "props/SM_egyptian_statue_01"
JUGS = [EGY + "props/SM_jug_broken_0%d" % i for i in (1, 2, 3)] + [EGY + "props/SM_jug_0%d" % i for i in (1, 3)]
STAIRS = EGY + "building/SM_stairs_01"
LANTERN = "/Game/Asian_Village/meshes/props/SM_lantern_02"
BRAZIER = "/Game/Kobo_Dungeon/Meshes/SM-Brazier-02-01"
FIRE = "/Game/Vefects/Free_Fire/Shared/Particles/NS_Fire_Small"
FIREFLIES = "/Game/Crystal_cave/Fx/NS_fireflies_particle"

# Layout of the hand-placed temples (world cm)
LEFT_COLS = [(-1600.0, 115.0), (-1470.0, -40.0), (-1340.0, -195.0), (-1210.0, -340.0)]   # colonnade row
DOME = (1470.0, -470.0)
ENTRANCE = (972.0, -183.0)                                                              # porch, faces the lake

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)
TAU = 2.0 * math.pi

# island shape (lake, creek, outline, cliff) from the terrain script, without rebuilding anything
G = {"unreal": unreal, "NO_BUILD": True, "__file__": BUILD_SCRIPT}
exec(compile(open(BUILD_SCRIPT, encoding="utf-8").read(), BUILD_SCRIPT, "exec"), G)
LAKE_C, LAKE_R, WATER_Z = G["LAKE_C"], G["LAKE_R"], G["WATER_Z"]
lake_dn, creek_near, creek_hw = G["lake_dn"], G["creek_near"], G["creek_hw"]
CREEK_PTS, CREEK_S, I_MOUTH = G["CREEK_PTS"], G["CREEK_S"], G["I_MOUTH"]
NA, THETA, CUT, J_MOUTH = G["NA"], G["THETA"], G["CUT"], G["J_MOUTH"]
edge_xy, wall_point, level_at, mouth_falloff = G["edge_xy"], G["wall_point"], G["level_at"], G["mouth_falloff"]
EDGE = [edge_xy(j) for j in range(NA)]


def log(msg):
    unreal.log_warning("[PAB desert dressing] " + str(msg))


# ---------------------------------------------------------------- queries
WORLD = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
SPAWNED = []          # traces ignore what this script placed


def ground(x, y):
    """(z, label of the hit actor) of the topmost surface, or (None, None) off the island."""
    hit = unreal.SystemLibrary.line_trace_single(
        WORLD, unreal.Vector(x, y, 1500.0), unreal.Vector(x, y, -1500.0),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, SPAWNED, unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None, None
    t = hit.to_tuple()
    if not t[0] or t[9] is None:
        return None, None
    return t[4].z, t[9].get_actor_label()


def rim_dist(x, y):
    return min(math.hypot(x - ex, y - ey) for ex, ey in EDGE[::3])


def creek_dist(x, y):
    c = creek_near(x, y)
    return 1e9 if c is None else c[0] - creek_hw(c[1])


def sand_z(x, y, r=0.0, rim=60.0, water=1.12, creek=30.0):
    """Ground height if the spot (and a ring of radius r around it) is open terrain: not on a building, not in
    the lake or the creek, at least `rim` cm from the edge. None otherwise."""
    if lake_dn(x, y) < water or creek_dist(x, y) < creek + r or rim_dist(x, y) < rim + r:
        return None
    z, label = ground(x, y)
    if label != "DesertIsland_Terrain":
        return None
    if r > 0:
        for k in range(6):
            a = TAU * k / 6
            zz, ll = ground(x + math.cos(a) * r, y + math.sin(a) * r)
            if ll != "DesertIsland_Terrain":
                return None
    return z


# ---------------------------------------------------------------- spawning
_mesh_cache = {}


def mesh(path):
    if path not in _mesh_cache:
        m = unreal.load_asset(path)
        if m is None:
            raise RuntimeError("missing asset " + path)
        b = m.get_bounding_box()
        _mesh_cache[path] = (m, b.min, b.max)
    return _mesh_cache[path]


def place(path, x, y, z, folder, yaw=None, pitch=0.0, roll=0.0, scale=1.0, collide=False, base=True,
          material=None, sink=0.0, shadow=True):
    """Spawns a mesh. base=True: the mesh's lowest point (unrotated) sits at z - sink; else its pivot is at z."""
    m, mn, mx = mesh(path)
    s = scale if isinstance(scale, (tuple, list)) else (scale, scale, scale)
    if base:
        z = z - mn.z * s[2] - sink
    yaw = rng.uniform(0, 360) if yaw is None else yaw
    a = actor_sub.spawn_actor_from_object(m, unreal.Vector(x, y, z), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    a.set_actor_scale3d(unreal.Vector(*s))
    a.set_folder_path(FOLDER + "/" + folder)
    a.set_actor_label("DD_%s_%03d" % (folder.split("/")[-1], len(SPAWNED)))
    c = a.static_mesh_component
    c.set_editor_property("use_default_collision", collide == "default")
    if collide != "default":
        c.set_collision_profile_name("BlockAll" if collide else "NoCollision")
    if material:
        for i in range(c.get_num_materials()):
            c.set_material(i, unreal.load_asset(material))
    if not shadow:
        c.set_editor_property("cast_shadow", False)
    SPAWNED.append(a)
    return a


def pick(table):
    path, (s0, s1) = rng.choice(table)
    s = rng.uniform(s0, s1)
    if path == REED_TALL and table is REEDS:
        return path, (s * 0.55, s * 0.55, s * rng.uniform(1.8, 2.6))
    return path, s


def scatter(table, folder, n, centre, radius, tries=8, **check):
    """n items from table within radius of centre, on open sand (see sand_z)."""
    out = 0
    for _ in range(n * tries):
        if out >= n:
            break
        a, r = rng.uniform(0, TAU), radius * math.sqrt(rng.random())
        x, y = centre[0] + math.cos(a) * r, centre[1] + math.sin(a) * r
        z = sand_z(x, y, **check)
        if z is None:
            continue
        path, s = pick(table)
        place(path, x, y, z, folder, scale=s, sink=2.0)
        out += 1
    return out


def lake_point(a, dn):
    rr = LAKE_R * (1.0 + G["lake_shape"](a)) * dn
    return LAKE_C[0] + math.cos(a) * rr, LAKE_C[1] + math.sin(a) * rr


# ---------------------------------------------------------------- material: sand drifts
def ensure_sand_drift_material():
    """The terrain's sand (T_sand, SAND_TINT) on world-aligned UVs, so drifts blend into the ground."""
    if eal.does_asset_exist(MAT_SAND_DRIFT):
        return
    d, n = MAT_SAND_DRIFT.rsplit("/", 1)
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(n, d, unreal.Material, unreal.MaterialFactoryNew())
    wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -900, 0)
    mask = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -750, 0)
    for k, v in (("r", True), ("g", True), ("b", False), ("a", False)):
        mask.set_editor_property(k, v)
    mel.connect_material_expressions(wp, "", mask, "")
    div = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -600, 0)
    div.set_editor_property("const_b", 400.0)
    mel.connect_material_expressions(mask, "", div, "A")
    MP = unreal.MaterialProperty
    for i, (tex, normal) in enumerate(((G["T_SAND"][0], False), (G["T_SAND"][1], True))):
        ts = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, i * 250)
        ts.set_editor_property("texture", unreal.load_asset(tex))
        if normal:
            ts.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(div, "", ts, "UVs")
        if normal:
            mel.connect_material_property(ts, "RGB", MP.MP_NORMAL)
        else:
            tint = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, -150)
            tint.set_editor_property("constant", unreal.LinearColor(*G["SAND_TINT"], 1.0))
            mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 0)
            mel.connect_material_expressions(ts, "RGB", mul, "A")
            mel.connect_material_expressions(tint, "", mul, "B")
            mel.connect_material_property(mul, "", MP.MP_BASE_COLOR)
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -150, 300)
    rough.set_editor_property("r", 0.92)
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(MAT_SAND_DRIFT, only_if_is_dirty=False)


def sand_drift(x, y, size, folder, yaw=None, height=0.12):
    """A low mound of sand (a flattened stone in the terrain's sand material), half sunk into the ground."""
    z, _ = ground(x, y)
    if z is None:
        return None
    sx = size / 420.0
    return place(STONE % 2, x, y, z, folder, yaw=yaw, scale=(sx, sx * rng.uniform(0.55, 0.9), height),
                 base=False, material=MAT_SAND_DRIFT, sink=0.0)


# ---------------------------------------------------------------- A: oasis
def dress_oasis():
    f = "A_Oasis"
    n = 0
    # palm groups: a few small clusters around the water and along the creek
    groups = [((80.0, -520.0), 2), ((760.0, -600.0), 2), ((640.0, 420.0), 2), ((-460.0, -360.0), 2),
              ((-640.0, 480.0), 2)]
    for (cx, cy), count in groups:
        placed = 0
        for _ in range(40):
            if placed >= count:
                break
            a, r = rng.uniform(0, TAU), rng.uniform(0, 230)
            x, y = cx + math.cos(a) * r, cy + math.sin(a) * r
            z = sand_z(x, y, r=60.0, water=1.7, creek=90.0)      # crowns stay off the water
            if z is None or any(math.hypot(x - p.get_actor_location().x, y - p.get_actor_location().y) < 170
                                for p in SPAWNED if "/Palms" in str(p.get_folder_path())):
                continue
            path, s = pick(PALMS)
            place(path, x, y, z, f + "/Palms", scale=s, pitch=rng.uniform(-5, 5), roll=rng.uniform(-5, 5),
                  collide="default", sink=5.0)
            placed += 1
            n += 1
    # reeds in clumps on the shore (the east shore towards the temple stays open)
    for k in range(9):
        a0 = TAU * k / 9 + rng.uniform(-0.2, 0.2)
        if -0.6 < (a0 + math.pi) % TAU - math.pi < 0.5:      # east (+X) side: the temple path
            continue
        for _ in range(rng.randint(4, 7)):
            a = a0 + rng.uniform(-0.18, 0.18)
            x, y = lake_point(a, rng.uniform(0.92, 1.12))
            if creek_dist(x, y) < 20.0:
                continue
            z, label = ground(x, y)
            if label != "DesertIsland_Terrain":
                continue
            path, s = pick(REEDS)
            place(path, x, y, max(z, WATER_Z - 6.0), f + "/Reeds", scale=s, sink=3.0)
            n += 1
    # reeds and grass along the creek banks
    i = 4
    while i < I_MOUTH - 6:
        x, y = CREEK_PTS[i]
        (ax, ay), (bx, by) = CREEK_PTS[i], CREEK_PTS[i + 1]
        fl = math.hypot(bx - ax, by - ay) or 1.0
        side = rng.choice((-1.0, 1.0))
        o = side * creek_hw(CREEK_S[i]) * rng.uniform(0.85, 1.25)
        px, py = x - (by - ay) / fl * o, y + (bx - ax) / fl * o
        z, label = ground(px, py)
        if label == "DesertIsland_Terrain" and lake_dn(px, py) > 1.2:
            path, s = pick(REEDS)
            place(path, px, py, z, f + "/Reeds", scale=s, sink=3.0)
            n += 1
        i += rng.randint(3, 6)
    # lily pads in small groups on the lake
    for k in range(4):
        a0 = rng.uniform(0, TAU)
        d0 = rng.uniform(0.35, 0.7)
        for _ in range(rng.randint(2, 4)):
            x, y = lake_point(a0 + rng.uniform(-0.25, 0.25), d0 + rng.uniform(-0.1, 0.12))
            place(LILY, x, y, WATER_Z + 0.4, f + "/Water", scale=rng.uniform(0.35, 0.7), base=False, shadow=False)
            n += 1
    # taro on the shore
    for a in (2.2, 3.9, 4.6, 1.3):
        x, y = lake_point(a + rng.uniform(-0.15, 0.15), rng.uniform(1.02, 1.15))
        z, label = ground(x, y)
        if label == "DesertIsland_Terrain" and creek_dist(x, y) > 40:
            place(rng.choice(TARO), x, y, z, f + "/Reeds", scale=rng.uniform(0.45, 0.65), sink=3.0)
            n += 1
    # sandbanks and stones in the shallows
    for a in (0.9, 2.7, 4.2):
        x, y = lake_point(a + rng.uniform(-0.2, 0.2), rng.uniform(0.72, 0.86))
        place(STONE % 2, x, y, WATER_Z + 3.0, f + "/Water", scale=(rng.uniform(0.25, 0.4), rng.uniform(0.16, 0.24), 0.08),
              base=False, material=MAT_SAND_DRIFT)
        n += 1
    for _ in range(14):
        x, y = lake_point(rng.uniform(0, TAU), rng.uniform(0.78, 1.08))
        if creek_dist(x, y) < 30:
            continue
        place(STONE % rng.choice((4, 5, 6, 7)), x, y, WATER_Z - 4.0, f + "/Stones", scale=rng.uniform(0.6, 1.4),
              base=False)
        n += 1
    # green ground cover and flowers on the damp ground around the water and along the creek
    n += scatter(GREEN_COVER, f + "/Plants", 34, LAKE_C, LAKE_R * 2.3, water=1.12, creek=25.0)
    n += scatter(FLOWERS, f + "/Flowers", 14, LAKE_C, LAKE_R * 2.1, water=1.15, creek=30.0)
    for k in range(0, I_MOUTH - 10, 9):
        n += scatter(GREEN_COVER + FLOWERS[:4], f + "/Plants", 1, CREEK_PTS[k], 220.0, tries=12, creek=40.0)
    return n


# ---------------------------------------------------------------- B: left temple
def dress_left_temple():
    f = "B_LeftTemple"
    n = 0
    (x0, y0), (x1, y1) = LEFT_COLS[0], LEFT_COLS[-1]
    L = math.hypot(x1 - x0, y1 - y0)
    ux, uy = (x1 - x0) / L, (y1 - y0) / L            # along the colonnade (towards the south-east end)
    nx, ny = -uy, ux                                  # across (towards the creek)
    step = L / (len(LEFT_COLS) - 1)
    yaw_row = math.degrees(math.atan2(uy, ux))

    def at(s, o):
        return x0 + ux * s + nx * o, y0 + uy * s + ny * o

    # broken column stumps: the colonnade's lost continuation, and a second, ruined row across the floor
    stumps = [(-step, 0.0, 120.0), (L + step, 0.0, 70.0), (L + 2 * step, 0.0, 40.0),
              (-0.2 * step, 330.0, 90.0), (step * 1.1, 330.0, 140.0), (step * 2.2, 330.0, 55.0),
              (step * 3.3, 330.0, 100.0)]
    for s, o, visible in stumps:
        x, y = at(s, o)
        z, label = ground(x, y)
        if z is None or rim_dist(x, y) < 120:
            continue
        sc = 0.5
        place(COLUMN, x, y, z, f + "/Columns", yaw=rng.uniform(0, 90), pitch=rng.uniform(-4, 4), scale=sc,
              collide=True, sink=400.0 * sc - visible)
        for _ in range(rng.randint(1, 3)):            # fallen chunks at its foot
            a = rng.uniform(0, TAU)
            bx, by = x + math.cos(a) * rng.uniform(70, 140), y + math.sin(a) * rng.uniform(70, 140)
            bz, _ = ground(bx, by)
            if bz is not None:
                place(rng.choice(BLOCKS), bx, by, bz, f + "/Rubble", pitch=rng.uniform(-15, 15),
                      roll=rng.uniform(-15, 15), scale=rng.uniform(0.15, 0.25), collide=True, sink=6.0)
        sand_drift(x + rng.uniform(-20, 20), y + rng.uniform(-20, 20), rng.uniform(170, 240), f + "/SandDrifts")
        n += 2
    # fallen columns lying in the sand
    for s, o, yaw_off in ((L + 1.2 * step, -170.0, 70.0), (-1.6 * step, 220.0, -35.0), (step * 1.6, -230.0, 15.0)):
        x, y = at(s, o)
        z, label = ground(x, y)
        if z is None or rim_dist(x, y) < 250:
            continue
        sc = 0.45
        place(COLUMN, x, y, z + 15.0, f + "/Columns", yaw=yaw_row + yaw_off, pitch=90.0, roll=rng.uniform(0, 360),
              scale=sc, collide=True, base=False)
        sand_drift(x, y, 260.0, f + "/SandDrifts", yaw=yaw_row + yaw_off, height=0.1)
        n += 2
    # wall remnants, mostly buried
    walls = [(L + 0.6 * step, -300.0, yaw_row + 90.0, 110.0), (-1.4 * step, -150.0, yaw_row + 15.0, 80.0),
             (step * 2.6, 520.0, yaw_row, 60.0), (step * 0.6, -330.0, yaw_row - 5.0, 95.0)]
    for s, o, yaw, visible in walls:
        x, y = at(s, o)
        z, label = ground(x, y)
        if z is None or rim_dist(x, y) < 200 or creek_dist(x, y) < 120:
            continue
        sc = 0.45
        place(rng.choice(WALLS + [WALL_CORNER]), x, y, z, f + "/Walls", yaw=yaw + rng.uniform(-6, 6),
              roll=rng.uniform(-3, 3), scale=sc, collide=True, sink=400.0 * sc - visible)
        sand_drift(x + math.cos(math.radians(yaw)) * 90, y + math.sin(math.radians(yaw)) * 90, 280.0,
                   f + "/SandDrifts", yaw=yaw, height=0.14)
        n += 2
    # blocks, rubble and broken jugs around the ruin
    cx, cy = at(L * 0.5, 100.0)
    for _ in range(80):
        if n > 75:
            break
        a, r = rng.uniform(0, TAU), rng.uniform(250, 900)
        x, y = cx + math.cos(a) * r, cy + math.sin(a) * r
        if rim_dist(x, y) < 100 or creek_dist(x, y) < 60 or lake_dn(x, y) < 1.3:
            continue
        z, label = ground(x, y)
        if z is None:
            continue
        roll = rng.random()
        if roll < 0.5:
            place(rng.choice(BLOCKS), x, y, z, f + "/Rubble", pitch=rng.uniform(-12, 12), roll=rng.uniform(-12, 12),
                  scale=rng.uniform(0.15, 0.32), collide=True, sink=8.0)
        elif roll < 0.8:
            place(STONE % rng.choice((4, 5, 6, 7)), x, y, z, f + "/Rubble", scale=rng.uniform(0.7, 1.5), sink=2.0)
        else:
            place(rng.choice(JUGS), x, y, z, f + "/Rubble", scale=rng.uniform(0.4, 0.6), pitch=rng.uniform(-20, 20),
                  sink=4.0)
        n += 1
    # sand drifting over the edges of the tiled floor
    for s, o in ((-0.5 * step, -230.0), (L * 0.5, -260.0), (L + 0.3 * step, 150.0), (-1.0 * step, 400.0),
                 (L * 0.3, 560.0), (L * 0.8, 480.0)):
        x, y = at(s, o)
        if rim_dist(x, y) > 120 and creek_dist(x, y) > 80:
            sand_drift(x, y, rng.uniform(260, 380), f + "/SandDrifts", yaw=yaw_row + rng.uniform(-30, 30), height=0.13)
            n += 1
    # palms behind the temple (north side)
    for x, y in ((-1480.0, -700.0), (-1300.0, -820.0), (-1720.0, -480.0), (-900.0, -780.0)):
        x, y = x + rng.uniform(-60, 60), y + rng.uniform(-60, 60)
        z = sand_z(x, y, r=50.0, rim=150.0)
        if z is not None:
            path, s = pick(PALMS)
            place(path, x, y, z, f + "/Palms", scale=s, pitch=rng.uniform(-6, 6), collide="default", sink=5.0)
            n += 1
    n += scatter(DRY, f + "/Plants", 8, at(L * 0.5, 0.0), 900.0, rim=120.0)
    return n


# ---------------------------------------------------------------- C: right temple
LIGHTS = []   # (x, y, z, intensity, radius, colour) point lights, spawned by light_scene()


def dress_right_temple():
    f = "C_RightTemple"
    n = 0
    dx, dy = ENTRANCE[0] - DOME[0], ENTRANCE[1] - DOME[1]
    dl = math.hypot(dx, dy)
    ux, uy = dx / dl, dy / dl                          # out of the entrance, towards the lake
    px, py = -uy, ux
    face = math.degrees(math.atan2(uy, ux))

    def at(s, o):
        return ENTRANCE[0] + ux * s + px * o, ENTRANCE[1] + uy * s + py * o

    # statues flanking the entrance, columns with capitals further out
    for side in (-1.0, 1.0):
        x, y = at(150.0, side * 190.0)
        z, _ = ground(x, y)
        place(STATUE, x, y, z, f + "/Statues", yaw=face + STATUE_YAW, scale=0.24, collide=True, sink=2.0)
        x, y = at(330.0, side * 250.0)
        z, _ = ground(x, y)
        broken = side > 0
        sc = 0.42
        place(COLUMN_FANCY, x, y, z, f + "/Columns", yaw=rng.uniform(0, 90), scale=sc, collide=True,
              sink=120.0 if broken else 2.0)
        if not broken:
            place(CAPITAL, x, y, z + 430.0 * sc - 2.0, f + "/Columns", yaw=face, scale=0.6, collide=True)
        else:   # its capital lies in the sand
            cx, cy = at(400.0, side * 330.0)
            cz, _ = ground(cx, cy)
            place(CAPITAL, cx, cy, cz, f + "/Columns", pitch=rng.uniform(70, 100), scale=0.55, collide=True, sink=10.0)
        # braziers in front of the statues, lanterns on the ground beside them
        x, y = at(240.0, side * 120.0)
        z, _ = ground(x, y)
        place(BRAZIER, x, y, z, f + "/Lights", scale=0.45, collide=True)
        fire = actor_sub.spawn_actor_from_object(unreal.load_asset(FIRE), unreal.Vector(x, y, z + 245.0 * 0.45 - 4.0))
        fire.set_actor_scale3d(unreal.Vector(0.35, 0.35, 0.35))
        fire.set_folder_path(FOLDER + "/" + f + "/Lights")
        SPAWNED.append(fire)
        LIGHTS.append((x, y, z + 150.0, 12.0, 520.0, (1.0, 0.55, 0.22)))
        x, y = at(90.0, side * 300.0)
        z, _ = ground(x, y)
        place(LANTERN, x, y, z, f + "/Lights", scale=0.7, collide=False)
        LIGHTS.append((x, y, z + 75.0, 2.5, 260.0, (1.0, 0.65, 0.3)))
        n += 6
    # a short flight of steps leading to the porch's side, and stumps of the old enclosure around the temple
    x, y = at(-60.0, 380.0)
    z, label = ground(x, y)
    if label == "DesertIsland_Terrain":
        place(STAIRS, x, y, z, f + "/Ruins", yaw=face + 90.0, scale=0.3, collide=True, sink=4.0)
        n += 1
    for k in range(9):
        a = math.atan2(uy, ux) + math.radians(40 + k * 32 + rng.uniform(-8, 8))
        r = rng.uniform(600, 700)
        x, y = DOME[0] + math.cos(a) * r, DOME[1] + math.sin(a) * r
        if rim_dist(x, y) < 140:
            continue
        z, label = ground(x, y)
        if label != "DesertIsland_Terrain":
            continue
        kind = k % 3
        if kind == 0:
            place(COLUMN, x, y, z, f + "/Ruins", yaw=rng.uniform(0, 90), scale=0.42, collide=True,
                  sink=400.0 * 0.42 - rng.uniform(40, 120))
        elif kind == 1:
            place(rng.choice(WALLS), x, y, z, f + "/Ruins", yaw=math.degrees(a) + 90.0 + rng.uniform(-10, 10),
                  scale=0.4, collide=True, sink=400.0 * 0.4 - rng.uniform(50, 100))
        else:
            for _ in range(3):
                bx, by = x + rng.uniform(-90, 90), y + rng.uniform(-90, 90)
                bz, _ = ground(bx, by)
                if bz is not None:
                    place(rng.choice(BLOCKS), bx, by, bz, f + "/Ruins", pitch=rng.uniform(-14, 14),
                          scale=rng.uniform(0.18, 0.3), collide=True, sink=6.0)
        sand_drift(x + rng.uniform(-40, 40), y + rng.uniform(-40, 40), rng.uniform(200, 300), f + "/SandDrifts")
        n += 2
    # sand blown against the temple walls
    for k in range(7):
        a = math.atan2(uy, ux) + math.radians(60 + k * 36)
        x, y = DOME[0] + math.cos(a) * 470.0, DOME[1] + math.sin(a) * 470.0
        if rim_dist(x, y) > 80:
            sand_drift(x, y, rng.uniform(280, 380), f + "/SandDrifts", yaw=math.degrees(a) + 90.0, height=0.16)
            n += 1
    # warm lanterns along the path to the lake, golden light on the dome
    for s in (520.0, 760.0):
        for side in (-1.0, 1.0):
            x, y = at(s, side * rng.uniform(130, 170))
            z = sand_z(x, y, water=1.15)
            if z is not None:
                place(LANTERN, x, y, z, f + "/Lights", scale=rng.uniform(0.5, 0.65))
                LIGHTS.append((x, y, z + 70.0, 2.0, 240.0, (1.0, 0.65, 0.3)))
                n += 1
    LIGHTS.append((DOME[0] + ux * 650.0, DOME[1] + uy * 650.0, 600.0, 45.0, 1100.0, (1.0, 0.72, 0.35)))
    n += scatter(DRY, f + "/Plants", 8, DOME, 900.0, rim=120.0)
    return n


STATUE_YAW = -90.0    # the statue mesh faces -Y; this turns it to face along the yaw it is given


# ---------------------------------------------------------------- D: island edge
def dress_edge():
    f = "D_Edge"
    n = 0
    # rock formations on the rim: clusters of red boulders, some stacked, a few sandstone ones for variation
    j = rng.randint(0, NA - 1)
    while j < NA * 2:
        jj = j % NA
        j += rng.randint(16, 30)
        if mouth_falloff(jj, 14.0) > 0.01:
            continue
        ex, ey = EDGE[jj]
        r = math.hypot(ex, ey)
        inset = rng.uniform(60, 160)
        x, y = ex - ex / r * inset, ey - ey / r * inset
        z, label = ground(x, y)
        if label != "DesertIsland_Terrain" or lake_dn(x, y) < 1.5:
            continue
        red = rng.random() < 0.8
        mat = MAT_BOULDER if red else None
        kind = rng.random()
        if kind < 0.3:      # stack: a big stone with a smaller one on top
            s1 = rng.uniform(0.3, 0.45)
            a = place(STONE % rng.choice((1, 3)), x, y, z, f + "/Rocks", scale=s1, collide=True, material=mat,
                      pitch=rng.uniform(-8, 8), sink=25.0 * s1 / 0.4)
            top = a.get_actor_bounds(False)
            tz = top[0].z + top[1].z
            place(STONE % rng.choice((1, 2)), x + rng.uniform(-20, 20), y + rng.uniform(-20, 20), tz - 15.0,
                  f + "/Rocks", scale=s1 * rng.uniform(0.5, 0.7), collide=True, material=mat,
                  pitch=rng.uniform(-15, 15), roll=rng.uniform(-15, 15))
            n += 2
        elif kind < 0.45:   # tall spire
            s = rng.uniform(0.3, 0.4)
            place(STONE % 1, x, y, z, f + "/Rocks", scale=(s, s, s * rng.uniform(1.6, 2.1)), collide=True,
                  material=mat, pitch=rng.uniform(-6, 6), sink=30.0)
            n += 1
        else:               # cluster of 2-4
            for _ in range(rng.randint(2, 4)):
                bx, by = x + rng.uniform(-150, 150), y + rng.uniform(-150, 150)
                bz, lb = ground(bx, by)
                if lb != "DesertIsland_Terrain":
                    continue
                k = rng.choice((1, 2, 3, 3))
                place(STONE % k, bx, by, bz, f + "/Rocks", scale=rng.uniform(0.15, 0.38), collide=True,
                      material=mat, pitch=rng.uniform(-12, 12), roll=rng.uniform(-12, 12), sink=10.0)
                n += 1
        # dry shrubs and twigs between the rocks
        for _ in range(rng.randint(1, 3)):
            bx, by = x + rng.uniform(-220, 220), y + rng.uniform(-220, 220)
            bz = sand_z(bx, by, rim=40.0)
            if bz is not None:
                path, s = pick(DRY if rng.random() < 0.7 else TWIGS)
                place(path, bx, by, bz, f + "/Plants", scale=s, sink=3.0)
                n += 1
    # ledges: flat slabs sticking out of the upper cliff
    for k in range(22):
        jj = int((k + rng.uniform(0.1, 0.9)) / 22 * NA) % NA
        if mouth_falloff(jj, 16.0) > 0.01 or CUT[jj] > 120:
            continue
        depth = rng.choice((rng.uniform(260, 330), rng.uniform(580, 650), rng.uniform(980, 1050), rng.uniform(80, 160)))
        wx, wy = wall_point(jj, level_at(depth))
        r = math.hypot(wx, wy)
        s = rng.uniform(0.35, 0.6)
        place(STONE % 2, wx - wx / r * 50.0, wy - wy / r * 50.0, -depth, f + "/Ledges",
              scale=(s, s * rng.uniform(0.7, 1.0), s * rng.uniform(0.25, 0.4)), base=False, collide=True,
              material=MAT_BOULDER, pitch=rng.uniform(-6, 6), roll=rng.uniform(-6, 6))
        n += 1
    # vines and roots hanging over the edge
    for k in range(16):
        jj = int((k + rng.uniform(0.1, 0.9)) / 16 * NA) % NA
        if mouth_falloff(jj, 10.0) > 0.01:
            continue
        ex, ey = EDGE[jj]
        r = math.hypot(ex, ey)
        z, label = ground(ex - ex / r * 30.0, ey - ey / r * 30.0)
        if label != "DesertIsland_Terrain":
            continue
        tangent = math.degrees(math.atan2(ey, ex)) + 90.0
        s = rng.uniform(0.45, 0.75)
        # the vine mesh grows up from its pivot: turned upside down it hangs from the lip
        place(rng.choice(VINES), ex + ex / r * 12.0, ey + ey / r * 12.0, z + 12.0, f + "/Vines", yaw=tangent,
              roll=180.0, scale=s, base=False, shadow=False)
        n += 1
    # sparse dry plants and twigs across the open sand
    n += scatter(DRY, f + "/Plants", 26, (0.0, 0.0), 2000.0, rim=50.0)
    n += scatter(TWIGS, f + "/Plants", 12, (0.0, 0.0), 2000.0, rim=50.0)
    return n


# ---------------------------------------------------------------- lighting
SUN_COLOUR = (1.0, 0.74, 0.5)


def light_scene():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith((LIGHT_FOLDER, OLD_LIGHT_FOLDER)):
            actor_sub.destroy_actor(a)

    def spawn(cls, loc, rot=unreal.Rotator(), label=""):
        a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), rot)
        a.set_actor_label(label)
        a.set_folder_path(LIGHT_FOLDER)
        return a

    # warm, low sun from the south-west (behind the camera's left): long shadows towards the north-east
    sun = spawn(unreal.DirectionalLight, (0, 0, 3000), unreal.Rotator(roll=0, pitch=-26, yaw=-38), "Sun")
    c = sun.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_editor_property("intensity", 6.5)
    c.set_editor_property("use_temperature", True)
    c.set_editor_property("temperature", 4800.0)              # warm, slightly orange
    c.set_editor_property("light_source_angle", 2.2)          # soft shadow edges
    c.set_editor_property("atmosphere_sun_light", True)
    c.set_editor_property("dynamic_shadow_distance_movable_light", 12000.0)

    sky = spawn(unreal.SkyLight, (0, 0, 3000), label="SkyLight")
    c = sky.get_component_by_class(unreal.SkyLightComponent)
    c.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("real_time_capture", True)
    c.set_editor_property("intensity", 1.4)                   # soft, cool fill: shadows stay readable
    c.set_editor_property("lower_hemisphere_is_black", False)
    c.set_editor_property("lower_hemisphere_color", unreal.LinearColor(0.3, 0.17, 0.2, 1.0))

    # the planet's surface sits 20 km below the island, so there is no ground horizon at the island's height
    atm = spawn(unreal.SkyAtmosphere, (0, 0, -2000000), label="SkyAtmosphere")
    c = atm.get_component_by_class(unreal.SkyAtmosphereComponent)
    c.set_editor_property("transform_mode", unreal.SkyAtmosphereTransformMode.PLANET_TOP_AT_COMPONENT_TRANSFORM)
    c.set_editor_property("rayleigh_scattering", unreal.LinearColor(0.2, 0.4, 0.95, 1.0))
    c.set_editor_property("mie_scattering_scale", 0.006)       # a little dusty glow around the sun

    # haze: clear on the island, thicker below it and in the distance, tinted dusky pink
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, -1500), label="HeightFog")
    c = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    c.set_editor_property("fog_density", 0.02)
    c.set_editor_property("fog_height_falloff", 0.0016)
    c.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.55, 0.36, 0.42, 1.0))
    c.set_editor_property("directional_inscattering_luminance", unreal.LinearColor(1.0, 0.62, 0.32, 1.0))
    c.set_editor_property("directional_inscattering_exponent", 6.0)
    c.set_editor_property("start_distance", 4200.0)
    c.set_editor_property("fog_max_opacity", 0.65)

    # post process: a bit more contrast, slightly calmer reds, soft vignette, violet-tinted shadows
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="PostProcess")
    pp.set_editor_property("unbound", True)
    s = pp.get_editor_property("settings")
    for prop, value in (("bloom_intensity", 0.5), ("vignette_intensity", 0.4),
                        ("ambient_occlusion_intensity", 0.7), ("ambient_occlusion_radius", 160.0),
                        ("color_contrast", unreal.Vector4(1.05, 1.05, 1.05, 1.0)),
                        ("color_saturation", unreal.Vector4(0.92, 0.95, 1.0, 1.0)),
                        ("color_gain_shadows", unreal.Vector4(0.95, 0.92, 1.04, 1.0))):
        s.set_editor_property("override_" + prop, True)
        s.set_editor_property(prop, value)
    pp.set_editor_property("settings", s)

    # warm point lights: braziers, lanterns, the golden dome
    for i, (x, y, z, inten, radius, col) in enumerate(LIGHTS):
        pl = spawn(unreal.PointLight, (x, y, z), label="WarmLight_%02d" % i)
        c = pl.point_light_component
        c.set_editor_property("intensity", inten)
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("light_color", unreal.Color(r=int(255 * col[0]), g=int(255 * col[1]),
                                                          b=int(255 * col[2]), a=255))
        c.set_editor_property("cast_shadows", False)
        c.set_editor_property("source_radius", 20.0)

    # fireflies / magic motes over the water and at the temples
    for i, (x, y, z) in enumerate(((LAKE_C[0], LAKE_C[1], 80.0), (-300.0, 60.0, 80.0), (-1400.0, -100.0, 150.0),
                                   (ENTRANCE[0], ENTRANCE[1], 150.0))):
        a = actor_sub.spawn_actor_from_object(unreal.load_asset(FIREFLIES), unreal.Vector(x, y, z))
        a.set_actor_label("Fireflies_%d" % i)
        a.set_folder_path(LIGHT_FOLDER)


# ---------------------------------------------------------------- main
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def dress():
    clear_previous()
    SPAWNED[:] = []
    LIGHTS[:] = []
    ensure_sand_drift_material()
    counts = {"oasis": dress_oasis(), "left temple": dress_left_temple(), "right temple": dress_right_temple(),
              "edge": dress_edge()}
    light_scene()
    log("placed %s (%d actors), %d warm lights" % (counts, len(SPAWNED), len(LIGHTS)))
    return counts


if not globals().get("NO_DRESS"):
    dress()
