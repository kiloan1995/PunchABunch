"""
Builds the desert floating island (artboard Artboard/styles_05.jpg, red-rock variant) in the CURRENTLY OPEN level
(L_FloatingDesert): a flat sandy plateau on a stepped red-rock mesa that tapers into a hanging rock mass, with a
tiny shallow lake right of the centre, a narrow creek that leaves it to the left (-X) and a waterfall that drops
from the island's edge down the cliff.

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file).
Re-running replaces what an earlier run made: actors in the outliner folder DesertIsland are deleted, the mesh
assets are overwritten in place and the materials are rebuilt in place.

Gameplay camera looks north (-Y) from the south, so screen right = +X, screen left = -X.

What it makes (/Game/PAB/Meshes/DesertIsland, /Game/PAB/Materials/DesertIsland):
  - SM_DesertIsland_Terrain: about 40 m (X) x 30 m (Y), walkable top at z ~ 0, centred on the origin.
    Slot 0 "Ground" (M_DesertGround: Stylized_Egypt sand, red rock and stones, blended by vertex colour
    R = rock, G = wet, B = stones), slot 1 "Cliff" (M_DesertCliff: Stylized_Egypt cliff strata tinted red,
    vertex colour R = darkening, G = wet, B = sand dust). Collision: complex as simple.
  - SM_DesertIsland_Water: slots 0 lake and 1 creek (M_DesertWater: turquoise, depth-faded, shore foam),
    2 waterfall (M_DesertWaterfall) and 3 its foam layer (M_DesertWaterfallFoam): ribbons with streaks panned down
    the UV v axis (Dreamscape water textures), faded at their end by vertex alpha. No collision, no shadow.
    The waterfall cascades down the stepped wall through a small gorge, then falls free past the island's tip.
  - M_DesertBoulder: the Stylized_Egypt stones' texture tinted like the red rock; the pack's stones placed along
    the cliff, hanging under the island (collision) and lying around the lake and creek (no collision).
"""
import math
import random

import unreal

SEED = 11
HALF_X = 2000.0          # cm, half length along X (40 m)
HALF_Y = 1500.0          # cm, half width along Y (30 m)
NA = 480                 # angular segments
NR = 100                 # top-surface rings
FOLDER = "DesertIsland"
MESH_DIR = "/Game/PAB/Meshes/DesertIsland"
MAT_DIR = "/Game/PAB/Materials/DesertIsland"
TERRAIN_ASSET = MESH_DIR + "/SM_DesertIsland_Terrain"
WATER_ASSET = MESH_DIR + "/SM_DesertIsland_Water"
MAT_GROUND = MAT_DIR + "/M_DesertGround"
MAT_CLIFF = MAT_DIR + "/M_DesertCliff"
MAT_ROCK = MAT_DIR + "/M_DesertBoulder"
MAT_WATER = MAT_DIR + "/M_DesertWater"
MAT_FALL = MAT_DIR + "/M_DesertWaterfall"
MAT_FALL_FOAM = MAT_DIR + "/M_DesertWaterfallFoam"

EGY = "/Game/Stylized_Egypt/Textures/"
T_SAND = (EGY + "landscape_textures/sand/T_sand_BaseColor", EGY + "landscape_textures/sand/T_sand_Normal")
T_CLIFF = (EGY + "landscape_textures/cliff/T_cliff_BaseColor", EGY + "landscape_textures/cliff/T_cliff_Normal")
T_STONES = (EGY + "stones_textures/T_stones_BaseColor", EGY + "stones_textures/T_stones_Normal")
STONE_MESH = "/Game/Stylized_Egypt/Meshes/stones/SM_stone_{:02d}"

DS_TEX = "/Game/DreamscapeSeries/SharedResources/Textures/Water/"
T_WATER_N = DS_TEX + "T_WaterNormal_01"
T_STREAKS = DS_TEX + "T_Waterfall_Directional_Noise"
WATER_MATS = [("Lake", MAT_WATER), ("Creek", MAT_WATER), ("Waterfall", MAT_FALL), ("Foam", MAT_FALL_FOAM)]

# Colours (linear multipliers on the pack's textures)
SAND_TINT = (1.1, 0.92, 0.78)
ROCK_TINT = (1.3, 0.42, 0.55)        # turns the ochre cliff strata into red rock
SLAB_TINT = (2.0, 0.6, 1.0)          # the pack's sandstone (T_stones) as red rock slabs and boulders
BED_TINT = (1.0, 0.85, 0.8)          # stones on the lake and creek bed
WATER_SHALLOW = (0.12, 0.62, 0.6)
WATER_DEEP = (0.02, 0.26, 0.38)
FALL_BLUE = (0.3, 0.75, 0.85)
CLIFF_DARK = 0.38                    # cliff colour at full darkening (underside)
WET_DARK = 0.55                      # colour multiplier of wet sand / rock

