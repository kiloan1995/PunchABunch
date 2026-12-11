"""
Builds the crystal castle floating island (artboard Artboard/styles_07.jpg) in the CURRENTLY OPEN level
(L_CrystalCastle): a flat grassy plateau on a stepped, columnar grey-violet rock mass that tapers into a hanging
point, with a large shallow pond in the middle. The pond overflows towards the camera (south, +Y): a short spillway
runs to the island's front lip, where a waterfall drops down the cliff between two mossy boulders.
Terrain only: no buildings, trees or other props.

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file).
Re-running replaces what an earlier run made: actors in the outliner folder CrystalIsland are deleted, the mesh
assets are overwritten in place and the materials are rebuilt in place.

Gameplay camera looks north (-Y) from the south, so screen right = +X, screen left = -X.

Everything is made from Asian_Village assets:
  - SM_CrystalIsland_Terrain (/Game/PAB/Meshes/CrystalIsland): about 40 m (X) x 30 m (Y), walkable top at z ~ 0,
    centred on the origin. Slot 0 "Ground" (M_CrystalGround: grass, with rock (vertex colour R), smooth silt
    patches on the mud (G, paintable), pebbles (B) and bare earth (A); UV channel 1 holds wet darkening (U) and the
    mud of the pond and spillway bed (V)); slot 1 "Cliff" (M_CrystalCliff: the pack's cliff texture tinted grey-violet,
    moss on every upward-facing ledge, vertex colour R = darkening, G = wet, B = extra moss). Collision: complex as
    simple.
  - SM_CrystalIsland_Water: slots 0 pond and 1 spillway (M_CrystalPond: regular lit translucent water, no
    emissive), 2 the waterfall ribbon (M_CrystalWaterfall) and 3 its foam (M_CrystalWaterfallFoam).
    No collision, no shadow.
  - The pack's moss-topped cliff rocks (SM_cliff_01..03): rock bands along the cliff, pieces under the island,
    tall pillars rising over the back (north) rim, boulders at the waterfall's lip and small rocks on the pond shore.
"""
import math
import random

import unreal

SEED = 7
HALF_X = 2000.0          # cm, half length along X (40 m)
HALF_Y = 1500.0          # cm, half width along Y (30 m)
NA = 480                 # angular segments
NR = 100                 # top-surface rings
FOLDER = "CrystalIsland"
MESH_DIR = "/Game/PAB/Meshes/CrystalIsland"
MAT_DIR = "/Game/PAB/Materials/CrystalIsland"
TERRAIN_ASSET = MESH_DIR + "/SM_CrystalIsland_Terrain"
WATER_ASSET = MESH_DIR + "/SM_CrystalIsland_Water"
MAT_GROUND = MAT_DIR + "/M_CrystalGround"
MAT_CLIFF = MAT_DIR + "/M_CrystalCliff"
MAT_POND = MAT_DIR + "/M_CrystalPond"
MAT_FALL = MAT_DIR + "/M_CrystalWaterfall"
MAT_FALL_FOAM = MAT_DIR + "/M_CrystalWaterfallFoam"

AV = "/Game/Asian_Village/"
LT = AV + "textures/landscape_textures/"
T_GRASS = (LT + "grass/T_grass_BaseColor", LT + "grass/T_grass_Normal")
T_MOSS = (LT + "moss/T_moss_BaseColor", LT + "moss/T_moss_Normal")
T_DIRT = (LT + "ground/T_ground_BaseColor", LT + "ground/T_ground_Normal")
T_STONES = (LT + "stones/T_stones_BaseColor", LT + "stones/T_stones_Normal")
T_MUD = (LT + "soil/T_soil_BaseColor", LT + "soil/T_soil_Normal")       # the pond and spillway bed
T_SILT = (LT + "sand/T_sand_BaseColor", LT + "sand/T_sand_Normal")      # smooth rippled silt: variation on the mud
T_ROCK = (AV + "textures/cliff_textures/T_cliff_base_BaseColor", LT + "cliff/T_cliff_Normal")
T_WATER_N = AV + "textures/water_textures/T_noise_water_A_Normal"
T_STREAKS = AV + "textures/landscape_textures/T_landscape_01_Mask"  # grey noise, stretched along the fall
ROCK_MESH = AV + "meshes/cliff/SM_cliff_{:02d}"
ROCK_PARENT = AV + "materials/cliff_materials/MI_cliff_{:02d}_Inst"
MI_ROCK = MAT_DIR + "/MI_CrystalRock_{:02d}"
# The pack's rocks are pale grey with yellow-green moss; darkened and turned grey-violet like the cliff.
ROCK_VECTORS = {"hue_cliff": (0.3, 0.28, 0.32), "base_hue": (0.46, 0.44, 0.52), "color_top_moss": (0.2, 0.26, 0.06)}
ROCK_PARAMS = {"roughness_A": 0.85, "roughness_B": 1.0}
WATER_MATS = [("Pond", MAT_POND), ("Spillway", MAT_POND), ("Waterfall", MAT_FALL), ("Foam", MAT_FALL_FOAM)]

# The pack's water material is tuned for deep rivers (it fades over metres), so the ~40 cm pond has its own:
# regular lit translucent water, no emissive.
WATER_SHALLOW = (0.07, 0.13, 0.16)   # body colour of lit water: dark; its look comes from reflections and the bed
WATER_DEEP = (0.02, 0.05, 0.1)
SHORE_FADE = 6.0                     # cm of water depth over which the shore foam fades
SHORE_FOAM = 0.35                    # strength of the thin foam line at the shore
WATER_DEPTH_FADE = 40.0              # cm of depth from the shallow to the deep tint
WATER_OPACITY = (0.35, 0.8)          # shallow ... deep (looking straight down; Fresnel adds more at grazing angles)
WATER_ROUGHNESS = 0.06
WATER_NORMAL_STRENGTH = 0.5
WATER_IOR = 1.2                      # mild refraction of the pond bed
FALL_COLOUR = (0.45, 0.6, 0.78)     # light blue-lavender, as in the artboard

# Colours (linear multipliers on the pack's textures)
GRASS_TINT = (0.6, 0.78, 0.62)     # a darker, cooler mossy green, as in the artboard
MOSS_TINT = (0.75, 0.95, 0.7)
ROCK_TINT = (0.9, 0.84, 1.08)        # the pack's blue-grey cliff, nudged towards the artboard's violet
CLIFF_DARK = 0.35                    # cliff colour at full darkening (underside)
WET_DARK = 0.6                       # colour multiplier of wet ground / rock

# Pond and spillway (world cm; screen right = +X, the camera is at +Y)
POND_C = (0.0, 80.0)
POND_RX = 860.0
POND_RY = 560.0
POND_DEPTH = 38.0
WATER_Z = -14.0
CREEK_HW = 85.0                      # half width of the spillway bed
CREEK_DROP = 26.0                    # water surface drop from the pond to the island edge
CREEK_DEPTH = 24.0                   # water depth in the spillway
MOUTH_DEG = 100.0                    # where the spillway leaves the island: the front (+Y), a little left (-X)
LAKE_C, LAKE_R = POND_C, POND_RX     # names the arena setup scripts read

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)
TAU = 2.0 * math.pi


def log(msg):
    unreal.log_warning("[PAB crystal island] " + str(msg))


# ---------------------------------------------------------------- noise helpers
class Waves:
    """Sum of randomly oriented sine waves: smooth 2D noise, roughly in [-1, 1]."""

    def __init__(self, count, wavelength_min, wavelength_max, r=None):
        r = r or rng
        self.w = []
        for _ in range(count):
            ang = r.uniform(0, TAU)
            k = TAU / r.uniform(wavelength_min, wavelength_max)
            self.w.append((math.cos(ang) * k, math.sin(ang) * k, r.uniform(0, TAU)))
        self.norm = 1.0 / math.sqrt(count * 0.5)

    def __call__(self, x, y):
        return sum(math.sin(kx * x + ky * y + p) for kx, ky, p in self.w) * self.norm


def periodic(harmonics, r=None):
    r = r or rng
    terms = [(k, a, r.uniform(0, TAU)) for k, a in harmonics]
    return lambda th: sum(a * math.sin(k * th + p) for k, a, p in terms)


