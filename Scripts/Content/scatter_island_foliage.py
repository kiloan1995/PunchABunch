"""
Dresses the floating island in the CURRENTLY OPEN level with vegetation and small natural detail. Run
build_floating_island.py and build_island_ruin.py first: plants are dropped onto the terrain by line traces and
skip the painted dirt paths, cracks, steep ground, and anything with collision on top of the terrain.

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file).
Re-running replaces the earlier result (the actor IslandFoliage). Change SEED for a different arrangement.

Nothing is spread evenly. A density field (low-frequency noise, boosted around trees, rocks, bushes, the ruin and
the island edge, lowered in the open middle that stays clear for gameplay) decides where things grow:
  - grass in large, dense clusters (taller in the middle of a cluster, shorter at its rim)
  - flowers in small groups of 3-7 of one kind; colours are picked by region, so neighbouring groups match
  - leafy ground plants and ferns, mushrooms in the shade of the ruin and the tree
  - short, thin grass and the odd small flower group along the path edges
  - the tree corner (west): bushes, ferns, roots, small rocks, mushrooms, a little forest floor
  - the bridge and crystal-rock side (east): bushes, lush grass at the bridge ends, rocks near the cliff edge,
    glowing plants around the blue crystal
  - the island edge: small bushes along the rim, rocks sticking out of the lip, green vines hanging over the edge,
    roots poking out of the cliff just below the lip
Everything goes into one actor, IslandFoliage, with one hierarchical instanced mesh component per mesh/material.
None of it has collision (it can't block a knock-off at the edge); grass casts no shadows.
"""
import math
import random

import unreal

SEED = 41
ACTOR_LABEL = "IslandFoliage"
ISLAND_SCRIPT = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/build_floating_island.py"
MAT_DIR = "/Game/PAB/Materials/Island"
GAMEPLAY_CENTRE = (100.0, 150.0)       # the open middle around the paths; kept sparse

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
rng = random.Random(SEED)
TAU = math.tau

# ---------------------------------------------------------------- palette
LUSH = "/Game/LUSH_StylizedEnvironmentSet/Foliage/"
HEX = "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Grass_Flowers_Foliage/Meshes/"
HEXF = "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/Meshes/Foliage/"
HEXR = "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/"
DSF = "/Game/DreamscapeSeries/DreamscapeMeadows/Meshes/Foliage/"
ORA = "/Game/Orasot_Bundle/LowPolyForestVol2/StaticMeshes/Environment/"

GRASS_TALL = [(HEX + "SM_Fol_Grass_Clump_1", (0.8, 1.2)), (HEX + "SM_Fol_Grass_Clump_2", (0.7, 1.1)),
              (HEX + "SM_Fol_Grass_Clump_3", (0.7, 1.0)), (HEXF + "SM_Fol_Grass_Clump_2", (0.8, 1.2)),
              (DSF + "SM_Grass_Clump_03", (0.45, 0.65))]
GRASS_SHORT = [(LUSH + "Grass/SM_Grass_Tiny", (0.45, 0.7)), (LUSH + "Grass/SM_Grass_Generic", (0.5, 0.85)),
               (HEX + "SM_Fol_Grass_Clump_3", (0.4, 0.55))]