# Lake and creek (world cm; screen right = +X)
LAKE_C = (380.0, -60.0)
LAKE_R = 300.0
LAKE_DEPTH = 42.0
WATER_Z = -14.0
CREEK_HW = 58.0                      # half width of the creek bed
CREEK_DROP = 34.0                    # water surface drop from the lake to the island edge
CREEK_DEPTH = 30.0                   # water depth in the creek
MOUTH_DEG = 150.0                    # where the creek leaves the island: -X side, turned towards the camera (+Y)

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)
TAU = 2.0 * math.pi


def log(msg):
    unreal.log_warning("[PAB desert island] " + str(msg))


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
# Mesa outline: an ellipse with a few big lobes, blocky broken-off chunks (flat-bottomed bites) and a few cracks.
outline_wobble = periodic([(2, 0.04), (3, 0.05), (5, 0.03), (7, 0.015), (13, 0.008), (23, 0.004)])

NOTCHES = [  # (angle deg, half-width left deg, half-width right deg, depth cm, sharpness: 1 = V crack, 4+ = blocky)
    (MOUTH_DEG, 4.2, 4.2, 170.0, 3.0),   # little gorge the creek has cut; the waterfall drops through it
    (40.0, 7.0, 5.0, 230.0, 6.0),
    (95.0, 1.6, 2.4, 380.0, 1.0),
    (128.0, 6.0, 4.0, 180.0, 5.0),
    (215.0, 2.0, 1.2, 330.0, 1.0),
    (250.0, 8.0, 6.0, 260.0, 6.0),
    (292.0, 1.4, 2.2, 300.0, 1.0),
    (325.0, 5.0, 7.0, 200.0, 5.0),
    (8.0, 1.2, 1.6, 240.0, 1.0),
]
for _ in range(12):
    deg = rng.uniform(0, 360)
    if abs((deg - MOUTH_DEG + 180) % 360 - 180) < 12:
        continue
    NOTCHES.append((deg, rng.uniform(1.0, 4.0), rng.uniform(1.0, 4.0), rng.uniform(60.0, 170.0),
                    rng.choice([1.0, 3.0, 6.0])))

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


# ---------------------------------------------------------------- lake
lake_rng = random.Random(SEED + 500)
lake_shape = periodic([(2, 0.13), (3, 0.09), (5, 0.05), (8, 0.025)], lake_rng)


def lake_dn(x, y):
    """Distance from the lake centre relative to the shoreline (1 = shore)."""
    dx, dy = x - LAKE_C[0], y - LAKE_C[1]
    return math.hypot(dx, dy) / (LAKE_R * (1.0 + lake_shape(math.atan2(dy, dx))))


# ---------------------------------------------------------------- creek path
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
# Control points: from inside the lake, meandering west to the gorge in the -X edge, then past it (carving only).
_ctrl = [(LAKE_C[0] - 0.45 * LAKE_R, LAKE_C[1] + 10.0), (-120.0, 50.0), (-520.0, -10.0), (-830.0, 260.0),
         (MOUTH[0] - OUT_DIR[0] * 170.0, MOUTH[1] - OUT_DIR[1] * 170.0), MOUTH,
         (MOUTH[0] + OUT_DIR[0] * 250.0, MOUTH[1] + OUT_DIR[1] * 250.0)]
CREEK_PTS = catmull(_ctrl, 30.0)
# arc length; s = 0 at the lake, 1 at the mouth (beyond the mouth s > 1)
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
    """(distance to the creek centreline, s at the nearest point) or None when farther than ~3 m."""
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


creek_width_noise = periodic([(3, 0.12), (7, 0.08), (13, 0.05)], lake_rng)


def creek_hw(s):
    return CREEK_HW * (1.0 + creek_width_noise(s * TAU)) * (0.85 + 0.15 * smoothstep(0.0, 0.3, s)) \
        * (1.0 + 0.35 * smoothstep(0.8, 1.0, s))


def creek_water_z(s):
    s = max(0.0, min(1.0, s))
    return WATER_Z - 1.0 - CREEK_DROP * s ** 1.6


# ---------------------------------------------------------------- top surface
top_noise = Waves(10, 1000.0, 3200.0)
top_detail = Waves(8, 260.0, 620.0)
ripple = Waves(4, 70.0, 110.0)
paint_rng = random.Random(SEED + 1000)
rock_patch_noise = Waves(8, 500.0, 1400.0, paint_rng)
rock_detail_noise = Waves(6, 140.0, 320.0, paint_rng)
rim_noise = periodic([(5, 0.3), (11, 0.25), (23, 0.2), (41, 0.15)], paint_rng)