def smoothstep(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def lerp(a, b, t):
    return a + (b - a) * t


# ---------------------------------------------------------------- outline
# Plateau outline: an ellipse with a few big lobes, blocky broken-off chunks (flat-bottomed bites) and cracks
# between the rock columns.
outline_wobble = periodic([(2, 0.04), (3, 0.05), (5, 0.03), (7, 0.015), (13, 0.008), (23, 0.004)])

NOTCHES = [  # (angle deg, half-width left deg, half-width right deg, depth cm, sharpness: 1 = V crack, 4+ = blocky)
    (MOUTH_DEG, 5.0, 5.0, 150.0, 3.0),   # the notch the spillway has worn; the waterfall drops through it
    (35.0, 7.0, 5.0, 230.0, 6.0),
    (62.0, 1.5, 2.0, 300.0, 1.0),
    (140.0, 2.0, 1.6, 320.0, 1.0),
    (170.0, 6.0, 4.0, 190.0, 5.0),
    (215.0, 2.0, 1.2, 330.0, 1.0),
    (250.0, 8.0, 6.0, 260.0, 6.0),
    (292.0, 1.4, 2.2, 300.0, 1.0),
    (325.0, 5.0, 7.0, 200.0, 5.0),
    (8.0, 1.2, 1.6, 240.0, 1.0),
]
for _ in range(14):
    deg = rng.uniform(0, 360)
    if abs((deg - MOUTH_DEG + 180) % 360 - 180) < 14:
        continue
    NOTCHES.append((deg, rng.uniform(1.0, 4.0), rng.uniform(1.0, 4.0), rng.uniform(60.0, 170.0),
                    rng.choice([1.0, 1.0, 3.0, 6.0])))

THETA0 = -math.pi / 2     # the angle seam of the cliff UVs sits at the back (north, -Y), away from the camera
THETA = [THETA0 + TAU * j / NA for j in range(NA)]


def ellipse_r(th):
    c, s = math.cos(th), math.sin(th)
    return 1.0 / math.sqrt((c / HALF_X) ** 2 + (s / HALF_Y) ** 2)


def notch_cut(th):
    cut = 0.0
    for deg, hwl, hwr, depth, sharp in NOTCHES:
        d = (math.degrees(th) - deg + 180.0) % 360.0 - 180.0
        hw = hwl if d < 0 else hwr
        if abs(d) < hw:
            cut = max(cut, depth * (1.0 - (abs(d) / hw) ** sharp))
    return cut


R_BASE = [ellipse_r(t) * (1.0 + outline_wobble(t)) for t in THETA]
cut_jitter = periodic([(61, 0.10), (97, 0.08), (143, 0.06)])
CUT = [notch_cut(t) * (1.0 + cut_jitter(t)) for t in THETA]
R_EDGE = [R_BASE[j] - CUT[j] for j in range(NA)]
J_MOUTH = int(round(((math.radians(MOUTH_DEG) - THETA0) % TAU) / TAU * NA)) % NA

# ---------------------------------------------------------------- domain warp (as in build_floating_island.py)
warp_big_x, warp_big_y = Waves(8, 1800.0, 3400.0), Waves(8, 1800.0, 3400.0)
warp_small_x, warp_small_y = Waves(8, 420.0, 700.0), Waves(8, 420.0, 700.0)


def _raw_warp(x, y, z=0.0):
    fz = 1.0 + 0.0001 * -min(z, 0.0)
    wx = 120.0 * warp_big_x(x, y + z * 0.3) + 16.0 * warp_small_x(x, y)
    wy = 120.0 * warp_big_y(x + z * 0.3, y) + 16.0 * warp_small_y(x, y)
    return x + wx * fz, y + wy * fz


_edge = [_raw_warp(R_EDGE[j] * math.cos(THETA[j]), R_EDGE[j] * math.sin(THETA[j])) for j in range(NA)]
_x0, _x1 = min(p[0] for p in _edge), max(p[0] for p in _edge)
_y0, _y1 = min(p[1] for p in _edge), max(p[1] for p in _edge)
FIT = ((_x0 + _x1) * 0.5, (_y0 + _y1) * 0.5, 2 * HALF_X / (_x1 - _x0), 2 * HALF_Y / (_y1 - _y0))


def warp(x, y, z=0.0):
    wx, wy = _raw_warp(x, y, z)
    cx, cy, sx, sy = FIT
    return (wx - cx) * sx, (wy - cy) * sy


def edge_xy(j):
    return warp(R_EDGE[j] * math.cos(THETA[j]), R_EDGE[j] * math.sin(THETA[j]))


# ---------------------------------------------------------------- pond
pond_rng = random.Random(SEED + 500)
pond_shape = periodic([(2, 0.06), (3, 0.06), (5, 0.03)], pond_rng)


def lake_dn(x, y):
    """Distance from the pond centre relative to the (elliptical, wobbly) shoreline: 1 = shore."""
    dx, dy = (x - POND_C[0]) / POND_RX, (y - POND_C[1]) / POND_RY
    return math.hypot(dx, dy) / (1.0 + pond_shape(math.atan2(dy, dx)))


def pond_point(a, f):
    """Point at parameter angle a, f times the shoreline distance from the centre."""
    s = (1.0 + pond_shape(a)) * f
    return POND_C[0] + math.cos(a) * POND_RX * s, POND_C[1] + math.sin(a) * POND_RY * s


# ---------------------------------------------------------------- spillway path
def catmull(pts, step):
    out = []
    p = [pts[0]] + pts + [pts[-1]]
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = p[i - 1], p[i], p[i + 1], p[i + 2]
        n = max(2, int(math.hypot(p2[0] - p1[0], p2[1] - p1[1]) / step))
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * ((2 * p1[c]) + (-p0[c] + p2[c]) * t + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t2
                                    + (-p0[c] + 3 * p1[c] - 3 * p2[c] + p3[c]) * t3) for c in range(2)))
    out.append(pts[-1])
    return out


MOUTH = edge_xy(J_MOUTH)
_mr = math.hypot(*MOUTH)
OUT_DIR = (MOUTH[0] / _mr, MOUTH[1] / _mr)
_start = (POND_C[0] + 0.35 * (MOUTH[0] - POND_C[0]), POND_C[1] + 0.55 * POND_RY)
_mid = (lerp(_start[0], MOUTH[0], 0.5) + 110.0, lerp(_start[1], MOUTH[1], 0.5))
# Control points: from inside the pond, a gentle bend to the notch in the front lip, then past it (carving only).
_ctrl = [_start, _mid, (MOUTH[0] - OUT_DIR[0] * 160.0, MOUTH[1] - OUT_DIR[1] * 160.0), MOUTH,
         (MOUTH[0] + OUT_DIR[0] * 250.0, MOUTH[1] + OUT_DIR[1] * 250.0)]
CREEK_PTS = catmull(_ctrl, 30.0)
# arc length; s = 0 at the pond, 1 at the mouth (beyond the mouth s > 1)
_cum = [0.0]
for a, b in zip(CREEK_PTS, CREEK_PTS[1:]):
    _cum.append(_cum[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
I_MOUTH = min(range(len(CREEK_PTS)), key=lambda i: math.hypot(CREEK_PTS[i][0] - MOUTH[0], CREEK_PTS[i][1] - MOUTH[1]))
CREEK_LEN = _cum[I_MOUTH]
CREEK_S = [c / CREEK_LEN for c in _cum]

CELL = 200.0
_grid = {}
for i, (a, b) in enumerate(zip(CREEK_PTS, CREEK_PTS[1:])):
    for gx in range(int(math.floor((min(a[0], b[0]) - 300) / CELL)), int(math.floor((max(a[0], b[0]) + 300) / CELL)) + 1):
        for gy in range(int(math.floor((min(a[1], b[1]) - 300) / CELL)), int(math.floor((max(a[1], b[1]) + 300) / CELL)) + 1):
            _grid.setdefault((gx, gy), []).append(i)


def creek_near(x, y):
    """(distance to the spillway centreline, s at the nearest point) or None when farther than ~3 m."""
    segs = _grid.get((int(math.floor(x / CELL)), int(math.floor(y / CELL))))
    if not segs:
        return None
    best = None
    for i in segs:
        (ax, ay), (bx, by) = CREEK_PTS[i], CREEK_PTS[i + 1]
        dx, dy = bx - ax, by - ay
        ll = dx * dx + dy * dy or 1.0
        t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / ll))
        d = math.hypot(x - ax - dx * t, y - ay - dy * t)
        if best is None or d < best[0]:
            best = (d, lerp(CREEK_S[i], CREEK_S[i + 1], t))
    return best