FLOWERS = {  # one kind per group
    "blue": [(LUSH + "Flowers/SM_FlowerClump_B_01", (0.45, 0.75)), (LUSH + "Flowers/SM_FlowerClump_B_02", (0.45, 0.75))],
    "pink": [(LUSH + "Flowers/SM_FlowerClump_A_01", (0.45, 0.75)), (LUSH + "Flowers/SM_FlowerClump_A_02", (0.45, 0.75))],
    "white": [(LUSH + "Flowers/SM_FlowerClump_C_01", (0.45, 0.75)), (HEX + "SM_Fol_Flower_Clump_4", (0.35, 0.55))],
    "yellow": [(LUSH + "Flowers/SM_FlowerClump_D_01", (0.45, 0.7)), (HEX + "SM_Fol_Flower_Clump_1", (0.5, 0.75))],
    "anemone": [("/Game/Stylized_Flower_Pack/Mesh/SM_AnemoneGroup_0%d" % i, (0.9, 1.3)) for i in (1, 3, 6, 8)],
    "daisy": [(HEXF + "SM_Fol_Flower_Clump_1", (1.0, 1.5)), (HEXF + "SM_Fol_Flower_Clump_2", (1.0, 1.5))],
}
COLOUR_ORDER = ["blue", "white", "pink", "anemone", "blue", "daisy", "white", "yellow"]   # regions, blue/white lead
LEAFY = [("/Game/Stylized_PBR_Nature/Foliage/Assets/SM_Clover", (0.45, 0.75)), (HEX + "SM_Fol_Plant_19", (0.55, 0.9)),
         ("/Game/Stylized_PBR_Nature/Foliage/Assets/SM_Fern", (0.45, 0.75)),
         ("/Game/Orasot_Bundle/Stylized_Landscape_5_Bioms/Biom_Bamboo/StaticMeshes/SM_Fern_1", (0.5, 0.8))]
FERNS = [("/Game/Stylized_PBR_Nature/Foliage/Assets/SM_Fern", (0.6, 0.95)),
         ("/Game/Orasot_Bundle/Stylized_Landscape_5_Bioms/Biom_Bamboo/StaticMeshes/SM_Fern_1", (0.7, 1.0)),
         ("/Game/Orasot_Bundle/StylizedForestLandscape/Meshes/SM_Fern_2", (0.35, 0.5))]
BUSHES = [(DSF + "SM_Bushes_New_04", (0.22, 0.36)), (DSF + "SM_Bushes_New_06", (0.22, 0.36)),
          (DSF + "SM_Bushes_New_04_Flowers", (0.22, 0.34)), (HEX + "SM_Fol_Bush_1", (0.5, 0.8)),
          (HEXF + "SM_Fol_Bush_1", (0.35, 0.55))]
MUSHROOMS = [(DSF + "SM_Mushroom_0%d" % i, (0.5, 0.95)) for i in (1, 2, 3, 5, 6)]
SMALL_ROCKS = [(HEXR + "SM_Stone_Small_%d" % i, (0.5, 0.95)) for i in (1, 2, 3, 5)] + \
              [(HEXR + "SM_Stone_Large_1", (0.35, 0.55)), (HEXR + "SM_Stone_Cluster_1", (0.5, 0.8)),
               ("/Game/LUSH_StylizedEnvironmentSet/Meshes/Stones/SM_StoneSet_A", (0.7, 1.1))]
EDGE_ROCKS = [("/Game/Kobo_Nature/Meshes/SM-Rocks/SM-Rock-%02d" % i, (0.22, 0.4)) for i in (10, 11, 13, 14)] + \
             [(HEXR + "SM_Stone_Large_1", (0.6, 1.0)), ("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Forest_Sample/"
                                                         "Meshes/Stones/SM_Stone_Boulder_1", (0.3, 0.5))]
ROOTS = [(ORA + "SM_Env_fallen_branch_%d" % i, (0.6, 1.0)) for i in (2, 4, 5, 7, 9)] + \
        [(ORA + "SM_Env_fallen_branch_type2_%d" % i, (0.6, 0.9)) for i in (2, 3, 4)]
VINES = [("/Game/Stylized_Egypt/Meshes/plants/SM_vine_0%d" % i, (0.45, 0.8)) for i in (1, 3, 4, 5)]
GLOW_PLANTS = [(LUSH + "Flowers/SM_FlowerClump_B_01", (0.5, 0.8)), (LUSH + "Flowers/SM_FlowerClump_C_02", (0.5, 0.8)),
               (HEX + "SM_Fol_Plant_19", (0.4, 0.6))]