# Raised red-rock slabs on the plateau (centre, radius, height): low steps like the slabs in the artboard.
SLABS = [((-1000.0, -880.0), 420.0, 48.0), ((1320.0, -720.0), 330.0, 36.0), ((1450.0, 820.0), 280.0, 30.0),
         ((-1480.0, -350.0), 250.0, 26.0)]
slab_shape = periodic([(3, 0.15), (5, 0.1), (9, 0.06)], paint_rng)


def slab_amount(x, y):
    best = 0.0
    for (cx, cy), r, h in SLABS:
        dx, dy = x - cx, y - cy
        rr = r * (1.0 + slab_shape(math.atan2(dy, dx) + cx * 0.001))
        best = max(best, (1.0 - smoothstep(rr - 35.0, rr, math.hypot(dx, dy))) * h)
    return best


def top_sample(x, y, t):
    """(height, (rock, wet, stones)) of the walkable top at a world point; t = 0 centre ... 1 lip."""
    h = 9.0 * top_noise(x, y) + 3.5 * top_detail(x, y) + 1.2 * ripple(x, y)
    slab = slab_amount(x, y)
    h += slab
    h -= 22.0 * smoothstep(0.93, 1.0, t) ** 1.5           # slightly rounded mesa lip
    rock = 0.0
    rock = max(rock, smoothstep(0.93 + 0.04 * rim_noise(math.atan2(y, x)), 0.95 + 0.04 * rim_noise(math.atan2(y, x)), t))
    rock = max(rock, smoothstep(1.15, 1.22, rock_patch_noise(x, y) + 0.25 * rock_detail_noise(x, y)))
    rock = max(rock, smoothstep(8.0, 20.0, slab))
    wet = 0.0
    stones = 0.0

    # lake: a shallow bowl in a slight depression
    dn = lake_dn(x, y)
    if dn < 2.6:
        h = lerp(h, WATER_Z + 10.0, 1.0 - smoothstep(1.0, 2.4, dn))
        bowl = WATER_Z + 8.0 - (LAKE_DEPTH + 8.0) * (1.0 - smoothstep(0.45, 1.06, dn))
        h = min(h, bowl)
        wet = max(wet, 1.0 - smoothstep(0.98, 1.3, dn))
        wet = max(wet, 0.5 * (1.0 - smoothstep(1.25, 2.4, dn)))          # damp, darker ground around the oasis
        stones = max(stones, 0.85 * (1.0 - smoothstep(0.6, 0.98, dn)))
        rock *= smoothstep(1.2, 2.0, dn)

    # creek: a narrow channel cut into the rock, deeper towards the edge
    c = creek_near(x, y)
    if c is not None:
        d, s = c
        hw = creek_hw(s)
        bed = creek_water_z(s) - CREEK_DEPTH
        if s > 1.0:   # past the lip: keep falling
            bed -= (s - 1.0) * CREEK_LEN * 0.6
        rise = smoothstep(0.35 * hw, 1.6 * hw, d) * 80.0 + max(0.0, d - 1.6 * hw) * 0.8
        bed_h = bed - 6.0 * (1.0 - (d / hw) ** 2 if d < hw else 0.0)
        if bed_h + rise < h:
            h = bed_h + rise
        wet = max(wet, 1.0 - smoothstep(hw * 0.95, hw * 1.5, d))
        wet = max(wet, 0.4 * (1.0 - smoothstep(hw * 1.5, hw * 3.2, d)))   # damp banks
        stones = max(stones, 0.75 * (1.0 - smoothstep(hw * 0.5, hw * 0.85, d)))
        bank = 1.0 - smoothstep(hw * 1.2, hw * 2.6, d)
        rock = max(rock, bank * smoothstep(0.05, 0.3, s) * (1.0 - stones))
    return h, (rock, wet, stones)


def build_top():
    verts, uvs, tris, cols = [], [], [], []
    wx, wy = warp(0.0, 0.0)
    h, c = top_sample(wx, wy, 0.0)
    verts.append((wx, wy, h))
    uvs.append((wx / 100.0, wy / 100.0))
    cols.append(c)
    for i in range(1, NR + 1):
        t = 1.0 - (1.0 - i / NR) ** 1.2
        for j in range(NA):
            r = t * R_EDGE[j]
            wx, wy = warp(r * math.cos(THETA[j]), r * math.sin(THETA[j]))
            h, c = top_sample(wx, wy, t)
            verts.append((wx, wy, h))
            uvs.append((wx / 100.0, wy / 100.0))
            cols.append(c)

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
    return verts, uvs, tris, edge, cols