creek_width_noise = periodic([(3, 0.10), (7, 0.06)], pond_rng)


def creek_hw(s):
    return CREEK_HW * (1.0 + creek_width_noise(s * TAU)) * (1.0 + 0.3 * (1.0 - smoothstep(0.0, 0.35, s))) \
        * (1.0 + 0.25 * smoothstep(0.8, 1.0, s))


def creek_water_z(s):
    s = max(0.0, min(1.0, s))
    return WATER_Z - 1.0 - CREEK_DROP * s ** 1.8


# ---------------------------------------------------------------- top surface
top_noise = Waves(10, 1000.0, 3200.0)
top_detail = Waves(8, 260.0, 620.0)
ripple = Waves(4, 70.0, 110.0)
paint_rng = random.Random(SEED + 1000)
rock_patch_noise = Waves(8, 500.0, 1400.0, paint_rng)
rock_detail_noise = Waves(6, 140.0, 320.0, paint_rng)
dirt_noise = Waves(8, 600.0, 1600.0, paint_rng)
dirt_detail = Waves(6, 120.0, 280.0, paint_rng)
shore_noise = Waves(8, 120.0, 420.0, random.Random(SEED + 3000))   # own seed: keeps the other noises unchanged
silt_noise = Waves(8, 250.0, 700.0, random.Random(SEED + 3001))
silt_detail = Waves(6, 60.0, 160.0, random.Random(SEED + 3002))
SHORE_PEBBLES = 0.03                 # how much the shore bands' edges wander (in units of the pond radius)
SHORE_EARTH = 0.85                   # bare earth between the pebbles and the grass
MUD_TINT = (0.5, 0.46, 0.42)         # dark, wet-looking mud
SILT_TINT = (0.6, 0.6, 0.58)         # the yellow sand turned into grey-beige silt
SILT_AMOUNT = 0.85                   # strongest silt patches (vertex colour G, also paintable by hand)
rim_noise = periodic([(5, 0.3), (11, 0.25), (23, 0.2), (41, 0.15)], paint_rng)

# Low mossy rock outcrops near the corners (centre, radius, height)
MOUNDS = [((-1450.0, -850.0), 380.0, 40.0), ((1420.0, -820.0), 330.0, 34.0), ((1560.0, 860.0), 260.0, 28.0),
          ((-1560.0, 720.0), 240.0, 26.0)]
mound_shape = periodic([(3, 0.15), (5, 0.1), (9, 0.06)], paint_rng)


def mound_amount(x, y):
    best = 0.0
    for (cx, cy), r, h in MOUNDS:
        dx, dy = x - cx, y - cy
        rr = r * (1.0 + mound_shape(math.atan2(dy, dx) + cx * 0.001))
        best = max(best, (1.0 - smoothstep(rr - 60.0, rr, math.hypot(dx, dy))) * h)
    return best


def top_sample(x, y, t):
    """(height, (rock, silt, pebbles, earth, wet, mud)) of the walkable top at a world point; t = 0 centre ... 1 lip.
    The first four go into the vertex colour (RGBA), wet and mud into UV channel 1."""
    h = 8.0 * top_noise(x, y) + 3.0 * top_detail(x, y) + 1.0 * ripple(x, y)
    mound = mound_amount(x, y)
    h += mound
    h -= 22.0 * smoothstep(0.93, 1.0, t) ** 1.5           # slightly rounded lip
    ang = math.atan2(y, x)
    rock = smoothstep(0.95 + 0.03 * rim_noise(ang), 0.97 + 0.03 * rim_noise(ang), t)
    rock = max(rock, smoothstep(1.2, 1.28, rock_patch_noise(x, y) + 0.25 * rock_detail_noise(x, y)))
    rock = max(rock, 0.85 * smoothstep(14.0, 30.0, mound))
    earth = 0.55 * smoothstep(1.0, 1.4, dirt_noise(x, y) + 0.3 * dirt_detail(x, y))
    wet = 0.0
    pebbles = 0.0
    mud = 0.0

    # pond: a shallow bowl, the banks sloping gently down to the water
    dn = lake_dn(x, y)
    if dn < 1.6:
        h = lerp(h, WATER_Z + 12.0, 1.0 - smoothstep(1.0, 1.5, dn))
        # waterline at dn 0.97; the bank shelves off quickly, so the foamy shallows stay a thin rim
        bowl = WATER_Z - POND_DEPTH * (1.0 - smoothstep(0.45, 0.97, dn)) ** 0.5 + 8.0 * smoothstep(0.97, 1.06, dn)
        h = min(h, bowl)
        wet = max(wet, 1.0 - smoothstep(0.98, 1.06, dn))
        wet = max(wet, 0.3 * (1.0 - smoothstep(1.05, 1.35, dn)))      # damp banks
        # shore: pebbles under the whole pond and a little way up the bank, then bare earth fading into the grass;
        # the band edges are broken up by noise so they don't read as perfect rings
        sn = SHORE_PEBBLES * shore_noise(x, y)
        mud = max(mud, 1.0 - smoothstep(0.88 + sn, 0.95 + sn, dn))      # mud on the bed
        # pebbles from the shallows a little way up the bank
        pebbles = max(pebbles, smoothstep(0.84 + sn, 0.92 + sn, dn) * (1.0 - smoothstep(1.03 + sn, 1.1 + sn, dn)))
        earth = max(earth * smoothstep(1.12, 1.3, dn),
                    SHORE_EARTH * (1.0 - smoothstep(1.12 + sn, 1.26 + 1.5 * sn, dn)))
        rock *= smoothstep(1.15, 1.5, dn)

    # spillway: a shallow channel from the pond to the lip, deeper towards the edge
    c = creek_near(x, y)
    if c is not None:
        d, s = c
        hw = creek_hw(s)
        bed = creek_water_z(s) - CREEK_DEPTH
        if s > 1.0:   # past the lip: keep falling
            bed -= (s - 1.0) * CREEK_LEN * 0.6
        rise = smoothstep(0.4 * hw, 1.7 * hw, d) * 70.0 + max(0.0, d - 1.7 * hw) * 0.7
        bed_h = bed - 5.0 * (1.0 - (d / hw) ** 2 if d < hw else 0.0)
        if bed_h + rise < h:
            h = bed_h + rise
        wet = max(wet, 1.0 - smoothstep(hw * 0.95, hw * 1.4, d))
        wet = max(wet, 0.35 * (1.0 - smoothstep(hw * 1.4, hw * 3.0, d)))
        sn = SHORE_PEBBLES * shore_noise(x, y) * 2.0
        outside = smoothstep(0.9, 1.0, dn)                               # 0 in the pond: there the pond's shore rules
        fast = smoothstep(0.55, 0.85, s)                                 # towards the lip the current washes the mud away
        mud = max(mud, (1.0 - smoothstep(hw * 0.5, hw * 0.75, d)) * (1.0 - fast))
        band = max(smoothstep(hw * 0.45, hw * 0.7, d), fast)             # pebbles on the banks, and the whole bed near the lip
        pebbles = max(pebbles * (1.0 - outside),
                      outside * band * (1.0 - smoothstep(hw * (1.2 + sn), hw * (1.45 + sn), d)))
        bank = 1.0 - smoothstep(hw * 1.4, hw * 2.4, d)
        rock = max(rock, bank * smoothstep(0.4, 0.8, s) * (1.0 - pebbles))
        earth = max(earth * smoothstep(hw * 1.4, hw * 2.0, d),
                    SHORE_EARTH * (1.0 - smoothstep(hw * (1.45 + sn), hw * (2.0 + sn), d)))
    silt = mud * SILT_AMOUNT * smoothstep(0.0, 0.6, silt_noise(x, y) + 0.35 * silt_detail(x, y))
    return h, (rock, silt, pebbles, earth, wet, mud)


