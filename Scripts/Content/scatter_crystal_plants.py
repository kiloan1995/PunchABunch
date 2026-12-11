"""
Places the crimson trees and shrubs of the crystal castle island (artboard Artboard/styles_07.jpg) in the CURRENTLY
OPEN level (L_CrystalCastle), after build_crystal_island.py, build_crystal_gate.py and scatter_crystal_rocks.py.

In the artboard, crimson foliage crowds the island's rim: gnarled trees and shrub clusters on the left and right
sides, more trees among the rock pillars behind the pond, a bonsai-like tree leaning out over the edge, low shrubs
along the front lip, and small trees on the floating rocks nearby. The mood is pushed further towards menacing:
blood-crimson leaves without glow, near-black bark and black pine silhouettes. Only trees with complex branching:
  - trees: Asian_Village SM_tree_02 (gnarled trunk, crooked branches, clumped canopy), Orasot SM_Hero_Tree_1_with_Roots
    (branchy, exposed roots) and StylizedForest SM_Env_Tree_Large_Twisted_Pink (twisted trunk, the "bonsai", also
    used small as a low tree); dark pines: Asian_Village SM_tree_04; shrubs: Orasot SM_Bush_Red
  - clusters along the rim (CLUSTERS), each with trees and shrubs, kept off the pond, the spillway, the rocks and
    the gate. The front rim (camera side, +Y) only gets shrubs and low trees, so the view of the plateau stays open.
  - twisted trees on the rim, leaning out over the edge (LEANERS)
  - shrubs and small trees on some of the floating chunks (from scatter_crystal_rocks.py)

Colours: the packs' foliage is orange, yellow, green, pale pink or a pure red. All of it is retinted (child
material instances, set on the placed actors' slots):
  - Orasot leaves (M_Master_Leaf has BaseColor / GradientColor parameters): MI_CrystalLeaves_Tree and
    MI_CrystalLeaves_Bush; Orasot bark (no colour parameter, only brightness): MI_CrystalBark_Hero
  - Asian_Village foliage and bark (hue_color / hue_color_top / top_color): MI_CrystalFoliage_Gnarled,
    MI_CrystalFoliage_Pine, MI_CrystalBark
  - the twisted tree's leaf material is a plain texture with no colour parameter, so it is copied to M_CrystalLeaves
    with a Tint (and Desaturation) parameter added in front of the base colour; MI_CrystalLeaves_Twisted sets it.
The instances replace the leaf slots on the placed actors only; the packs' assets are untouched. The Orasot trees
are forced to LOD0: their last LOD is an impostor with the pack's colours baked in.

No collision (each pack mesh has one big primitive around the whole canopy). Run in the open editor (exec over MCP
or Tools > Execute Python Script). Re-running replaces what an earlier run made (outliner folder CrystalPlants)
and updates the materials in place.
"""
import math
import random

import unreal

HERE = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/"
island = {"unreal": unreal, "NO_BUILD": True, "__file__": HERE + "build_crystal_island.py"}
exec(compile(open(HERE + "build_crystal_island.py", encoding="utf-8").read(), HERE + "build_crystal_island.py", "exec"),
     island)

SEED = 53
FOLDER = "CrystalPlants"
MAT_DIR = "/Game/PAB/Materials/CrystalIsland"
TAU = 2.0 * math.pi

ORA = "/Game/Orasot_Bundle/Stylized_Landscape_5_Bioms/"
AV = "/Game/Asian_Village/meshes/trees/"
GNARLED = AV + "SM_tree_02"
HERO = ORA + "Biom_Desert/StaticMeshes/SM_Hero_Tree_1_with_Roots"
PINE = AV + "SM_tree_04"
BUSH = ORA + "Biom_Green/StaticMeshes/SM_Bush_Red"
TWISTED = "/Game/StylizedForest/Meshes/Env_Tree_Large_Twisted/SM_Env_Tree_Large_Twisted_Pink"
# (mesh, scale range): the trees of a cluster, picked at random
TREES = [(GNARLED, (0.45, 0.65)), (GNARLED, (0.45, 0.65)), (HERO, (0.65, 0.95)), (TWISTED, (0.5, 0.7))]
TREE_LOW = TWISTED                   # small: a low, crooked tree
PINES = (0.6, 0.9)