NO_SHADOW = {m for m, _ in GRASS_TALL + GRASS_SHORT}


def log(msg):
    unreal.log_warning("[PAB foliage] " + str(msg))


# ---------------------------------------------------------------- materials (built once per version)
VINE_MI = MAT_DIR + "/MI_IslandVine_v2"
CLIFF_MI = MAT_DIR + "/MI_IslandCliff_v2"     # from build_floating_island.py: edge rocks match the cliff
GLOW_MASTER = MAT_DIR + "/M_IslandGlowPlant_v1"
GLOW_MI = MAT_DIR + "/MI_IslandGlowPlant_v1"


def ensure_vine_material():
    """The Egypt vines have yellow leaves: an instance with a cool green hue."""
    if not eal.does_asset_exist(VINE_MI):
        src = unreal.load_asset("/Game/Stylized_Egypt/Meshes/plants/SM_vine_01").get_material(0)
        eal.duplicate_asset(src.get_path_name().split(".")[0], VINE_MI)
        mi = unreal.load_asset(VINE_MI)
        mel.set_material_instance_vector_parameter_value(mi, "hue_color", unreal.LinearColor(0.5, 1.0, 0.45, 1.0))
        eal.save_asset(VINE_MI, only_if_is_dirty=False)
    old = MAT_DIR + "/MI_IslandVine_v1"           # too dark: read as black silhouettes at night
    if eal.does_asset_exist(old):
        try:
            eal.delete_asset(old)
        except Exception:
            pass
    return unreal.load_asset(VINE_MI)


def ensure_glow_material():
    """Copy of the LUSH plant master that also glows with its own colour (scalar 'Glow'), and a teal instance."""
    if not eal.does_asset_exist(GLOW_MASTER):
        eal.duplicate_asset("/Game/LUSH_StylizedEnvironmentSet/_SharedAssets/Materials/M_Plants_Base", GLOW_MASTER)
        mat = unreal.load_asset(GLOW_MASTER)
        MP = unreal.MaterialProperty
        base = mel.get_material_property_input_node(mat, MP.MP_BASE_COLOR)
        base_out = mel.get_material_property_input_node_output_name(mat, MP.MP_BASE_COLOR)
        glow = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -300, 900)
        glow.set_editor_property("parameter_name", "Glow")
        glow.set_editor_property("default_value", 8.0)
        mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, 900)
        mel.connect_material_expressions(base, base_out, mul, "A")
        mel.connect_material_expressions(glow, "", mul, "B")
        mel.connect_material_property(mul, "", MP.MP_EMISSIVE_COLOR)
        mel.recompile_material(mat)
        eal.save_asset(GLOW_MASTER, only_if_is_dirty=False)
    if not eal.does_asset_exist(GLOW_MI):
        src = unreal.load_asset(LUSH + "Flowers/SM_FlowerClump_B_01").get_material(0)
        eal.duplicate_asset(src.get_path_name().split(".")[0], GLOW_MI)
        mi = unreal.load_asset(GLOW_MI)
        mel.set_material_instance_parent(mi, unreal.load_asset(GLOW_MASTER))
        mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(0.1, 0.85, 1.0, 1.0))
        mel.set_material_instance_scalar_parameter_value(mi, "Glow", 6.0)
        eal.save_asset(GLOW_MI, only_if_is_dirty=False)
    return unreal.load_asset(GLOW_MI)


# ---------------------------------------------------------------- island data and ground
island = {"__name__": "island", "unreal": unreal, "NO_BUILD": True}
exec(compile(open(ISLAND_SCRIPT, encoding="utf-8").read(), ISLAND_SCRIPT, "exec"), island)
path_paint = island["path_paint"]
Waves = island["Waves"]
smoothstep = island["smoothstep"]

# walkable outline in world space, with outward normals
EDGE = []
for j in range(island["NA"]):
    r, th = island["R_EDGE"][j], island["THETA"][j]
    EDGE.append(island["warp"](r * math.cos(th), r * math.sin(th)))