def build_top():
    verts, uvs, tris, cols, uv1 = [], [], [], [], []
    wx, wy = warp(0.0, 0.0)
    h, c = top_sample(wx, wy, 0.0)
    verts.append((wx, wy, h))
    uvs.append((wx / 100.0, wy / 100.0))
    cols.append(c[:4])
    uv1.append(c[4:])
    for i in range(1, NR + 1):
        t = 1.0 - (1.0 - i / NR) ** 1.2
        for j in range(NA):
            r = t * R_EDGE[j]
            wx, wy = warp(r * math.cos(THETA[j]), r * math.sin(THETA[j]))
            h, c = top_sample(wx, wy, t)
            verts.append((wx, wy, h))
            uvs.append((wx / 100.0, wy / 100.0))
            cols.append(c[:4])
            uv1.append(c[4:])

    def vid(i, j):
        return 1 + (i - 1) * NA + (j % NA)

    for j in range(NA):
        tris.append((0, vid(1, j), vid(1, j + 1)))   # same winding as the rings
    for i in range(1, NR):
        for j in range(NA):
            a, b, c_, d = vid(i, j), vid(i, j + 1), vid(i + 1, j + 1), vid(i + 1, j)
            tris.append((a, c_, b))
            tris.append((a, d, c_))
    edge = [verts[vid(NR, j)] for j in range(NA)]
    return verts, uvs, tris, edge, cols, uv1


# ---------------------------------------------------------------- cliff
# Stepped columnar wall (mossy ledges), then the tapering rock mass underneath.
# (depth below the lip cm, radius scale, how much of the notch cut survives, noise amplitude cm)
PROFILE = [
    (0, 1.00, 1.00, 0), (25, 1.012, 1.00, 8), (260, 1.02, 1.00, 22), (300, 0.975, 1.0, 24),
    (330, 0.98, 1.0, 28), (640, 0.99, 0.95, 36), (680, 0.94, 0.9, 38), (720, 0.945, 0.88, 42),
    (1050, 0.93, 0.82, 50), (1100, 0.88, 0.78, 52), (1150, 0.885, 0.75, 56), (1450, 0.82, 0.66, 62),
    (1750, 0.73, 0.55, 66), (2050, 0.62, 0.44, 64), (2350, 0.50, 0.32, 60), (2650, 0.38, 0.2, 52),
    (2950, 0.26, 0.1, 42), (3200, 0.15, 0.04, 30), (3400, 0.06, 0.0, 14),
]
TIP_DEPTH = 3520.0
lobes = periodic([(2, 0.2), (3, 0.18), (5, 0.08), (7, 0.04)])
wall_noise = Waves(12, 300.0, 1100.0)
column_noise = Waves(10, 110.0, 320.0)          # nearly vertical columns, like the artboard's basalt-like cliffs
strata_noise = Waves(6, 60.0, 160.0)


def wall_ring_offset(depth):
    f = depth / TIP_DEPTH
    return (-150.0 * f * f, -160.0 * f * f)


def wall_point(j, level):
    depth, scale, keep, amp = level
    th = THETA[j]
    f = depth / TIP_DEPTH
    lobe = max(-0.6, lobes(th) * smoothstep(0.25, 0.7, f))
    r = (R_BASE[j] - CUT[j] * keep) * scale * (1.0 + lobe)
    n = 0.45 * wall_noise(th * 1800.0, depth * 0.3) + 0.6 * column_noise(th * 2200.0, depth * 0.04) \
        + 0.25 * strata_noise(depth * 3.0, th * 40.0)
    r += amp * n
    ox, oy = wall_ring_offset(depth)
    return warp(r * math.cos(th) + ox, r * math.sin(th) + oy, -depth)


cliff_dark_noise = Waves(8, 400.0, 1400.0, paint_rng)


def mouth_falloff(j, width_deg):
    d = abs(((j - J_MOUTH + NA / 2) % NA) - NA / 2) * 360.0 / NA
    return 1.0 - smoothstep(width_deg * 0.5, width_deg, d)


def cliff_colour(j, depth):
    f = depth / TIP_DEPTH
    th = THETA[j]
    dark = 0.1 + 0.3 * smoothstep(-0.2, 0.7, cliff_dark_noise(th * 1500.0, depth)) + 0.5 * smoothstep(0.3, 0.95, f)
    dark = min(0.9, dark + 0.35 * min(1.0, CUT[j] / 350.0) * smoothstep(0.0, 300.0, depth))
    wet = mouth_falloff(j, 6.0) * (1.0 - smoothstep(700.0, 2800.0, depth))
    moss = (1.0 - smoothstep(15.0, 90.0, depth)) * 0.9  # grass and moss hanging over the lip
    for d0 in (300.0, 680.0, 1100.0):                     # moss on the ledges
        moss = max(moss, 0.6 * (1.0 - smoothstep(0.0, 45.0, abs(depth - d0 + 15.0))))
    return (dark, wet, moss * (1.0 - 0.6 * wet))


def build_wall(edge):
    verts, uvs, tris, cols = [], [], [], []
    perim = sum(R_BASE) / NA * TAU
    rows = []
    for li, level in enumerate(PROFILE):
        row = []
        for jj in range(NA + 1):           # one extra column closes the ring with continuous UVs
            j = jj % NA
            if li == 0:
                x, y, z = edge[j]
            else:
                x, y = wall_point(j, level)
                z = min(edge[j][2], 0.0) - level[0] + 18.0 * wall_noise(x * 0.7, y * 0.7)
            row.append(len(verts))
            verts.append((x, y, z))
            uvs.append((jj / NA * perim / 100.0, -z / 100.0))
            cols.append(cliff_colour(j, level[0]))
        rows.append(row)
    ox, oy = warp(*wall_ring_offset(TIP_DEPTH), -TIP_DEPTH)
    tip = len(verts)
    verts.append((ox, oy, -TIP_DEPTH))
    uvs.append((0.0, TIP_DEPTH / 100.0))
    cols.append((0.9, 0.0, 0.0))
    for k in range(len(rows) - 1):
        up, lo = rows[k], rows[k + 1]
        for j in range(NA):
            a, b, c, d = up[j], up[j + 1], lo[j + 1], lo[j]
            tris.append((a, c, b))
            tris.append((a, d, c))
    last = rows[-1]
    for j in range(NA):
        tris.append((last[j], tip, last[j + 1]))
    return verts, uvs, tris, cols


def level_at(depth):
    for a, b in zip(PROFILE, PROFILE[1:]):
        if a[0] <= depth <= b[0]:
            t = (depth - a[0]) / (b[0] - a[0])
            return tuple(a[k] + (b[k] - a[k]) * t for k in range(4))
    return PROFILE[-1]