# ---------------------------------------------------------------- colours (linear)
LEAF_TREE_PARENT = ORA + "Biom_Desert/Material_Instances/MI_Leaves_A_light_orange"
BARK_HERO_PARENT = ORA + "Biom_Green/Material_Instances/MI_Tree_Bark"
AVM = "/Game/Asian_Village/materials/trees_materials/"
FOLIAGE_GNARLED_PARENT = AVM + "MI_foliage_02_Inst"
FOLIAGE_PINE_PARENT = AVM + "MI_foliage_04_Inst"
BARK_PARENT = AVM + "MI_bark_04_Inst"
MI_GNARLED = MAT_DIR + "/MI_CrystalFoliage_Gnarled"
MI_PINE = MAT_DIR + "/MI_CrystalFoliage_Pine"
MI_BARK = MAT_DIR + "/MI_CrystalBark"
MI_BARK_HERO = MAT_DIR + "/MI_CrystalBark_Hero"
LEAF_BUSH_PARENT = ORA + "Biom_Green/Material_Instances/MI_Leaf_Red"
LEAF_TWISTED_SRC = "/Game/StylizedForest/Materials/M_Pink_leaves_Mat"
MI_TREE = MAT_DIR + "/MI_CrystalLeaves_Tree"
MI_BUSH = MAT_DIR + "/MI_CrystalLeaves_Bush"
M_LEAVES = MAT_DIR + "/M_CrystalLeaves"
MI_TWISTED = MAT_DIR + "/MI_CrystalLeaves_Twisted"
# Menacing: blood crimson, near black in the shade, no glow
TREE_VECTORS = {"BaseColor": (0.05, 0.002, 0.008), "GradientColor": (0.3, 0.008, 0.035),
                "Texture Color": (0.02, 0.002, 0.005)}  # the pack's greenish texture colour pushes it to orange
BUSH_VECTORS = {"BaseColor": (0.12, 0.004, 0.018), "GradientColor": (0.3, 0.01, 0.04),
                "Texture Color": (0.02, 0.002, 0.005)}
LEAF_SCALARS = {"Emission": 0.0}
TWISTED_TINT = (0.5, 0.015, 0.05)    # times the desaturated pale-pink texture
TWISTED_BRIGHTNESS = 0.8
GNARLED_VECTORS = {"hue_color": (0.2, 0.006, 0.025), "hue_color_top": (0.45, 0.02, 0.05)}
GNARLED_SCALARS = {"hueShift": 0.0}
PINE_VECTORS = {"hue_color": (0.02, 0.004, 0.01), "hue_color_top": (0.05, 0.006, 0.015)}   # black silhouettes
BARK_VECTORS = {"hue_color": (0.16, 0.12, 0.15), "top_color": (0.015, 0.01, 0.015),
                "hue_color_moss": (0.1, 0.07, 0.09)}
BARK_HERO_SCALARS = {"Albedo Brightness": 0.3, "Detaturation": 0.6}

# ---------------------------------------------------------------- placement
# Rim clusters: (angle deg on the outline (0 = +X, screen right; 90 = +Y, the camera side), spread deg,
#                trees, low trees, dark pines, shrubs, inset range cm from the rim)
CLUSTERS = [
    (185.0, 22.0, 3, 1, 0, 9, (150.0, 650.0)),    # left side: the big crimson cluster
    (215.0, 10.0, 1, 1, 1, 4, (150.0, 500.0)),    # back left, among the pillars
    (262.0, 12.0, 1, 0, 1, 4, (200.0, 500.0)),    # back, between the pillars
    (335.0, 12.0, 2, 1, 1, 5, (150.0, 550.0)),    # back right, beside the tall pillar
    (5.0, 18.0, 2, 1, 0, 7, (150.0, 600.0)),      # right side
    (40.0, 12.0, 0, 1, 0, 5, (100.0, 400.0)),     # front right: low
    (140.0, 14.0, 0, 1, 0, 5, (100.0, 400.0)),    # front left: low
    (75.0, 8.0, 0, 0, 0, 3, (60.0, 220.0)),       # front lip, right of the waterfall
]
# Twisted trees leaning out over the edge: (angle deg, scale, inset cm)
LEANERS = [(160.0, 0.75, 120.0), (25.0, 0.6, 120.0), (300.0, 0.55, 150.0)]
FRONT_MAX_TREE_H = 700.0             # cm: trees on the camera side (y > FRONT_Y) stay lower than this
FRONT_Y = 300.0
LOW_SCALE = (0.3, 0.42)
BUSH_SCALE = (1.3, 2.4)
SINK = 25.0                          # cm trunks / shrubs sink into the ground (hides the pack's base cap)
POND_CLEAR = 1.15                    # in units of the pond radius
CREEK_CLEAR = 260.0                  # cm from the spillway's centre line
ROCK_CLEAR = 0.0                     # cm around a rock's footprint: foliage may hug the rocks, trunks stay out
ROCK_SHRINK = 0.75                   # rock bounds are axis-aligned around a rotated rock: the real footprint is smaller
FLOAT_PLANTED = 6                    # floating chunks that get a shrub or small tree
GATE_MARGIN = 150.0

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)