EDGE_N = []
for j, (x, y) in enumerate(EDGE):
    (ax, ay), (bx, by) = EDGE[j - 1], EDGE[(j + 1) % len(EDGE)]
    nx, ny = by - ay, -(bx - ax)
    ln = math.hypot(nx, ny) or 1.0
    nx, ny = nx / ln, ny / ln
    if nx * x + ny * y < 0:
        nx, ny = -nx, -ny
    EDGE_N.append((nx, ny))

# distance to the edge, cached on a 50 cm grid
_CELL = 50.0
_edge_cache = {}


def edge_dist(x, y):
    key = (int(x // _CELL), int(y // _CELL))
    d = _edge_cache.get(key)
    if d is None:
        cx, cy = (key[0] + 0.5) * _CELL, (key[1] + 0.5) * _CELL
        d = min(math.hypot(cx - ex, cy - ey) for ex, ey in EDGE)
        _edge_cache[key] = d
    return d


def ground(x, y):
    """(z, normal z) on bare island terrain, or None: off the island, or under something with collision."""
    hit = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, 1500.0), unreal.Vector(x, y, -1500.0),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    t = hit.to_tuple()
    actor = t[9]
    if not t[0] or actor is None or actor.get_actor_label() != "FloatingIsland_Terrain":
        return None
    return t[4].z, t[7].z


# ---------------------------------------------------------------- what's on the island (read from the level)
ANCHORS = []   # (x, y, radius, kind)


def gather_anchors():
    for a in actor_sub.get_all_level_actors():
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        folder = str(a.get_folder_path())
        if folder.startswith("FloatingIsland") or "Paving" in folder or "Ivy" in folder:
            continue
        sm = a.static_mesh_component.static_mesh
        name = sm.get_name() if sm else ""
        o, e = a.get_actor_bounds(False)
        if abs(o.x) > 2300 or abs(o.y) > 1800 or o.z < -300:
            continue
        foot = max(e.x, e.y)
        if "Tree" in name:
            ANCHORS.append((o.x, o.y, foot, "tree"))
        elif "Bush" in name:
            ANCHORS.append((o.x, o.y, foot, "bush"))
        elif "Rock" in name or "rock" in name or "crystal" in name.lower():
            ANCHORS.append((o.x, o.y, foot, "rock"))
        elif folder.startswith("IslandRuin") and foot > 100:
            ANCHORS.append((o.x, o.y, foot, "ruin"))


density_noise = Waves(8, 600.0, 1700.0, rng)
colour_noise_a = Waves(6, 900.0, 2200.0, rng)
colour_noise_b = Waves(6, 900.0, 2200.0, rng)


def density(x, y):
    d = 0.42 + 0.38 * density_noise(x, y)
    for ax, ay, rad, kind in ANCHORS:
        dist = math.hypot(x - ax, y - ay)
        reach = rad + (350.0 if kind in ("tree", "rock") else 220.0)
        if dist < reach:
            d += (0.55 if kind in ("tree", "rock", "bush") else 0.35) * (1.0 - smoothstep(rad * 0.6, reach, dist))
    d += 0.4 * (1.0 - smoothstep(0.0, 380.0, edge_dist(x, y)))
    gx, gy = GAMEPLAY_CENTRE
    d -= 0.45 * (1.0 - smoothstep(350.0, 950.0, math.hypot(x - gx, y - gy)))
    return max(0.0, min(1.0, d))


def region_colour(x, y):
    """Flower colour by region: neighbouring groups tend to match."""
    a = math.atan2(colour_noise_b(x, y), colour_noise_a(x, y))
    idx = int((a + math.pi) / TAU * len(COLOUR_ORDER)) % len(COLOUR_ORDER)
    if rng.random() < 0.15:                       # a few strays
        idx = rng.randrange(len(COLOUR_ORDER))
    return COLOUR_ORDER[idx]


# ---------------------------------------------------------------- instancing
instances = {}   # (mesh path, material override path or None) -> [Transform]
_bounds = {}


def bounds(mesh):
    if mesh not in _bounds:
        b = unreal.load_asset(mesh).get_bounding_box()
        _bounds[mesh] = (b.min, b.max)
    return _bounds[mesh]


def add(mesh, s, x, y, z, yaw=None, pitch=0.0, roll=0.0, material=None, anchor="bottom"):
    """anchor: which point of the mesh bounds lands on (x, y, z): 'bottom' (bottom centre), 'top' (top centre)
    or 'center'. Pivots differ between packs, so placement never relies on them."""
    mn, mx = bounds(mesh)
    az = {"bottom": mn.z, "top": mx.z, "center": (mn.z + mx.z) * 0.5}[anchor]
    rot = unreal.Rotator(roll=roll, pitch=pitch, yaw=rng.uniform(0, 360) if yaw is None else yaw)
    local = unreal.Vector((mn.x + mx.x) * 0.5 * s, (mn.y + mx.y) * 0.5 * s, az * s)
    off = unreal.MathLibrary.greater_greater_vector_rotator(local, rot)
    instances.setdefault((mesh, material), []).append(
        unreal.Transform(location=unreal.Vector(x, y, z) - off, rotation=rot, scale=unreal.Vector(s, s, s)))


def plant(entry, x, y, max_dirt=0.22, min_up=0.86, scale_mul=1.0, sink=3.0, tilt=5.0, material=None):
    """Bottom of the mesh on the terrain at (x, y), sunk by `sink` cm (scaled)."""
    mesh, (s0, s1) = entry
    g = ground(x, y)
    if g is None or g[1] < min_up:                # off the island, under a prop, in a crack or on a steep bump
        return False
    if path_paint(x, y)[0] > max_dirt:
        return False
    s = rng.uniform(s0, s1) * scale_mul
    add(mesh, s, x, y, g[0] - sink * s, pitch=rng.uniform(-tilt, tilt), roll=rng.uniform(-tilt, tilt),
        material=material)
    return True


def gauss_around(cx, cy, radius):
    a = rng.uniform(0, TAU)
    r = radius * min(1.15, abs(rng.gauss(0.0, 0.5)))
    return cx + math.cos(a) * r, cy + math.sin(a) * r, r / radius


def island_point():
    while True:
        x, y = rng.uniform(-2000, 2000), rng.uniform(-1500, 1500)
        if (x / 1980) ** 2 + (y / 1500) ** 2 < 1.0:
            return x, y


def pick_centres(n, min_gap, weight_pow=1.5, tries=6000, extra=None):
    out = []
    for _ in range(tries):
        if len(out) >= n:
            break
        x, y = island_point()
        if rng.random() > density(x, y) ** weight_pow:
            continue
        if path_paint(x, y)[0] > 0.1 or (extra and not extra(x, y)):
            continue
        if all(math.hypot(x - a, y - b) > min_gap for a, b in out):
            out.append((x, y))
    return out


# ---------------------------------------------------------------- groups
def grass_cluster(cx, cy):
    radius = rng.uniform(170, 380) * (0.75 + 0.5 * density(cx, cy))
    count = int(math.pi * radius * radius / (48.0 * 48.0) * 0.6)
    for _ in range(count):
        x, y, rr = gauss_around(cx, cy, radius)
        if rng.random() > 0.35 + 0.65 * density(x, y):
            continue
        tall = rr < 0.6
        entry = rng.choice(GRASS_TALL if tall or rng.random() < 0.4 else GRASS_SHORT)
        plant(entry, x, y, scale_mul=(1.0 if tall else 0.75))
    return radius


def flower_group(cx, cy, colour=None, n=None, spread=None, scale_mul=1.0, max_dirt=0.22):
    colour = colour or region_colour(cx, cy)
    entry = rng.choice(FLOWERS[colour])
    n = n or rng.randint(3, 7)
    spread = spread or rng.uniform(35, 80)
    for _ in range(n):
        x, y, _ = gauss_around(cx, cy, spread)
        plant(entry, x, y, scale_mul=scale_mul, max_dirt=max_dirt)


def leafy_patch(cx, cy, mushrooms=False):
    radius = rng.uniform(90, 200)
    for _ in range(int(radius / 18)):
        x, y, _ = gauss_around(cx, cy, radius)
        plant(rng.choice(LEAFY), x, y)
    if mushrooms:
        for _ in range(rng.randint(3, 6)):
            x, y, _ = gauss_around(cx, cy, radius * 0.6)
            plant(rng.choice(MUSHROOMS), x, y, sink=1.0)


def rock_group(cx, cy, n=None):
    for _ in range(n or rng.randint(1, 3)):
        x, y, _ = gauss_around(cx, cy, 70)
        plant(rng.choice(SMALL_ROCKS), x, y, sink=18.0, tilt=12.0, min_up=0.75)


# ---------------------------------------------------------------- areas
def meadow():
    clusters = []
    for cx, cy in pick_centres(42, 280.0):
        clusters.append((cx, cy, grass_cluster(cx, cy)))
    # flowers sit at the rims of the grass and around features, in small groups
    for cx, cy, rad in clusters:
        for _ in range(rng.randint(1, 3)):
            a = rng.uniform(0, TAU)
            r = rad * rng.uniform(0.6, 1.1)
            flower_group(cx + math.cos(a) * r, cy + math.sin(a) * r)
    for cx, cy in pick_centres(45, 200.0, weight_pow=2.0):
        flower_group(cx, cy)
    for cx, cy in pick_centres(18, 350.0, weight_pow=2.5):
        near_shade = any(k in ("tree", "ruin") and math.hypot(cx - ax, cy - ay) < rad + 600
                         for ax, ay, rad, k in ANCHORS)
        leafy_patch(cx, cy, mushrooms=near_shade)
    # sparse single tufts, following the density field
    for _ in range(900):
        x, y = island_point()
        if rng.random() < density(x, y) * 0.8:
            plant(rng.choice(GRASS_SHORT), x, y, max_dirt=0.08, scale_mul=0.85)


def path_edges():
    """Short, thin grass along both edges of every path; the odd small flower group."""
    for pts, hw in island["PATHS"]:
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            seg = math.hypot(bx - ax, by - ay)
            nx, ny = -(by - ay) / seg, (bx - ax) / seg
            d = rng.uniform(0, 40)
            while d < seg:
                for side in (-1, 1):
                    if rng.random() < 0.75:
                        off = side * hw * rng.uniform(0.85, 1.35)
                        px = ax + (bx - ax) * d / seg + nx * off + rng.uniform(-15, 15)
                        py = ay + (by - ay) * d / seg + ny * off + rng.uniform(-15, 15)
                        plant(rng.choice(GRASS_SHORT), px, py, max_dirt=0.5, scale_mul=0.7)
                if rng.random() < 0.08:
                    side = rng.choice([-1, 1]) * hw * 1.5
                    flower_group(ax + (bx - ax) * d / seg + nx * side, ay + (by - ay) * d / seg + ny * side,
                                 n=rng.randint(3, 4), spread=35, scale_mul=0.8, max_dirt=0.4)
                d += rng.uniform(35, 65)


def tree_corner():
    """West: the big tree, the rock and the crystal become a small forest corner."""
    trees = [(x, y, r) for x, y, r, k in ANCHORS if k == "tree"]
    for tx, ty, tr in trees:
        # roots radiating from the trunk, half buried (the branch meshes are long along their local Y)
        for i in range(6):
            a = TAU * i / 6 + rng.uniform(-0.3, 0.3)
            rx, ry = tx + math.cos(a) * 120, ty + math.sin(a) * 120
            g = ground(rx, ry)
            if g:
                mesh, (s0, s1) = rng.choice(ROOTS)
                add(mesh, rng.uniform(s0, s1) * 1.1, rx, ry, g[0] - 4, yaw=math.degrees(a) - 90.0,
                    pitch=rng.uniform(-6, 6), roll=rng.uniform(-8, 8), anchor="center")
        for _ in range(7):           # bushes in a loose ring
            a = rng.uniform(0, TAU)
            r = tr + rng.uniform(80, 380)
            plant(rng.choice(BUSHES), tx + math.cos(a) * r, ty + math.sin(a) * r, sink=10.0, tilt=3.0)
        for _ in range(30):          # ferns and leafy ground cover under the canopy
            x, y, _ = gauss_around(tx, ty, tr + 300)
            plant(rng.choice(FERNS + LEAFY), x, y)
        for _ in range(5):
            x, y, _ = gauss_around(tx, ty, tr + 250)
            flower_group(x, y)
        for _ in range(4):
            x, y, _ = gauss_around(tx, ty, tr + 300)
            rock_group(x, y)
        for _ in range(3):
            x, y, _ = gauss_around(tx, ty, tr + 200)
            leafy_patch(x, y, mushrooms=True)


def bridge_side():
    """East: bushes by the crystal rock and the hand-placed bushes, lush grass at the bridge ends,
    glowing plants around the blue crystal."""
    for ax, ay, rad, kind in ANCHORS:
        if kind == "rock" and ax > -500:
            for _ in range(3):
                a = rng.uniform(0, TAU)
                r = rad + rng.uniform(60, 220)
                plant(rng.choice(BUSHES), ax + math.cos(a) * r, ay + math.sin(a) * r, sink=10.0, tilt=3.0)
            for _ in range(2):
                x, y, _ = gauss_around(ax, ay, rad + 220)
                rock_group(x, y)
        if kind == "bush":
            for _ in range(3):
                x, y, _ = gauss_around(ax, ay, rad + 160)
                plant(rng.choice(FERNS), x, y)
    for bx, by in [(560.0, 540.0), (80.0, 360.0)]:       # bridge ends: grass and ferns hugging the abutments
        for _ in range(26):
            x, y, _ = gauss_around(bx, by, 320)
            plant(rng.choice(GRASS_TALL + FERNS), x, y, max_dirt=0.3)
        flower_group(bx + rng.uniform(-200, 200), by + rng.uniform(-200, 200))
    glow = ensure_glow_material()
    for ax, ay, rad, kind in ANCHORS:
        if kind == "rock" and ax > 1200 and abs(ay - 420) < 200:    # the blue crystal by the dock
            for _ in range(7):
                a = rng.uniform(0, TAU)
                r = rad + rng.uniform(50, 330)
                cx, cy = ax + math.cos(a) * r, ay + math.sin(a) * r
                entry = rng.choice(GLOW_PLANTS)
                for _ in range(rng.randint(2, 4)):
                    x, y, _ = gauss_around(cx, cy, 45)
                    plant(entry, x, y, material=glow.get_path_name().split(".")[0], max_dirt=0.3)


def island_edge():
    """Bushes along the rim, rocks sticking out of the lip, vines over the edge, roots out of the cliff."""
    vine_mat = ensure_vine_material().get_path_name().split(".")[0]
    dock = (1850.0, 90.0)
    n = len(EDGE)
    j = rng.randrange(n)
    for _ in range(n):
        j = (j + rng.randint(4, 11)) % n
        ex, ey = EDGE[j]
        nx, ny = EDGE_N[j]
        if math.hypot(ex - dock[0], ey - dock[1]) < 380:
            continue
        roll = rng.random()
        inside = ground(ex - nx * 45, ey - ny * 45)
        if inside is None:
            continue
        lip_z = inside[0]
        out_yaw = math.degrees(math.atan2(ny, nx))
        if roll < 0.32:      # vines hanging over the lip, in little curtains of 1-3 (flat meshes, thin along Y)
            for k in range(rng.randint(1, 3)):
                mesh, (s0, s1) = rng.choice(VINES)
                along = (k - 1) * 90.0
                vx, vy = ex + nx * 14 - ny * along, ey + ny * 14 + nx * along
                add(mesh, rng.uniform(s0, s1), vx, vy, lip_z + 12.0, yaw=out_yaw - 90.0,
                    pitch=rng.uniform(-4, 4), roll=rng.uniform(-8, 0), material=vine_mat, anchor="top")
        elif roll < 0.5:     # a rock half-buried in the lip, sticking out over the edge
            mesh, (s0, s1) = rng.choice(EDGE_ROCKS)
            add(mesh, rng.uniform(s0, s1), ex + nx * 25, ey + ny * 25, lip_z - 25.0, pitch=rng.uniform(-15, 15),
                roll=rng.uniform(-15, 15), anchor="center", material=CLIFF_MI)
        elif roll < 0.56:    # roots poking out of the cliff just under the lip, angled down (long along Y)
            mesh, (s0, s1) = rng.choice(ROOTS)
            add(mesh, rng.uniform(s0, s1) * 0.75, ex + nx * 10, ey + ny * 10, lip_z - rng.uniform(50, 110),
                yaw=out_yaw - 90.0, roll=rng.uniform(25, 50), pitch=rng.uniform(-15, 15), anchor="center")
        elif roll < 0.85:    # a small bush with grass at the rim
            bx, by = ex - nx * rng.uniform(40, 130), ey - ny * rng.uniform(40, 130)
            plant(rng.choice(BUSHES), bx, by, sink=12.0, tilt=4.0, min_up=0.75, scale_mul=0.8)
            for _ in range(5):
                x, y, _ = gauss_around(bx, by, 110)
                plant(rng.choice(GRASS_TALL), x, y, min_up=0.75)
        else:                # dense grass right up to the edge
            for _ in range(7):
                x, y, _ = gauss_around(ex - nx * 70, ey - ny * 70, 110)
                plant(rng.choice(GRASS_TALL + GRASS_SHORT), x, y, min_up=0.72)


# ---------------------------------------------------------------- main
def build():
    for a in actor_sub.get_all_level_actors():
        if a.get_actor_label() == ACTOR_LABEL:
            actor_sub.destroy_actor(a)
    if not any(a.get_actor_label() == "FloatingIsland_Terrain" for a in actor_sub.get_all_level_actors()):
        raise RuntimeError("FloatingIsland_Terrain not found: run build_floating_island.py first")
    gather_anchors()
    meadow()
    path_edges()
    tree_corner()
    bridge_side()
    island_edge()

    actor = actor_sub.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
    actor.set_actor_label(ACTOR_LABEL)
    actor.set_folder_path("IslandFoliage")   # not under FloatingIsland*: rebuilding the island must not delete it
    ss = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    root = ss.k2_gather_subobject_data_for_instance(actor)[0]
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    total = 0
    for (mesh_path, mat_path), xforms in sorted(instances.items(), key=lambda kv: (kv[0][0], kv[0][1] or "")):
        params = unreal.AddNewSubobjectParams(parent_handle=root,
                                              new_class=unreal.HierarchicalInstancedStaticMeshComponent,
                                              blueprint_context=None)
        handle, _ = ss.add_new_subobject(params)
        comp = lib.get_object(lib.get_data(handle))
        comp.set_static_mesh(unreal.load_asset(mesh_path))
        if mat_path:
            m = unreal.load_asset(mat_path)
            for i in range(comp.get_num_materials()):
                comp.set_material(i, m)
        comp.set_collision_profile_name("NoCollision")
        comp.set_editor_property("cast_shadow", mesh_path not in NO_SHADOW)
        comp.add_instances(xforms, False, True)
        total += len(xforms)
    log("%d instances, %d components" % (total, len(instances)))
    return total


build()