# ---------------------------------------------------------------- water
def build_water(edge):
    """Returns {material index: (verts, uvs, tris[, cols])}: 0 pond, 1 spillway, 2 waterfall, 3 its foam."""
    out = {}

    # pond: a disc at the water level, reaching under the banks
    v, uv, tr = [(POND_C[0], POND_C[1], WATER_Z)], [(POND_C[0] / 400.0, POND_C[1] / 400.0)], []
    n, rings = 128, 8
    for ri in range(1, rings + 1):
        for k in range(n):
            x, y = pond_point(TAU * k / n, 1.15 * ri / rings)
            v.append((x, y, WATER_Z))
            uv.append((x / 400.0, y / 400.0))

    def lv(ri, k):
        return 1 + (ri - 1) * n + k % n

    for k in range(n):
        tr.append((0, lv(1, k), lv(1, k + 1)))
    for ri in range(1, rings):
        for k in range(n):
            a_, b_, c_, d_ = lv(ri, k), lv(ri, k + 1), lv(ri + 1, k + 1), lv(ri + 1, k)
            tr.append((a_, c_, b_))
            tr.append((a_, d_, c_))
    out[0] = (v, uv, tr)

    # spillway: a ribbon from inside the pond to the lip
    v, uv, tr = [], [], []
    cols_across = 4
    i0 = next(i for i, p in enumerate(CREEK_PTS) if lake_dn(*p) > 0.92)
    length = 0.0
    rows = 0
    for i in range(i0, I_MOUTH + 1):
        x, y = CREEK_PTS[i]
        a, b = CREEK_PTS[max(0, i - 1)], CREEK_PTS[min(len(CREEK_PTS) - 1, i + 1)]
        fx, fy = b[0] - a[0], b[1] - a[1]
        fl = math.hypot(fx, fy) or 1.0
        sx, sy = -fy / fl, fx / fl            # left of the flow
        s = CREEK_S[i]
        hw = creek_hw(s) * 1.1
        z = creek_water_z(s) if lake_dn(x, y) > 1.05 else WATER_Z - 0.5
        if i > i0:
            length += math.hypot(x - CREEK_PTS[i - 1][0], y - CREEK_PTS[i - 1][1])
        for k in range(cols_across):
            u = k / (cols_across - 1)
            o = (u - 0.5) * 2.0 * hw
            v.append((x + sx * o, y + sy * o, z))
            uv.append(((x + sx * o) / 400.0, (y + sy * o) / 400.0))
        rows += 1
    for r in range(rows - 1):
        for k in range(cols_across - 1):
            a, b = r * cols_across + k, r * cols_across + k + 1
            c, d = (r + 1) * cols_across + k + 1, (r + 1) * cols_across + k
            tr.append((a, c, b))
            tr.append((a, d, c))
    out[1] = (v, uv, tr)

    # waterfall: leaves the lip with the spillway's speed and falls; never closer to the cliff than CLEAR cm
    mx, my = CREEK_PTS[I_MOUTH]
    a = CREEK_PTS[I_MOUTH - 3]
    fx, fy = mx - a[0], my - a[1]
    fl = math.hypot(fx, fy)
    dx, dy = fx / fl, fy / fl                 # outward (flow) direction
    sx, sy = -dy, dx
    z0 = creek_water_z(1.0)
    hw0 = creek_hw(1.0) * 1.05
    speed, g, CLEAR, CASCADE_END = 180.0, 980.0, 30.0, 1200.0
    fall_len = TIP_DEPTH + 900.0

    col_w = math.hypot(*MOUTH) * TAU / NA      # cm between cliff columns at the mouth

    def wall_clear(depth, hw):
        """How far out (along the flow direction, from the mouth) the cliff behind the water reaches at this
        depth (only the columns the water covers, so the notch sides don't push it out)."""
        best = -1e9
        lvl = level_at(min(depth, PROFILE[-1][0]))
        n_ = max(1, int(hw * 0.6 / col_w))
        for dj in range(-n_, n_ + 1):
            j = (J_MOUTH + dj) % NA
            wx, wy = wall_point(j, lvl)
            best = max(best, (wx - mx) * dx + (wy - my) * dy)
        return best

    lip_depth = z0 - min(edge[J_MOUTH][2], 0.0)
    wall_cache = {}

    def wall_out(depth, hw):
        key = (int(depth / 10.0), int(hw / 10.0))
        if key not in wall_cache:
            wall_cache[key] = wall_clear(depth + lip_depth, hw) + CLEAR
        return wall_cache[key]

    def fall_rows(offset_out, width_scale, max_depth):
        """Arcs over the lip, then cascades down the stepped wall (pushed out by every ledge, bending back
        towards the wall below it), and falls free below CASCADE_END where the rock mass tapers away."""
        pts = []
        depth, o = 0.0, 0.0
        while depth <= max_depth:
            hw = min(360.0, hw0 + depth * 0.06) * width_scale
            if depth < 60.0:
                o = speed * math.sqrt(2.0 * depth / g)
            elif depth < CASCADE_END:
                o = max(wall_out(depth, hw), o - 0.3 * step)
            else:
                o = max(wall_out(depth, hw), o + 0.05 * step)
            pts.append((o + offset_out, z0 - depth, hw))
            step = 12.0 if depth < 60.0 else (35.0 if depth < CASCADE_END else 90.0)
            depth += step
        return pts

    def ribbon(pts, cols_n, bulge, v_scale, fade_from):
        """UV u runs across the fall (0..1), v down it; vertex alpha fades out over the last part."""
        v_, uv_, tr_, col = [], [], [], []
        total = sum(math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(pts, pts[1:]))
        length_ = 0.0
        prev = None
        for (o, z, hw) in pts:
            if prev is not None:
                length_ += math.hypot(o - prev[0], z - prev[1])
            prev = (o, z)
            for k in range(cols_n):
                u = k / (cols_n - 1)
                across = (u - 0.5) * 2.0 * hw
                b = bulge * (1.0 - (2.0 * u - 1.0) ** 2) * min(1.0, (z0 - z) / 150.0)
                v_.append((mx + dx * (o + b) + sx * across, my + dy * (o + b) + sy * across, z))
                uv_.append((u, length_ / v_scale))
                col.append((1.0, 1.0, 1.0, 1.0 - smoothstep(fade_from, 1.0, length_ / total)))
        for r in range(len(pts) - 1):
            for k in range(cols_n - 1):
                a_, b_ = r * cols_n + k, r * cols_n + k + 1
                c_, d_ = (r + 1) * cols_n + k + 1, (r + 1) * cols_n + k
                tr_.append((a_, c_, b_))
                tr_.append((a_, d_, c_))
        return v_, uv_, tr_, col

    out[2] = ribbon(fall_rows(0.0, 1.0, fall_len), 7, 22.0, 500.0, 0.55)
    out[3] = ribbon(fall_rows(10.0, 0.8, fall_len * 0.5), 5, 26.0, 300.0, 0.4)
    return out


# ---------------------------------------------------------------- materials
def _expr(mat, cls, x, y, **props):
    e = mel.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def _const3(mat, rgb, x, y):
    return _expr(mat, unreal.MaterialExpressionConstant3Vector, x, y, constant=unreal.LinearColor(*rgb, 1.0))


def _wire(src, src_out, dst, dst_in):
    mel.connect_material_expressions(src, src_out, dst, dst_in)


def _tex(mat, path, tiling, x, y, normal=False):
    tc = _expr(mat, unreal.MaterialExpressionTextureCoordinate, x - 250, y, u_tiling=tiling, v_tiling=tiling)
    ts = _expr(mat, unreal.MaterialExpressionTextureSample, x, y, texture=unreal.load_asset(path))
    if normal:
        ts.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    _wire(tc, "", ts, "UVs")
    return ts


def _lerp(mat, a, a_out, b, b_out, alpha, alpha_out, x, y):
    l = _expr(mat, unreal.MaterialExpressionLinearInterpolate, x, y)
    _wire(a, a_out, l, "A")
    _wire(b, b_out, l, "B")
    _wire(alpha, alpha_out, l, "Alpha")
    return l


def _mul(mat, a, a_out, b, b_out, x, y):
    m = _expr(mat, unreal.MaterialExpressionMultiply, x, y)
    _wire(a, a_out, m, "A")
    _wire(b, b_out, m, "B")
    return m


def _fresh_material(path):
    """The material at path, emptied (rebuilt in place, so meshes using it keep their reference)."""
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        mel.delete_all_material_expressions(mat)
        return mat
    d, n = path.rsplit("/", 1)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(n, d, unreal.Material, unreal.MaterialFactoryNew())