def log(msg):
    unreal.log_warning("[PAB crystal plants] " + str(msg))


def lc(rgb):
    return unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0)


# ---------------------------------------------------------------- materials
def child_instance(path, parent, vectors, scalars):
    if eal.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            path.rsplit("/", 1)[1], MAT_DIR, unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent if not isinstance(parent, str) else unreal.load_asset(parent))
    for k, v in vectors.items():
        mel.set_material_instance_vector_parameter_value(mi, k, lc(v))
    for k, v in scalars.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    eal.save_asset(path, only_if_is_dirty=False)
    return mi


def tintable_leaves():
    """M_CrystalLeaves: a copy of the twisted tree's leaf material with Tint and Desaturation in front of the
    base colour (opacity mask and wind are unchanged)."""
    if not eal.does_asset_exist(M_LEAVES):
        eal.duplicate_asset(LEAF_TWISTED_SRC, M_LEAVES)
    m = unreal.load_asset(M_LEAVES)
    if "Tint" in [str(n) for n in mel.get_vector_parameter_names(m)]:
        return m
    tex = mel.get_material_property_input_node(m, unreal.MaterialProperty.MP_BASE_COLOR)
    desat = mel.create_material_expression(m, unreal.MaterialExpressionDesaturation, -500, -300)
    frac = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, -200)
    frac.set_editor_property("parameter_name", "Desaturation")
    frac.set_editor_property("default_value", 1.0)
    tint = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, -150)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    bright = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -300, -100)
    bright.set_editor_property("parameter_name", "Brightness")
    bright.set_editor_property("default_value", 1.0)
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, -300)
    mul2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -150, -300)
    mel.connect_material_expressions(tex, "RGB", desat, "")
    mel.connect_material_expressions(frac, "", desat, "Fraction")
    mel.connect_material_expressions(desat, "", mul, "A")
    mel.connect_material_expressions(tint, "", mul, "B")
    mel.connect_material_expressions(mul, "", mul2, "A")
    mel.connect_material_expressions(bright, "", mul2, "B")
    mel.connect_material_property(mul2, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.recompile_material(m)
    eal.save_asset(M_LEAVES, only_if_is_dirty=False)
    return m


def build_materials():
    mats = {
        "tree": child_instance(MI_TREE, LEAF_TREE_PARENT, TREE_VECTORS, LEAF_SCALARS),
        "bush": child_instance(MI_BUSH, LEAF_BUSH_PARENT, BUSH_VECTORS, LEAF_SCALARS),
        "gnarled": child_instance(MI_GNARLED, FOLIAGE_GNARLED_PARENT, GNARLED_VECTORS, GNARLED_SCALARS),
        "pine": child_instance(MI_PINE, FOLIAGE_PINE_PARENT, PINE_VECTORS, {"hueShift": 0.0}),
        "bark": child_instance(MI_BARK, BARK_PARENT, BARK_VECTORS, {}),
        "bark_hero": child_instance(MI_BARK_HERO, BARK_HERO_PARENT, {}, BARK_HERO_SCALARS),
    }
    mats["twisted"] = child_instance(MI_TWISTED, tintable_leaves(), {"Tint": TWISTED_TINT},
                                     {"Brightness": TWISTED_BRIGHTNESS})
    return mats


# leaf slot -> material key, by the slot's current material
LEAF_SLOTS = {"MI_Leaves_A_light_orange": "tree", "MI_Leaf_Red": "bush", "M_Pink_leaves_Mat": "twisted",
              "MI_foliage_02_Inst": "gnarled", "MI_foliage_04_Inst": "pine", "MI_bark_04_Inst": "bark",
              "MI_Tree_Bark": "bark_hero"}


# ---------------------------------------------------------------- spawning
_mesh_cache = {}


def mesh(path):
    if path not in _mesh_cache:
        m = unreal.load_asset(path)
        b = m.get_bounding_box()
        _mesh_cache[path] = (m, b.min, b.max)
    return _mesh_cache[path]


def footprint_r(path, scale):
    _, mn, mx = mesh(path)
    return max(mx.x - mn.x, mx.y - mn.y) * 0.5 * scale


def height(path, scale):
    _, mn, mx = mesh(path)
    return (mx.z - mn.z) * scale


SPAWNED = []


def spawn(path, label, pos, yaw, scale, mats, sub, tilt=3.0):
    m, mn, mx = mesh(path)
    rot = unreal.Rotator(roll=rng.uniform(-tilt, tilt), pitch=rng.uniform(-tilt, tilt), yaw=yaw)
    a = actor_sub.spawn_actor_from_object(m, unreal.Vector(*pos), rot)
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale * rng.uniform(0.92, 1.08)))
    a.set_actor_label("CrystalPlants_" + label)
    a.set_folder_path(FOLDER + "/" + sub)
    c = a.static_mesh_component
    for i, sm in enumerate(m.static_materials):
        mi = sm.material_interface
        if mi and mi.get_name() in LEAF_SLOTS:
            c.set_material(i, mats[LEAF_SLOTS[mi.get_name()]])
        if mi and mi.get_name().startswith("MI_Impostor"):
            # the Orasot trees' last LOD is an impostor billboard with the pack's colours baked into its
            # texture (it cannot be retinted, and it showed placeholder text): stay on the real mesh
            c.set_editor_property("forced_lod_model", 1)
    c.set_editor_property("use_default_collision", False)
    c.set_collision_profile_name("NoCollision")
    SPAWNED.append(a)
    return a