# ---------------------------------------------------------------- cliff
# Stepped mesa wall (strata ledges), then the tapering rock mass underneath.
# (depth below the lip cm, radius scale, how much of the notch cut survives, noise amplitude cm)
PROFILE = [
    (0, 1.00, 1.00, 0), (25, 1.012, 1.00, 6), (200, 1.018, 1.00, 16), (240, 0.985, 1.0, 18),
    (270, 0.99, 1.0, 22), (520, 1.0, 0.95, 30), (560, 0.955, 0.92, 32), (600, 0.96, 0.9, 36),
    (900, 0.95, 0.85, 45), (950, 0.90, 0.8, 48), (1000, 0.905, 0.78, 52), (1300, 0.85, 0.7, 60),
    (1600, 0.77, 0.6, 65), (1900, 0.67, 0.48, 65), (2200, 0.55, 0.36, 60), (2500, 0.42, 0.24, 55),
    (2800, 0.29, 0.14, 45), (3050, 0.17, 0.06, 32), (3250, 0.07, 0.0, 16),
]
TIP_DEPTH = 3380.0
lobes = periodic([(2, 0.2), (3, 0.18), (5, 0.08), (7, 0.04)])
wall_noise = Waves(12, 300.0, 1100.0)
strata_noise = Waves(6, 60.0, 160.0)


def wall_ring_offset(depth):
    f = depth / TIP_DEPTH
    return (180.0 * f * f, -120.0 * f * f)