def build_ground_material():
    """Grass, with bare earth (vertex A), rock (R), mud on the water bed (UV1.y), smooth silt patches on the mud
    (vertex G, paintable), pebbles (B) and wet darkening (UV1.x). UV0 is world / 100 cm."""
    mat = _fresh_material(MAT_GROUND)
    MP = unreal.MaterialProperty
    vc = _expr(mat, unreal.MaterialExpressionVertexColor, -900, 700)
    uv1 = _expr(mat, unreal.MaterialExpressionTextureCoordinate, -1100, 800, coordinate_index=1)
    wet_w = _expr(mat, unreal.MaterialExpressionComponentMask, -950, 760, r=True, g=False, b=False, a=False)
    _wire(uv1, "", wet_w, "")
    mud_w = _expr(mat, unreal.MaterialExpressionComponentMask, -950, 840, r=False, g=True, b=False, a=False)
    _wire(uv1, "", mud_w, "")
    grass = _mul(mat, _tex(mat, T_GRASS[0], 0.25, -900, -700), "RGB", _const3(mat, GRASS_TINT, -900, -550), "", -600, -700)
    earth = _tex(mat, T_DIRT[0], 0.3, -900, -400)
    rock = _mul(mat, _tex(mat, T_ROCK[0], 0.2, -900, -100), "RGB", _const3(mat, ROCK_TINT, -900, 50), "", -600, -100)
    mud = _mul(mat, _tex(mat, T_MUD[0], 0.3, -900, 100), "RGB", _const3(mat, MUD_TINT, -900, 180), "", -600, 100)
    silt = _mul(mat, _tex(mat, T_SILT[0], 0.35, -900, 260), "RGB", _const3(mat, SILT_TINT, -900, 340), "", -600, 260)
    peb = _tex(mat, T_STONES[0], 0.5, -900, 420)
    c0 = _lerp(mat, grass, "", earth, "RGB", vc, "A", -400, -550)
    c1 = _lerp(mat, c0, "", rock, "", vc, "R", -300, -350)
    c2 = _lerp(mat, c1, "", mud, "", mud_w, "", -250, -250)
    c3 = _lerp(mat, c2, "", silt, "", vc, "G", -220, -180)
    c4 = _lerp(mat, c3, "", peb, "RGB", vc, "B", -200, -100)
    wet = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 600, const_a=1.0, const_b=WET_DARK)
    _wire(wet_w, "", wet, "Alpha")
    mel.connect_material_property(_mul(mat, c4, "", wet, "", -50, -150), "", MP.MP_BASE_COLOR)
    n0 = _lerp(mat, _tex(mat, T_GRASS[1], 0.25, -900, 900, True), "RGB", _tex(mat, T_DIRT[1], 0.3, -900, 1100, True), "RGB",
               vc, "A", -400, 950)
    n1 = _lerp(mat, n0, "", _tex(mat, T_ROCK[1], 0.2, -900, 1300, True), "RGB", vc, "R", -300, 1000)
    n2 = _lerp(mat, n1, "", _tex(mat, T_MUD[1], 0.3, -900, 1500, True), "RGB", mud_w, "", -280, 1050)
    n3 = _lerp(mat, n2, "", _tex(mat, T_SILT[1], 0.35, -900, 1700, True), "RGB", vc, "G", -240, 1100)
    n4 = _lerp(mat, n3, "", _tex(mat, T_STONES[1], 0.5, -900, 1900, True), "RGB", vc, "B", -200, 1150)
    mel.connect_material_property(n4, "", MP.MP_NORMAL)
    rough = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -250, 700, const_a=0.95, const_b=0.4)
    _wire(wet_w, "", rough, "Alpha")
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(MAT_GROUND, only_if_is_dirty=False)
    return mat


def build_cliff_material():
    """Grey-violet rock (UV0: u = around the island, v = depth, both in m) with moss on every upward-facing surface
    (world normal Z) and where vertex B asks for it; darkening (vertex R) and wet (G)."""
    mat = _fresh_material(MAT_CLIFF)
    MP = unreal.MaterialProperty
    vc = _expr(mat, unreal.MaterialExpressionVertexColor, -1100, 700)
    rock = _mul(mat, _tex(mat, T_ROCK[0], 1.0 / 6.0, -900, -300), "RGB", _const3(mat, ROCK_TINT, -900, -150), "", -600, -300)
    moss = _mul(mat, _tex(mat, T_MOSS[0], 0.3, -900, 0), "RGB", _const3(mat, MOSS_TINT, -900, 150), "", -600, 0)
    nws = _expr(mat, unreal.MaterialExpressionVertexNormalWS, -1100, 400)
    nz = _expr(mat, unreal.MaterialExpressionComponentMask, -950, 400, r=False, g=False, b=True, a=False)
    _wire(nws, "", nz, "")
    nz2 = _expr(mat, unreal.MaterialExpressionSubtract, -800, 400, const_b=0.55)
    _wire(nz, "", nz2, "A")
    nz3 = _expr(mat, unreal.MaterialExpressionMultiply, -650, 400, const_b=4.0)
    _wire(nz2, "", nz3, "A")
    up = _expr(mat, unreal.MaterialExpressionSaturate, -500, 400)
    _wire(nz3, "", up, "")
    moss_a = _expr(mat, unreal.MaterialExpressionMax, -350, 450)
    _wire(up, "", moss_a, "A")
    _wire(vc, "B", moss_a, "B")
    c1 = _lerp(mat, rock, "", moss, "", moss_a, "", -300, -200)
    dark = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 550, const_a=1.0, const_b=CLIFF_DARK)
    _wire(vc, "R", dark, "Alpha")
    wet = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 650, const_a=1.0, const_b=WET_DARK)
    _wire(vc, "G", wet, "Alpha")
    c2 = _mul(mat, c1, "", dark, "", -200, -100)
    mel.connect_material_property(_mul(mat, c2, "", wet, "", -50, -100), "", MP.MP_BASE_COLOR)
    n = _lerp(mat, _tex(mat, T_ROCK[1], 1.0 / 6.0, -900, 900, True), "RGB", _tex(mat, T_MOSS[1], 0.3, -900, 1100, True), "RGB",
              moss_a, "", -300, 950)
    mel.connect_material_property(n, "", MP.MP_NORMAL)
    rough = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -250, 750, const_a=0.92, const_b=0.35)
    _wire(vc, "G", rough, "Alpha")
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(MAT_CLIFF, only_if_is_dirty=False)
    return mat


def _panned_tex(mat, path, u_tile, v_tile, speed_u, speed_v, x, y, normal=False):
    tc = _expr(mat, unreal.MaterialExpressionTextureCoordinate, x - 450, y, u_tiling=u_tile, v_tiling=v_tile)
    pan = _expr(mat, unreal.MaterialExpressionPanner, x - 250, y, speed_x=speed_u, speed_y=speed_v)
    _wire(tc, "", pan, "Coordinate")
    ts = _expr(mat, unreal.MaterialExpressionTextureSample, x, y, texture=unreal.load_asset(path))
    if normal:
        ts.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    _wire(pan, "", ts, "UVs")
    return ts


def _translucent(mat, two_sided):
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    mat.set_editor_property("two_sided", two_sided)


def build_water_material():
    """Regular lit water for the pond and the spillway (no emissive): translucent with per-pixel forward shading, so
    the moon and sky light it and reflect off it like any surface. Colour and opacity come from the water depth under
    each pixel (depth fade): clear and light at the shore, a darker tint where it is deeper. Fresnel makes it less
    see-through at grazing angles, panned normals ripple it, a thin foam line marks the shore, and the bed is
    refracted slightly."""
    mat = _fresh_material(MAT_POND)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    mat.set_editor_property("two_sided", False)
    try:
        mat.set_editor_property("refraction_method", unreal.RefractionMode.RM_INDEX_OF_REFRACTION)
    except Exception:
        pass
    MP = unreal.MaterialProperty
    n1 = _panned_tex(mat, T_WATER_N, 1.0, 1.0, 0.0, -0.09, -700, 600, True)
    n2 = _panned_tex(mat, T_WATER_N, 1.7, 1.7, 0.03, -0.16, -700, 800, True)
    nb = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 700, const_alpha=0.5)
    _wire(n1, "RGB", nb, "A")
    _wire(n2, "RGB", nb, "B")
    nf = _lerp(mat, _const3(mat, (0.0, 0.0, 1.0), -400, 550), "", nb, "", _expr(mat, unreal.MaterialExpressionConstant, -400, 850, r=WATER_NORMAL_STRENGTH), "", -200, 650)
    mel.connect_material_property(nf, "", MP.MP_NORMAL)

    shore = _expr(mat, unreal.MaterialExpressionDepthFade, -900, 0, fade_distance_default=SHORE_FADE)
    deep = _expr(mat, unreal.MaterialExpressionDepthFade, -900, 150, fade_distance_default=WATER_DEPTH_FADE)
    foam = _expr(mat, unreal.MaterialExpressionOneMinus, -700, 0)
    _wire(shore, "", foam, "")
    foam_a = _mul(mat, foam, "", _expr(mat, unreal.MaterialExpressionConstant, -700, 80, r=SHORE_FOAM), "", -500, 50)
    col = _lerp(mat, _const3(mat, WATER_SHALLOW, -700, 200), "", _const3(mat, WATER_DEEP, -700, 300), "", deep, "", -500, 200)
    col2 = _lerp(mat, col, "", _const3(mat, (0.8, 0.82, 0.85), -500, 320), "", foam_a, "", -300, 150)
    mel.connect_material_property(col2, "", MP.MP_BASE_COLOR)

    fres = _expr(mat, unreal.MaterialExpressionFresnel, -700, 450, exponent=4.0, base_reflect_fraction=0.05)
    op = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -500, 400, const_a=WATER_OPACITY[0], const_b=WATER_OPACITY[1])
    _wire(deep, "", op, "Alpha")
    op_f = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -350, 450, const_b=0.95)
    _wire(op, "", op_f, "A")
    _wire(fres, "", op_f, "Alpha")
    op2 = _expr(mat, unreal.MaterialExpressionMax, -200, 400)
    _wire(op_f, "", op2, "A")
    _wire(foam_a, "", op2, "B")
    mel.connect_material_property(op2, "", MP.MP_OPACITY)
    rough = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -150, 500, const_a=WATER_ROUGHNESS, const_b=0.6)
    _wire(foam_a, "", rough, "Alpha")
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.connect_material_property(_expr(mat, unreal.MaterialExpressionConstant, -150, 600, r=0.5), "", MP.MP_SPECULAR)
    ior = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -150, 700, const_a=1.0, const_b=WATER_IOR)
    _wire(deep, "", ior, "Alpha")
    mel.connect_material_property(ior, "", MP.MP_REFRACTION)
    mel.recompile_material(mat)
    eal.save_asset(MAT_POND, only_if_is_dirty=False)