# ---------------------------------------------------------------- the island's outline and obstacles
RIM = [island["edge_xy"](j) for j in range(island["NA"])]
RIM_ANG = [math.atan2(y, x) for x, y in RIM]


def angle_diff(a, b):
    return abs(math.atan2(math.sin(a - b), math.cos(a - b)))


def rim_at(ang):
    j = min(range(len(RIM)), key=lambda i: angle_diff(RIM_ANG[i], ang))
    x, y = RIM[j]
    r = math.hypot(x, y)
    return x, y, (x / r, y / r)


def obstacles():
    """Rock bounds (x0, y0, x1, y1) on the plateau, and the gate's 3D bounds."""
    rocks, gate = [], None
    for a in actor_sub.get_all_level_actors():
        fp = str(a.get_folder_path())
        o, e = a.get_actor_bounds(False)
        if fp == "CrystalGate":
            b = (o.x - e.x, o.y - e.y, o.z - e.z, o.x + e.x, o.y + e.y, o.z + e.z)
            gate = b if gate is None else tuple(min(gate[k], b[k]) if k < 3 else max(gate[k], b[k]) for k in range(6))
        elif fp in ("CrystalRocks/Rim", "CrystalIsland/Pillars", "CrystalIsland/Rocks", "CrystalIsland/ShoreRocks") \
                and o.z + e.z > 20.0:   # only rocks standing above the plateau (cliff-band tops stay below it)
            ex, ey = e.x * ROCK_SHRINK, e.y * ROCK_SHRINK
            rocks.append((o.x - ex, o.y - ey, o.x + ex, o.y + ey))
    return rocks, gate


class Spot:
    def __init__(self, rocks, gate):
        self.rocks = rocks
        self.gate = gate
        self.taken = []   # (x, y, r)

    def free(self, x, y, r, h, z, trunk_r):
        """Is a plant with canopy radius r, height h and trunk radius trunk_r at (x, y, z) clear of everything?"""
        if island["lake_dn"](x, y) < POND_CLEAR:
            return False
        c = island["creek_near"](x, y)
        if c is not None and c[0] < CREEK_CLEAR + trunk_r:
            return False
        for x0, y0, x1, y1 in self.rocks:
            if x0 - ROCK_CLEAR - trunk_r < x < x1 + ROCK_CLEAR + trunk_r and \
                    y0 - ROCK_CLEAR - trunk_r < y < y1 + ROCK_CLEAR + trunk_r:
                return False
        for tx, ty, tr in self.taken:
            if math.hypot(x - tx, y - ty) < (r + tr) * 0.6:
                return False
        g = self.gate
        if g and x + r > g[0] - GATE_MARGIN and x - r < g[3] + GATE_MARGIN and \
                y + r > g[1] - GATE_MARGIN and y - r < g[4] + GATE_MARGIN and z + h > g[2] - GATE_MARGIN:
            return False
        return True


def ground_z(x, y):
    h, _ = island["top_sample"](x, y, 0.95)
    return h