def wall_point(j, level):
    depth, scale, keep, amp = level
    th = THETA[j]
    f = depth / TIP_DEPTH
    lobe = max(-0.6, lobes(th) * smoothstep(0.25, 0.7, f))
    r = (R_BASE[j] - CUT[j] * keep) * scale * (1.0 + lobe)
    # vertical blocks plus horizontal strata bands
    n = 0.6 * wall_noise(th * 1800.0, depth * 0.3) + 0.5 * strata_noise(depth * 3.0, th * 40.0)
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
    dark = 0.12 + 0.3 * smoothstep(-0.2, 0.7, cliff_dark_noise(th * 1500.0, depth)) + 0.45 * smoothstep(0.3, 0.95, f)
    dark = min(0.9, dark + 0.35 * min(1.0, CUT[j] / 350.0) * smoothstep(0.0, 300.0, depth))
    wet = mouth_falloff(j, 5.0) * (1.0 - smoothstep(600.0, 2600.0, depth))
    dust = (1.0 - smoothstep(10.0, 70.0, depth)) * 0.7   # sand blown over the lip
    for d0 in (240.0, 560.0, 950.0):                        # sand settled on the strata ledges
        dust = max(dust, 0.55 * (1.0 - smoothstep(0.0, 40.0, abs(depth - d0 + 15.0))))
    return (dark, wet, dust * (1.0 - wet))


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
    """Returns {material index: (verts, uvs, tris)}: 0 lake, 1 creek, 2 waterfall, 3 foam."""
    out = {}

    # lake: a disc at the water level, reaching under the banks
    v, uv, tr = [(LAKE_C[0], LAKE_C[1], WATER_Z)], [(LAKE_C[0] / 400.0, LAKE_C[1] / 400.0)], []
    n, rings = 96, 6
    for ri in range(1, rings + 1):
        for k in range(n):
            a = TAU * k / n
            rr = LAKE_R * (1.0 + lake_shape(a)) * 1.22 * ri / rings
            x, y = LAKE_C[0] + math.cos(a) * rr, LAKE_C[1] + math.sin(a) * rr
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

    # creek: a ribbon from the lake shore to the lip
    v, uv, tr = [], [], []
    cols_across = 4
    i0 = next(i for i, p in enumerate(CREEK_PTS) if lake_dn(*p) > 1.2)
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
        z = creek_water_z(s)
        if i > i0:
            length += math.hypot(x - CREEK_PTS[i - 1][0], y - CREEK_PTS[i - 1][1])
        for k in range(cols_across):
            u = k / (cols_across - 1)
            o = (u - 0.5) * 2.0 * hw
            v.append((x + sx * o, y + sy * o, z))
            uv.append((o / 400.0, length / 400.0))
        rows += 1
    for r in range(rows - 1):
        for k in range(cols_across - 1):
            a, b = r * cols_across + k, r * cols_across + k + 1
            c, d = (r + 1) * cols_across + k + 1, (r + 1) * cols_across + k
            tr.append((a, c, b))
            tr.append((a, d, c))
    out[1] = (v, uv, tr)

    # waterfall: leaves the lip with the creek's speed and falls; never closer to the cliff than CLEAR cm
    mx, my = CREEK_PTS[I_MOUTH]
    a = CREEK_PTS[I_MOUTH - 3]
    fx, fy = mx - a[0], my - a[1]
    fl = math.hypot(fx, fy)
    dx, dy = fx / fl, fy / fl                 # outward (flow) direction
    sx, sy = -dy, dx
    z0 = creek_water_z(1.0)
    hw0 = creek_hw(1.0) * 1.05
    speed, g, CLEAR, CASCADE_END = 170.0, 980.0, 30.0, 1150.0
    fall_len = TIP_DEPTH + 900.0

    col_w = math.hypot(*MOUTH) * TAU / NA      # cm between cliff columns at the mouth

    def wall_clear(depth, hw):
        """How far out (along the flow direction, from the mouth) the cliff behind the water reaches at this
        depth (only the columns the water covers, so the gorge sides don't push it out)."""
        best = -1e9
        lv = level_at(min(depth, PROFILE[-1][0]))
        n = max(1, int(hw * 0.6 / col_w))
        for dj in range(-n, n + 1):
            j = (J_MOUTH + dj) % NA
            wx, wy = wall_point(j, lv)
            best = max(best, (wx - mx) * dx + (wy - my) * dy)
        return best

    lip_depth = z0 - min(edge[J_MOUTH][2], 0.0)   # wall depths are measured from the lip below the water
    wall_cache = {}

    def wall_out(depth, hw):
        key = (int(depth / 10.0), int(hw / 10.0))
        if key not in wall_cache:
            wall_cache[key] = wall_clear(depth + lip_depth, hw) + CLEAR
        return wall_cache[key]

    def fall_rows(offset_out, width_scale, max_depth):
        """Arcs over the lip, then cascades down the stepped mesa wall (pushed out by every ledge, bending back
        towards the wall below it), and falls free below CASCADE_END where the rock mass tapers away."""
        pts = []
        depth, o = 0.0, 0.0
        while depth <= max_depth:
            hw = min(330.0, hw0 + depth * 0.055) * width_scale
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
        """fade_from: fraction of the length after which vertex alpha (opacity) fades to 0 at the end."""
        v, uv, tr, col = [], [], [], []
        total = sum(math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(pts, pts[1:]))
        length = 0.0
        prev = None
        for (o, z, hw) in pts:
            if prev is not None:
                length += math.hypot(o - prev[0], z - prev[1])
            prev = (o, z)
            for k in range(cols_n):
                u = k / (cols_n - 1)
                across = (u - 0.5) * 2.0 * hw
                b = bulge * (1.0 - (2.0 * u - 1.0) ** 2) * min(1.0, (z0 - z) / 150.0)
                x = mx + dx * (o + b) + sx * across
                y = my + dy * (o + b) + sy * across
                v.append((x, y, z))
                uv.append((u, length / v_scale))
                col.append((1.0, 1.0, 1.0, 1.0 - smoothstep(fade_from, 1.0, length / total)))
        for r in range(len(pts) - 1):
            for k in range(cols_n - 1):
                a_, b_ = r * cols_n + k, r * cols_n + k + 1
                c_, d_ = (r + 1) * cols_n + k + 1, (r + 1) * cols_n + k
                tr.append((a_, c_, b_))
                tr.append((a_, d_, c_))
        return v, uv, tr, col

    out[2] = ribbon(fall_rows(0.0, 1.0, fall_len), 7, 22.0, 500.0, 0.6)
    out[3] = ribbon(fall_rows(10.0, 0.8, fall_len * 0.55), 5, 26.0, 300.0, 0.4)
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
    """Sand, with red rock (vertex R), stones (vertex B) and wet darkening (vertex G). UV0 is world / 100 cm."""
    mat = _fresh_material(MAT_GROUND)
    MP = unreal.MaterialProperty
    vc = _expr(mat, unreal.MaterialExpressionVertexColor, -900, 700)
    sand_c = _mul(mat, _tex(mat, T_SAND[0], 0.25, -900, -400), "RGB", _const3(mat, SAND_TINT, -900, -250), "", -600, -400)
    rock_c = _mul(mat, _tex(mat, T_STONES[0], 0.2, -900, -100), "RGB", _const3(mat, SLAB_TINT, -900, 50), "", -600, -100)
    st_c = _mul(mat, _tex(mat, T_STONES[0], 0.6, -900, 200), "RGB", _const3(mat, BED_TINT, -900, 350), "", -600, 200)
    c1 = _lerp(mat, sand_c, "", rock_c, "", vc, "R", -400, -250)
    c2 = _lerp(mat, c1, "", st_c, "", vc, "B", -250, -150)
    wet = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 600, const_a=1.0, const_b=WET_DARK)
    _wire(vc, "G", wet, "Alpha")
    mel.connect_material_property(_mul(mat, c2, "", wet, "", -100, -150), "", MP.MP_BASE_COLOR)
    n1 = _lerp(mat, _tex(mat, T_SAND[1], 0.25, -900, 900, True), "RGB", _tex(mat, T_STONES[1], 0.2, -900, 1100, True), "RGB",
               vc, "R", -400, 950)
    n2 = _lerp(mat, n1, "", _tex(mat, T_STONES[1], 0.6, -900, 1300, True), "RGB", vc, "B", -250, 1000)
    mel.connect_material_property(n2, "", MP.MP_NORMAL)
    rough = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -250, 700, const_a=0.92, const_b=0.35)
    _wire(vc, "G", rough, "Alpha")
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(MAT_GROUND, only_if_is_dirty=False)
    return mat