def build_fall_material(path, colour, streak_speed, density, glow):
    """Falling water: two streak layers panned down the ribbon (UV v runs down the fall), soft at the ribbon's
    sides (sin(pi u)) and faded by vertex alpha at its end. Two-sided translucent.
    (Same as build_desert_island.py, with an Asian_Village noise mask as the streak texture.)"""
    mat = _fresh_material(path)
    _translucent(mat, True)
    MP = unreal.MaterialProperty
    s1 = _panned_tex(mat, T_STREAKS, 1.0, 0.12, 0.0, -streak_speed * 0.25, -700, 0)
    s2 = _panned_tex(mat, T_STREAKS, 1.6, 0.2, 0.0, -streak_speed * 0.36, -700, 200)
    streaks = _mul(mat, s1, "R", s2, "R", -400, 100)
    streaks2 = _mul(mat, streaks, "", _expr(mat, unreal.MaterialExpressionConstant, -400, 250, r=2.2), "", -250, 100)
    tc = _expr(mat, unreal.MaterialExpressionTextureCoordinate, -900, 450)
    um = _expr(mat, unreal.MaterialExpressionComponentMask, -750, 450, r=True, g=False, b=False, a=False)
    _wire(tc, "", um, "")
    sine = _expr(mat, unreal.MaterialExpressionSine, -600, 450, period=2.0)
    _wire(um, "", sine, "")
    edge = _expr(mat, unreal.MaterialExpressionPower, -450, 450, const_exponent=0.6)
    _wire(sine, "", edge, "Base")
    vc = _expr(mat, unreal.MaterialExpressionVertexColor, -600, 600)
    body = _expr(mat, unreal.MaterialExpressionAdd, -100, 100, const_b=density)
    _wire(streaks2, "", body, "A")
    op = _mul(mat, body, "", edge, "", 50, 300)
    op2 = _mul(mat, op, "", vc, "A", 200, 350)
    op3 = _expr(mat, unreal.MaterialExpressionSaturate, 350, 350)
    _wire(op2, "", op3, "")
    mel.connect_material_property(op3, "", MP.MP_OPACITY)
    sub = _expr(mat, unreal.MaterialExpressionSubtract, -250, -100, const_b=0.35)
    _wire(streaks2, "", sub, "A")
    whiten = _expr(mat, unreal.MaterialExpressionSaturate, -100, -100)
    _wire(sub, "", whiten, "")
    col = _lerp(mat, _const3(mat, colour, -250, -250), "", _const3(mat, (1.0, 1.0, 1.0), -250, -180), "", whiten, "", 50, -150)
    mel.connect_material_property(col, "", MP.MP_BASE_COLOR)
    mel.connect_material_property(_mul(mat, col, "", _expr(mat, unreal.MaterialExpressionConstant, 50, 0, r=glow), "", 250, -100),
                                  "", MP.MP_EMISSIVE_COLOR)
    mel.connect_material_property(_expr(mat, unreal.MaterialExpressionConstant, 250, 100, r=0.1), "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(path, only_if_is_dirty=False)


def build_material_instance(path, parent_path, scalars, vectors=None):
    """A child of one of the pack's material instances, with a few parameters changed."""
    if eal.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        d, n = path.rsplit("/", 1)
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            n, d, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, unreal.load_asset(parent_path))
    mel.clear_all_material_instance_parameters(mi)
    for k, v in scalars.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in (vectors or {}).items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1.0))
    mel.update_material_instance(mi)
    eal.save_asset(path, only_if_is_dirty=False)
    return mi


# ---------------------------------------------------------------- mesh assets
def to_buffers(verts, uvs, tris, cols=None, uv1=None):
    buf = unreal.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [unreal.Vector(x, y, z) for x, y, z in verts]
    buf.uv0 = [unreal.Vector2D(u, v) for u, v in uvs]
    if uv1 is not None:
        buf.uv1 = [unreal.Vector2D(u, v) for u, v in uv1]
    buf.triangles = [unreal.IntVector(a, b, c) for a, b, c in tris]
    cols = cols or [(1.0, 1.0, 1.0)] * len(verts)
    buf.vertex_colors = [unreal.LinearColor(*c) if len(c) == 4 else unreal.LinearColor(*c, 1.0) for c in cols]
    return buf


def write_mesh(dm, path, materials, collision):
    unreal.GeometryScript_Normals.recompute_normals(dm, unreal.GeometryScriptCalculateNormalsOptions())
    # The index order is counter-clockwise in a right-handed frame; UE is left-handed, so flip once.
    unreal.GeometryScript_Normals.flip_normals(dm)
    if eal.does_asset_exist(path):
        sm = unreal.load_asset(path)
        opts = unreal.GeometryScriptCopyMeshToAssetOptions()
        opts.enable_recompute_normals = False
        opts.enable_recompute_tangents = True
        opts.replace_materials = False
        unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm, sm, opts, unreal.GeometryScriptMeshWriteLOD())
    else:
        opts = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_recompute_normals = False
        opts.enable_recompute_tangents = True
        opts.enable_collision = False
        sm, _ = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, path, opts)
    sm.static_materials = [unreal.StaticMaterial(material_interface=unreal.load_asset(m), material_slot_name=n)
                           for n, m in materials]
    body = sm.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
                                 if collision else unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    eal.save_asset(path, only_if_is_dirty=False)
    return sm


EDGE = []


def build_terrain_assets():
    build_ground_material()
    build_cliff_material()
    top_v, top_uv, top_t, edge, top_c, top_uv1 = build_top()
    EDGE[:] = edge
    wall_v, wall_uv, wall_t, wall_c = build_wall(edge)
    dm = unreal.DynamicMesh()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(top_v, top_uv, top_t, top_c, top_uv1), 0)
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(wall_v, wall_uv, wall_t, wall_c, [(0.0, 0.0)] * len(wall_v)), 1)
    terrain = write_mesh(dm, TERRAIN_ASSET, [("Ground", MAT_GROUND), ("Cliff", MAT_CLIFF)], True)
    log("terrain: %d verts, %d tris" % (len(top_v) + len(wall_v), len(top_t) + len(wall_t)))

    build_water_material()
    build_fall_material(MAT_FALL, FALL_COLOUR, 1.1, 0.4, 0.3)
    build_fall_material(MAT_FALL_FOAM, (0.88, 0.92, 1.0), 1.6, -0.2, 0.45)
    for i in (1, 2, 3):
        build_material_instance(MI_ROCK.format(i), ROCK_PARENT.format(i), ROCK_PARAMS, ROCK_VECTORS)
    dm = unreal.DynamicMesh()
    for mid, parts in sorted(build_water(edge).items()):
        unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(*parts), mid)
    water = write_mesh(dm, WATER_ASSET, WATER_MATS, False)
    return terrain, water