# ---------------------------------------------------------------- rim clusters
def place_clusters(spot, mats):
    n = 0
    for deg, spread, n_tree, n_low, n_pine, n_bush, inset in CLUSTERS:
        todo = [("tree",) + rng.choice(TREES) for _ in range(n_tree)] + [("low", TREE_LOW, LOW_SCALE)] * n_low + \
               [("pine", PINE, PINES)] * n_pine + [("bush", BUSH, BUSH_SCALE)] * n_bush
        for kind, path, scale_range in todo:
            for _ in range(90):
                ang = math.radians(deg + rng.uniform(-spread, spread))
                x, y, (ox, oy) = rim_at(ang)
                d = rng.uniform(*inset) * (0.6 if kind == "bush" else 1.0)
                px, py = x - ox * d, y - oy * d
                s = rng.uniform(*scale_range)
                if py > FRONT_Y and kind != "bush":
                    s = min(s, FRONT_MAX_TREE_H / height(path, 1.0))
                r = footprint_r(path, s)
                z = ground_z(px, py)
                if not spot.free(px, py, r, height(path, s), z, 50.0 if kind != "bush" else r * 0.3):
                    continue
                spawn(path, "%s_%02d" % (kind.capitalize(), n), (px, py, z - SINK), rng.uniform(0, 360), s, mats,
                      "Rim")
                spot.taken.append((px, py, r))
                n += 1
                break
    return n


def place_leaners(spot, mats):
    """Twisted trees at the rim, their canopy (mesh +X) turned outwards over the edge."""
    n = 0
    for deg, s, inset in LEANERS:
        for k in range(40):
            ang = math.radians(deg + rng.uniform(-1.0, 1.0) * k * 0.5)   # widening search around deg
            x, y, (ox, oy) = rim_at(ang)
            px, py = x - ox * inset, y - oy * inset
            z = ground_z(px, py)
            # the canopy reaches ~1000 cm along +X: check where it ends up
            cx, cy = px + ox * 500.0 * s, py + oy * 500.0 * s
            g = spot.gate
            over_gate = g and g[0] - GATE_MARGIN < cx < g[3] + GATE_MARGIN and g[1] - GATE_MARGIN < cy < g[4] + GATE_MARGIN
            if over_gate or not spot.free(px, py, 150.0, 0.0, z, 50.0):
                continue
            yaw = math.degrees(math.atan2(oy, ox)) + rng.uniform(-15, 15)
            spawn(TWISTED, "Leaner_%d" % n, (px, py, z - SINK), yaw, s, mats, "Leaners", tilt=2.0)
            spot.taken.append((px, py, 250.0 * s))
            n += 1
            break
    return n


# ---------------------------------------------------------------- floating chunks
def place_on_floating(mats, count):
    slabs = []
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()) == "CrystalRocks/Floating":
            label = a.get_actor_label()
            if "_Under" not in label and "_Bit" not in label:
                o, e = a.get_actor_bounds(False)
                slabs.append((min(e.x, e.y), o, e))
    slabs.sort(key=lambda t: -t[0])          # the biggest slabs first
    n = 0
    for _, o, e in slabs[:count]:
        top = o.z + e.z * 0.75               # the rock's moss top, a little below its bounds
        w = min(e.x, e.y) * 2.0
        if w > 380.0 and rng.random() < 0.6:
            s = (w * 0.55) / (footprint_r(TREE_LOW, 1.0) * 2.0)
            spawn(TREE_LOW, "Float_%d" % n, (o.x, o.y, top - SINK), rng.uniform(0, 360), s, mats, "Floating")
        else:
            for k in range(rng.choice((1, 2))):
                s = rng.uniform(*BUSH_SCALE) * min(1.0, w / 300.0)
                off = w * 0.2
                spawn(BUSH, "Float_%d_%d" % (n, k), (o.x + rng.uniform(-off, off), o.y + rng.uniform(-off, off),
                                                     top - SINK * 0.5), rng.uniform(0, 360), s, mats, "Floating")
        n += 1
    return n


# ---------------------------------------------------------------- main
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    SPAWNED[:] = []
    mats = build_materials()
    rocks, gate = obstacles()
    spot = Spot(rocks, gate)
    n_lean = place_leaners(spot, mats)
    n_rim = place_clusters(spot, mats)
    n_float = place_on_floating(mats, FLOAT_PLANTED)
    log("placed %d rim plants, %d leaning trees, %d planted floating chunks" % (n_rim, n_lean, n_float))
    return n_rim, n_lean, n_float


if not globals().get("NO_BUILD"):
    build()