def build_cliff_material():
    """Red rock strata (UV0: u = around the island, v = depth, both in m), darkening (vertex R), wet (G), sand (B)."""
    mat = _fresh_material(MAT_CLIFF)
    MP = unreal.MaterialProperty
    vc = _expr(mat, unreal.MaterialExpressionVertexColor, -900, 700)
    rock = _mul(mat, _tex(mat, T_CLIFF[0], 1.0 / 7.0, -900, -300), "RGB", _const3(mat, ROCK_TINT, -900, -150), "", -600, -300)
    sand = _mul(mat, _tex(mat, T_SAND[0], 0.25, -900, 0), "RGB", _const3(mat, SAND_TINT, -900, 150), "", -600, 0)
    c1 = _lerp(mat, rock, "", sand, "", vc, "B", -400, -200)
    dark = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 500, const_a=1.0, const_b=CLIFF_DARK)
    _wire(vc, "R", dark, "Alpha")
    wet = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 650, const_a=1.0, const_b=WET_DARK)
    _wire(vc, "G", wet, "Alpha")
    c2 = _mul(mat, c1, "", dark, "", -200, -100)
    mel.connect_material_property(_mul(mat, c2, "", wet, "", -50, -100), "", MP.MP_BASE_COLOR)
    n = _lerp(mat, _tex(mat, T_CLIFF[1], 1.0 / 7.0, -900, 900, True), "RGB", _tex(mat, T_SAND[1], 0.25, -900, 1100, True), "RGB",
              vc, "B", -400, 950)
    mel.connect_material_property(n, "", MP.MP_NORMAL)
    rough = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -250, 700, const_a=0.9, const_b=0.3)
    _wire(vc, "G", rough, "Alpha")
    mel.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(MAT_CLIFF, only_if_is_dirty=False)
    return mat


def build_rock_material():
    """The Egypt stones' own texture (T_stones, laid out for their UVs) tinted like the red rock slabs."""
    mat = _fresh_material(MAT_ROCK)
    MP = unreal.MaterialProperty
    c = _mul(mat, _tex(mat, T_STONES[0], 1.0, -700, 0), "RGB", _const3(mat, SLAB_TINT, -700, 150), "", -400, 0)
    mel.connect_material_property(c, "", MP.MP_BASE_COLOR)
    mel.connect_material_property(_tex(mat, T_STONES[1], 1.0, -700, 300, True), "RGB", MP.MP_NORMAL)
    mel.connect_material_property(_expr(mat, unreal.MaterialExpressionConstant, -400, 500, r=0.9), "", MP.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(MAT_ROCK, only_if_is_dirty=False)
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
    """Stylized shallow water for the lake and the creek: turquoise, clearer and foamy where it meets the ground
    (depth fade), rippling normals panned along V (the creek's UVs run downstream)."""
    mat = _fresh_material(MAT_WATER)
    _translucent(mat, False)
    MP = unreal.MaterialProperty
    n1 = _panned_tex(mat, T_WATER_N, 1.0, 1.0, 0.0, -0.09, -700, 600, True)
    n2 = _panned_tex(mat, T_WATER_N, 1.7, 1.7, 0.03, -0.16, -700, 800, True)
    nb = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -400, 700, const_alpha=0.5)
    _wire(n1, "RGB", nb, "A")
    _wire(n2, "RGB", nb, "B")
    nf = _lerp(mat, _const3(mat, (0.0, 0.0, 1.0), -400, 550), "", nb, "", _expr(mat, unreal.MaterialExpressionConstant, -400, 850, r=0.55), "", -200, 650)
    mel.connect_material_property(nf, "", MP.MP_NORMAL)
    shore = _expr(mat, unreal.MaterialExpressionDepthFade, -900, 0, fade_distance_default=14.0)
    deep = _expr(mat, unreal.MaterialExpressionDepthFade, -900, 150, fade_distance_default=40.0)
    foam = _expr(mat, unreal.MaterialExpressionOneMinus, -700, 0)
    _wire(shore, "", foam, "")
    col = _lerp(mat, _const3(mat, WATER_SHALLOW, -700, 200), "", _const3(mat, WATER_DEEP, -700, 300), "", deep, "", -500, 200)
    foam_c = _mul(mat, foam, "", _expr(mat, unreal.MaterialExpressionConstant, -700, 80, r=0.7), "", -500, 50)
    col2 = _expr(mat, unreal.MaterialExpressionAdd, -300, 150)
    _wire(col, "", col2, "A")
    _wire(foam_c, "", col2, "B")
    mel.connect_material_property(col2, "", MP.MP_BASE_COLOR)
    mel.connect_material_property(_mul(mat, col2, "", _expr(mat, unreal.MaterialExpressionConstant, -300, 300, r=0.12), "", -100, 250),
                                  "", MP.MP_EMISSIVE_COLOR)
    op = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -500, 400, const_a=0.6, const_b=0.88)
    _wire(deep, "", op, "Alpha")
    op2 = _expr(mat, unreal.MaterialExpressionAdd, -300, 400)
    _wire(op, "", op2, "A")
    _wire(foam_c, "", op2, "B")
    op3 = _expr(mat, unreal.MaterialExpressionSaturate, -150, 400)
    _wire(op2, "", op3, "")
    mel.connect_material_property(op3, "", MP.MP_OPACITY)
    mel.connect_material_property(_expr(mat, unreal.MaterialExpressionConstant, -150, 500, r=0.05), "", MP.MP_ROUGHNESS)
    mel.connect_material_property(_expr(mat, unreal.MaterialExpressionConstant, -150, 550, r=0.6), "", MP.MP_SPECULAR)
    mel.recompile_material(mat)
    eal.save_asset(MAT_WATER, only_if_is_dirty=False)