# ---------------------------------------------------------------- rocks (the pack's moss-topped cliff pieces)
_rock_cache = {}


def rock(i):
    if i not in _rock_cache:
        m = unreal.load_asset(ROCK_MESH.format(i))
        b = m.get_bounding_box()
        _rock_cache[i] = (m, b.min, b.max)
    return _rock_cache[i]


def rock_width(i):
    _, mn, mx = rock(i)
    return max(mx.x - mn.x, mx.y - mn.y)


def place_rock(idx, label, pos, rot, scale, sub="Rocks", collide=True, stretch_z=1.0):
    """pos is where the rock's bounds centre goes; stretch_z makes it taller than its uniform scale."""
    m, mn, mx = rock(idx)
    sv = unreal.Vector(scale, scale, scale * stretch_z)
    centre = unreal.Vector((mn.x + mx.x) * 0.5 * sv.x, (mn.y + mx.y) * 0.5 * sv.y, (mn.z + mx.z) * 0.5 * sv.z)
    off = unreal.MathLibrary.greater_greater_vector_rotator(centre, rot)
    a = actor_sub.spawn_actor_from_object(m, unreal.Vector(*pos) - off, rot)
    a.set_actor_scale3d(sv)
    a.set_actor_label(label)
    a.set_folder_path(FOLDER + "/" + sub)
    smc = a.static_mesh_component
    smc.set_material(0, unreal.load_asset(MI_ROCK.format(idx)))
    smc.set_editor_property("use_default_collision", False)
    smc.set_collision_profile_name("BlockAll" if collide else "NoCollision")
    return a


def j_of(th):
    return int(round(((th - THETA0) % TAU) / TAU * NA)) % NA


def rock_band(n, depth_range, width_range, tilt, protrude, gap, skip_mouth_deg=18.0):
    """Rocks all around the cliff at a depth range, each poking out of the wall by `protrude` of its width."""
    th = rng.uniform(0, TAU)
    end = th + TAU - 0.05
    while th < end:
        idx = rng.choice([1, 2, 3])
        w = rng.uniform(*width_range)
        s = w / rock_width(idx)
        j = j_of(th)
        if mouth_falloff(j, skip_mouth_deg) < 0.01:
            depth = rng.uniform(*depth_range)
            x, y = wall_point(j, level_at(depth))
            ox, oy = warp(*wall_ring_offset(depth), -depth)
            dx, dy = x - ox, y - oy
            r = math.hypot(dx, dy) or 1.0
            inset = w * 0.5 * (1.0 - protrude)
            place_rock(idx, "CrystalIsland_Rock_%02d" % n, (x - dx / r * inset, y - dy / r * inset, -depth),
                       unreal.Rotator(roll=rng.uniform(-tilt, tilt), pitch=rng.uniform(-tilt, tilt),
                                      yaw=rng.uniform(0, 360)), s)
            n += 1
        th += w * gap / ellipse_r(th % TAU)
    return n


def place_rocks():
    n = rock_band(0, (450.0, 650.0), (240.0, 360.0), 8, 0.35, 3.5)
    n = rock_band(n, (1150.0, 1450.0), (320.0, 520.0), 12, 0.5, 1.6)
    n = rock_band(n, (1800.0, 2300.0), (380.0, 620.0), 15, 0.55, 1.5)
    for k in range(8):   # chunks under the island
        th = TAU * (k + rng.uniform(0.15, 0.85)) / 8
        j = j_of(th)
        if mouth_falloff(j, 14.0) > 0.01:
            continue
        depth = rng.uniform(2500.0, 3200.0)
        x, y = wall_point(j, level_at(depth))
        ox, oy = warp(*wall_ring_offset(depth), -depth)
        f = rng.uniform(0.5, 0.85)
        idx = rng.choice([1, 2])
        place_rock(idx, "CrystalIsland_Rock_%02d" % n, (lerp(ox, x, f), lerp(oy, y, f), -depth - 150.0),
                   unreal.Rotator(roll=rng.uniform(-12, 12), pitch=rng.uniform(-12, 12), yaw=rng.uniform(0, 360)),
                   rng.uniform(380.0, 560.0) / rock_width(idx))
        n += 1
    return n


# Tall pillars rising over the back rim, like the cliff behind the pond in the artboard
# (angle deg on the outline, width cm, top height above the plateau cm, outward shift as a fraction of the width).
# Each reaches PILLAR_FOOT cm down into the cliff, stretched vertically where its uniform scale is too short.
PILLARS = [(308.0, 480.0, 950.0, 0.12), (323.0, 380.0, 620.0, 0.15), (293.0, 320.0, 420.0, 0.15),
           (232.0, 360.0, 520.0, 0.12), (245.0, 260.0, 260.0, 0.15)]
PILLAR_FOOT = 700.0


def place_pillars():
    n = 0
    for deg, w, top, out in PILLARS:
        th = math.radians(deg)
        j = j_of(th)
        ex, ey = edge_xy(j)
        r = math.hypot(ex, ey)
        x, y = ex + ex / r * w * out, ey + ey / r * w * out
        idx = 1 if top > 300 else 2
        _, mn, mx = rock(idx)
        s = w / rock_width(idx)
        height = top + PILLAR_FOOT
        stretch = max(1.0, height / ((mx.z - mn.z) * s))
        place_rock(idx, "CrystalIsland_Pillar_%02d" % n, (x, y, top - height * 0.5),
                   unreal.Rotator(roll=rng.uniform(-2, 2), pitch=rng.uniform(-2, 2), yaw=rng.uniform(0, 360)), s,
                   sub="Pillars", stretch_z=stretch)
        n += 1
    return n


def place_lip_and_shore_rocks():
    """Two boulders flanking the waterfall's lip (as in the artboard) and small rocks on the pond shore."""
    prng = random.Random(SEED + 2000)
    n = 0
    mx, my = CREEK_PTS[I_MOUTH]
    a = CREEK_PTS[I_MOUTH - 3]
    fl = math.hypot(mx - a[0], my - a[1])
    dx, dy = (mx - a[0]) / fl, (my - a[1]) / fl
    hw = creek_hw(1.0)
    for side, w in ((-1.0, 210.0), (1.0, 170.0)):
        off = hw * 1.25 + w * 0.45
        x, y = mx - dy * side * off - dx * 40.0, my + dx * side * off - dy * 40.0
        place_rock(3, "CrystalIsland_LipRock_%d" % n, (x, y, -10.0),
                   unreal.Rotator(roll=prng.uniform(-6, 6), pitch=prng.uniform(-6, 6), yaw=prng.uniform(0, 360)),
                   w / rock_width(3), sub="Rocks")
        n += 1
    k = 0
    tries = 0
    while k < 9 and tries < 60:   # shore rocks, half sunk; kept off the spillway
        tries += 1
        ang = prng.uniform(0, TAU)
        x, y = pond_point(ang, prng.uniform(0.96, 1.08))
        c = creek_near(x, y)
        if c is not None and c[0] < CREEK_HW * 2.5:
            continue
        w = prng.uniform(50.0, 110.0)
        h, _ = top_sample(x, y, 0.5)
        place_rock(3, "CrystalIsland_ShoreRock_%02d" % k, (x, y, h - w * 0.15),
                   unreal.Rotator(roll=prng.uniform(-10, 10), pitch=prng.uniform(-10, 10), yaw=prng.uniform(0, 360)),
                   w / rock_width(3), sub="ShoreRocks", collide=False)
        k += 1
    return n + k


# ---------------------------------------------------------------- main
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    terrain, water = build_terrain_assets()
    a = actor_sub.spawn_actor_from_object(terrain, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_actor_label("CrystalIsland_Terrain")
    a.set_folder_path(FOLDER)
    w = actor_sub.spawn_actor_from_object(water, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    w.set_actor_label("CrystalIsland_Water")
    w.set_folder_path(FOLDER)
    wc = w.static_mesh_component
    wc.set_editor_property("use_default_collision", False)
    wc.set_collision_profile_name("NoCollision")
    wc.set_editor_property("cast_shadow", False)
    log("placed %d cliff rocks, %d pillars, %d lip/shore rocks"
        % (place_rocks(), place_pillars(), place_lip_and_shore_rocks()))


if not globals().get("NO_BUILD"):
    build()