def build_fall_material(path, colour, streak_speed, density, glow):
    """Falling water: two streak layers panned down the ribbon (UV v runs down the fall), soft at the ribbon's
    sides (sin(pi u)) and faded by vertex alpha at its end. Two-sided translucent."""
    mat = _fresh_material(path)
    _translucent(mat, True)
    MP = unreal.MaterialProperty
    s1 = _panned_tex(mat, T_STREAKS, 1.0, 0.5, 0.0, -streak_speed, -700, 0)
    s2 = _panned_tex(mat, T_STREAKS, 1.6, 0.8, 0.0, -streak_speed * 1.45, -700, 200)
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


def build_water_materials():
    build_water_material()
    build_fall_material(MAT_FALL, FALL_BLUE, 1.1, 0.35, 0.3)
    build_fall_material(MAT_FALL_FOAM, (0.85, 0.95, 1.0), 1.6, -0.25, 0.45)


# ---------------------------------------------------------------- mesh assets
def to_buffers(verts, uvs, tris, cols=None):
    buf = unreal.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [unreal.Vector(x, y, z) for x, y, z in verts]
    buf.uv0 = [unreal.Vector2D(u, v) for u, v in uvs]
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
    top_v, top_uv, top_t, edge, top_c = build_top()
    EDGE[:] = edge
    wall_v, wall_uv, wall_t, wall_c = build_wall(edge)
    dm = unreal.DynamicMesh()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(top_v, top_uv, top_t, top_c), 0)
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(wall_v, wall_uv, wall_t, wall_c), 1)
    terrain = write_mesh(dm, TERRAIN_ASSET, [("Ground", MAT_GROUND), ("Cliff", MAT_CLIFF)], True)
    log("terrain: %d verts, %d tris" % (len(top_v) + len(wall_v), len(top_t) + len(wall_t)))

    dm = unreal.DynamicMesh()
    build_water_materials()
    for mid, parts in sorted(build_water(edge).items()):
        unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(*parts), mid)
    water = write_mesh(dm, WATER_ASSET, WATER_MATS, False)
    return terrain, water


# ---------------------------------------------------------------- rocks
_rock_cache = {}


def stone(i):
    if i not in _rock_cache:
        m = unreal.load_asset(STONE_MESH.format(i))
        b = m.get_bounding_box()
        _rock_cache[i] = (m, b.min, b.max)
    return _rock_cache[i]


BIG = [1, 2, 3]
SMALL = [4, 5, 6, 7]


def place_stone(idx, label, pos, rot, scale, collide=True):
    m, mn, mx = stone(idx)
    centre = unreal.Vector((mn.x + mx.x) * 0.5, (mn.y + mx.y) * 0.5, (mn.z + mx.z) * 0.5) * scale
    off = unreal.MathLibrary.greater_greater_vector_rotator(centre, rot)
    a = actor_sub.spawn_actor_from_object(m, unreal.Vector(*pos) - off, rot)
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    a.set_actor_label(label)
    a.set_folder_path(FOLDER + ("/Rocks" if collide else "/Pebbles"))
    smc = a.static_mesh_component
    smc.set_material(0, unreal.load_asset(MAT_ROCK))
    smc.set_editor_property("use_default_collision", False)
    smc.set_collision_profile_name("BlockAll" if collide else "NoCollision")
    return a


def rock_band(n, depth_range, scale_range, tilt, protrude, gap):
    th = rng.uniform(0, TAU)
    end = th + TAU - 0.05
    while th < end:
        idx = rng.choice(BIG)
        _, mn, mx = stone(idx)
        s = rng.uniform(*scale_range)
        half_w = max(mx.x - mn.x, mx.y - mn.y) * 0.5 * s
        j = int(((th - THETA0) % TAU) / TAU * NA) % NA
        if mouth_falloff(j, 16.0) < 0.01:
            depth = rng.uniform(*depth_range)
            x, y = wall_point(j, level_at(depth))
            ox, oy = warp(*wall_ring_offset(depth), -depth)
            dx, dy = x - ox, y - oy
            r = math.hypot(dx, dy) or 1.0
            inset = half_w * (1.0 - protrude)
            place_stone(idx, "DesertIsland_Rock_%02d" % n, (x - dx / r * inset, y - dy / r * inset, -depth),
                        unreal.Rotator(roll=rng.uniform(-tilt, tilt), pitch=rng.uniform(-tilt, tilt),
                                       yaw=rng.uniform(0, 360)), s)
            n += 1
        th += 2.0 * half_w * gap / ellipse_r(th % TAU)
    return n


def place_rocks():
    n = rock_band(0, (1050.0, 1350.0), (0.7, 1.05), 20, 0.5, 1.5)
    n = rock_band(n, (1600.0, 2100.0), (0.9, 1.3), 30, 0.55, 1.4)
    for k in range(9):   # hanging under the island, upside down
        th = TAU * (k + rng.uniform(0.15, 0.85)) / 9
        j = int(th / TAU * NA) % NA
        if mouth_falloff(j, 14.0) > 0.01:
            continue
        depth = rng.uniform(2200.0, 3000.0)
        x, y = wall_point(j, level_at(depth))
        ox, oy = warp(*wall_ring_offset(depth), -depth)
        f = rng.uniform(0.35, 0.7)
        place_stone(rng.choice(BIG), "DesertIsland_Rock_%02d" % n, (lerp(ox, x, f), lerp(oy, y, f), -depth - 120.0),
                    unreal.Rotator(roll=rng.uniform(-20, 20), pitch=180.0 + rng.uniform(-20, 20),
                                   yaw=rng.uniform(0, 360)), rng.uniform(1.0, 1.5))
        n += 1
    return n


def scatter_stones():
    """Small stones on the lake shore and the creek banks (decoration, no collision)."""
    prng = random.Random(SEED + 2000)
    n = 0

    def drop(x, y, idx, s):
        nonlocal n
        h, _ = top_sample(x, y, min(1.0, math.hypot(x / HALF_X, y / HALF_Y)))
        place_stone(idx, "DesertIsland_Stone_%03d" % n, (x, y, h + 3.0 * s),
                    unreal.Rotator(roll=prng.uniform(-8, 8), pitch=prng.uniform(-8, 8), yaw=prng.uniform(0, 360)),
                    s, collide=False)
        n += 1

    for k in range(16):   # lake shore
        a = prng.uniform(0, TAU)
        rr = LAKE_R * (1.0 + lake_shape(a)) * prng.uniform(0.95, 1.25)
        x, y = LAKE_C[0] + math.cos(a) * rr, LAKE_C[1] + math.sin(a) * rr
        if (creek_near(x, y) or (1e9, 0))[0] < CREEK_HW * 1.6:
            continue
        drop(x, y, prng.choice(SMALL), prng.uniform(0.8, 1.8))
    i = 0
    while i < I_MOUTH - 4:   # creek banks
        x, y = CREEK_PTS[i]
        a, b = CREEK_PTS[i], CREEK_PTS[i + 1]
        fx, fy = b[0] - a[0], b[1] - a[1]
        fl = math.hypot(fx, fy) or 1.0
        side = prng.choice([-1.0, 1.0])
        o = side * creek_hw(CREEK_S[i]) * prng.uniform(1.05, 1.5)
        px, py = x - fy / fl * o, y + fx / fl * o
        if lake_dn(px, py) > 1.3:
            drop(px, py, prng.choice(SMALL), prng.uniform(0.7, 1.6))
        i += prng.randint(3, 7)
    return n


# ---------------------------------------------------------------- main
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    build_rock_material()
    terrain, water = build_terrain_assets()
    a = actor_sub.spawn_actor_from_object(terrain, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_actor_label("DesertIsland_Terrain")
    a.set_folder_path(FOLDER)
    w = actor_sub.spawn_actor_from_object(water, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    w.set_actor_label("DesertIsland_Water")
    w.set_folder_path(FOLDER)
    wc = w.static_mesh_component
    wc.set_editor_property("use_default_collision", False)
    wc.set_collision_profile_name("NoCollision")
    wc.set_editor_property("cast_shadow", False)
    log("placed %d rocks, %d stones" % (place_rocks(), scatter_stones()))


if not globals().get("NO_BUILD"):
    build()
