"""
Builds a floating rock island (artboard Artboard/styles_06.jpg) in the CURRENTLY OPEN level:
terrain and the rock mass it floats on, nothing else (no ruins, plants or lights).

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file).
Re-running replaces what an earlier run made: actors in the outliner folder FloatingIsland are deleted,
and the terrain mesh asset is overwritten in place.

What it makes:
  - /Game/PAB/Meshes/FloatingIsland/SM_FloatingIsland_Terrain: one procedural mesh, about 40 m (X) x 30 m (Y),
    top surface at z ~ 0 centred on the world origin. Slot 0 "Ground" is the walkable top, slot 1 "Cliff" is the
    wall and the tapering underside. The outline is uneven: wobble, eroded bites, and deep V-cracks that run
    down the cliff face as crevices. Two long cracks (one with a branch) are cut into the top surface.
    Collision: complex as simple.
  - Kobo_Nature rocks embedded along the cliff (two bands) and hanging under the island, leaving the crevices open.
  - Dirt paths painted into the ground's vertex colours (PATHS: dock -> bridge -> ruin tower door, a branch through
    the arcade; DIRT_PATCHES: around the campfire), drawn by /Game/PAB/Materials/Island/M_IslandTerrain (a copy of
    Dreamscape M_Terrain_Mesh with a vertex colour blend: 1-R = dirt, 1-G = pebbly stone ground), plus pebbles
    scattered along them. The path coordinates follow the hand-placed props, so update them if those move.
"""
import math
import random

import unreal

SEED = 6
HALF_X = 2000.0         # cm, half length along X (40 m)
HALF_Y = 1500.0         # cm, half width along Y (30 m)
NA = 360                # angular segments
NR = 80                 # top-surface rings
FOLDER = "FloatingIsland"
ASSET_DIR = "/Game/PAB/Meshes/FloatingIsland"
ASSET_NAME = "SM_FloatingIsland_Terrain"
MAT_GROUND_SRC = "/Game/DreamscapeSeries/SharedResources/Materials/Terrain/M_Terrain_Mesh"
MAT_GROUND = "/Game/PAB/Materials/Island/M_IslandTerrain_v2"   # copy of the above + vertex colour tint/dirt/pebbles
MAT_CLIFF_SRC = "/Game/Kobo_Nature/Materials/M-Instances/MI-Rocks/MI-Rock-08"
MAT_CLIFF_MASTER_SRC = "/Game/Kobo_Nature/Materials/M-Master/M-Rock"
MAT_CLIFF_MASTER = "/Game/PAB/Materials/Island/M_IslandCliff_v2"   # copy of M-Rock + vertex colour moss/darkening
MAT_CLIFF = "/Game/PAB/Materials/Island/MI_IslandCliff_v2"         # MI-Rock-08's settings on that master
ROCK_DIR = "/Game/Kobo_Nature/Meshes/SM-Rocks/SM-Rock-{:02d}"

eal = unreal.EditorAssetLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)
TAU = 2.0 * math.pi


def log(msg):
    unreal.log_warning("[PAB island] " + str(msg))


# ---------------------------------------------------------------- noise helpers
class Waves:
    """Sum of randomly oriented sine waves: smooth, tileable-free 2D noise, roughly in [-1, 1]."""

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


def periodic(harmonics):
    """Random periodic function of the angle: list of (k, amplitude, phase)."""
    terms = [(k, a, rng.uniform(0, TAU)) for k, a in harmonics]
    return lambda th: sum(a * math.sin(k * th + p) for k, a, p in terms)


def smoothstep(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------- outline
outline_wobble = periodic([(2, 0.05), (3, 0.04), (5, 0.03), (7, 0.02), (11, 0.012), (17, 0.008), (29, 0.005)])

# (angle deg, half-width left deg, half-width right deg, depth cm, sharpness):
# sharpness 1 = V crack, 3+ = U-shaped / flat-bottomed eroded bite. Depth is cut from the outline radius.
# Angles: 0 = +X, 90 = +Y. The domain warp further down bends the straight cuts into jagged, curving cracks.
NOTCHES = [
    (84.0, 2.6, 4.2, 860.0, 1.0),     # main crack mouth (+Y side), continues as a groove across the top
    (-18.0, 2.0, 3.4, 580.0, 1.0),    # side crack (+X/-Y), groove on top
    (150.0, 3.0, 5.5, 400.0, 1.2),
    (205.0, 2.6, 1.6, 470.0, 1.0),
    (248.0, 5.0, 8.0, 280.0, 4.0),    # broken-off chunk
    (300.0, 1.4, 2.6, 400.0, 1.0),
    (40.0, 8.0, 5.0, 250.0, 5.0),     # broken-off chunk
    (118.0, 1.2, 2.0, 320.0, 1.0),
    (178.0, 9.0, 6.0, 210.0, 6.0),    # wide shallow erosion
    (333.0, 3.0, 5.0, 330.0, 2.5),
    (12.0, 1.0, 1.8, 260.0, 1.0),
    (228.0, 1.8, 1.0, 280.0, 1.0),
]
for _ in range(14):  # small random bites and chips
    NOTCHES.append((rng.uniform(0, 360), rng.uniform(1.0, 4.0), rng.uniform(1.0, 4.0),
                    rng.uniform(60.0, 190.0), rng.choice([1.0, 2.0, 4.0, 6.0])))


def ellipse_r(th):
    c, s = math.cos(th), math.sin(th)
    return 1.0 / math.sqrt((c / HALF_X) ** 2 + (s / HALF_Y) ** 2)


def notch_cut(th):
    cut = 0.0
    for deg, hwl, hwr, depth, sharp in NOTCHES:
        d = math.degrees(th) - deg
        d = (d + 180.0) % 360.0 - 180.0
        hw = hwl if d < 0 else hwr
        if abs(d) < hw:
            cut = max(cut, depth * (1.0 - (abs(d) / hw) ** sharp))
    return cut


THETA = [TAU * j / NA for j in range(NA)]
R_BASE = [ellipse_r(t) * (1.0 + outline_wobble(t)) for t in THETA]   # outline without the notches
# High-frequency jitter on the cut depth gives the crack walls broken, stepped edges.
cut_jitter = periodic([(61, 0.10), (97, 0.08), (143, 0.06)])
CUT = [notch_cut(t) * (1.0 + cut_jitter(t)) for t in THETA]
R_EDGE = [R_BASE[j] - CUT[j] for j in range(NA)]


# ---------------------------------------------------------------- cracks on the top surface
def crack_path(theta_deg, length, start_out=60.0, wiggle=16.0, bend=0.0, start=None, heading=None):
    """Polyline of (x, y, s/length) from the outline at theta inward (or from a given start point)."""
    if start is None:
        th = math.radians(theta_deg)
        j = int(round(theta_deg % 360 / 360.0 * NA)) % NA
        r = R_EDGE[j] + start_out
        x, y = r * math.cos(th), r * math.sin(th)
        heading = th + math.pi
    else:
        x, y = start
    pts = [(x, y, 0.0)]
    step = 90.0
    n = int(length / step)
    for i in range(1, n + 1):
        heading += math.radians(rng.uniform(-wiggle, wiggle)) + math.radians(bend)
        x += math.cos(heading) * step
        y += math.sin(heading) * step
        pts.append((x, y, i / n))
    return pts


CRACKS = []  # (polyline, width0 cm, depth0 cm)
main = crack_path(84.0, 1500.0, bend=-1.2)
CRACKS.append((main, 150.0, 260.0))
CRACKS.append((crack_path(-18.0, 950.0, bend=1.5), 110.0, 190.0))
bx, by, _ = main[len(main) // 2]
CRACKS.append((crack_path(0, 650.0, start=(bx, by), heading=math.radians(200.0)), 60.0, 100.0))


def crack_depth(x, y):
    best = 0.0
    for pts, w0, d0 in CRACKS:
        for (ax, ay, sa), (bx_, by_, sb) in zip(pts, pts[1:]):
            dx, dy = bx_ - ax, by_ - ay
            ll = dx * dx + dy * dy
            t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / ll))
            px, py = ax + dx * t, ay + dy * t
            dist = math.hypot(x - px, y - py)
            s = sa + (sb - sa) * t
            w = w0 * (1.0 - s) ** 0.7 + 12.0
            if dist < w:
                depth = d0 * (1.0 - s) + 25.0
                best = max(best, depth * (1.0 - dist / w) ** 1.4)
    return best


# ---------------------------------------------------------------- domain warp
# Every vertex is pushed sideways by smooth noise, so the radial cuts become jagged, curving cracks
# and the outline loses its "pie slice" look. Top and wall use the same warp, so they stay joined.
# Keep amplitude * 2pi / wavelength well under 1, or triangles fold over.
warp_big_x, warp_big_y = Waves(8, 1700.0, 3200.0), Waves(8, 1700.0, 3200.0)
warp_small_x, warp_small_y = Waves(8, 380.0, 650.0), Waves(8, 380.0, 650.0)


def _raw_warp(x, y, z=0.0):
    fz = 1.0 + 0.00015 * -min(z, 0.0)     # warp drifts a little with depth, so crevices don't run plumb
    wx = 170.0 * warp_big_x(x, y + z * 0.3) + 22.0 * warp_small_x(x, y)
    wy = 170.0 * warp_big_y(x + z * 0.3, y) + 22.0 * warp_small_y(x, y)
    return x + wx * fz, y + wy * fz


# Fit: scale and recentre so the walkable outline spans exactly 2*HALF_X by 2*HALF_Y around the origin.
_edge = [_raw_warp(R_EDGE[j] * math.cos(THETA[j]), R_EDGE[j] * math.sin(THETA[j])) for j in range(NA)]
_x0, _x1 = min(p[0] for p in _edge), max(p[0] for p in _edge)
_y0, _y1 = min(p[1] for p in _edge), max(p[1] for p in _edge)
FIT = ((_x0 + _x1) * 0.5, (_y0 + _y1) * 0.5, 2 * HALF_X / (_x1 - _x0), 2 * HALF_Y / (_y1 - _y0))


def warp(x, y, z=0.0):
    wx, wy = _raw_warp(x, y, z)
    cx, cy, sx, sy = FIT
    return (wx - cx) * sx, (wy - cy) * sy


# ---------------------------------------------------------------- mesh buffers
top_noise = Waves(10, 900.0, 3000.0)
top_detail = Waves(8, 250.0, 600.0)


# ---------------------------------------------------------------- painted dirt paths (vertex colours)
# World coordinates (cm). They follow the hand-placed props in L_CustomCastle: the dock on the +X edge, the
# lampposts, the bridge over the main crack (yaw 20, ends ~(513, 523) and ~(107, 377)), and the ruin built by
# build_island_ruin.py (tower door ~(-276, -729), first arcade arch ~(-810, -830)); gameplay north is -Y.
# Vertex colour on the ground: R = 1 - dirt, G = 1 - pebbles (white = untouched grass).
path_rng = random.Random(SEED + 1000)          # own RNG, so the island shape and rocks don't change
path_edge_noise = Waves(8, 250.0, 700.0, path_rng)
pebble_noise = Waves(8, 120.0, 320.0, path_rng)
PATHS = [  # (polyline, half width cm)
    ([(1600, 85), (1420, 105), (1180, 170), (930, 255), (720, 360), (590, 455), (513, 523)], 115.0),  # dock -> bridge
    ([(107, 377), (-40, 320), (-200, 170), (-310, -60), (-330, -320), (-300, -560), (-276, -760)], 105.0),  # -> tower
    ([(-330, -330), (-520, -520), (-700, -640), (-790, -760), (-830, -900)], 75.0),  # branch through the arcade
]
DIRT_PATCHES = [  # (centre, radius cm): bare earth around the campfire
    ((-840.0, 680.0), 300.0),
]
WORN_PATCHES = [  # (centre, radius cm, strength): trodden, half-bare ground where people stop or turn
    ((1620.0, 70.0), 300.0, 0.6),     # dock landing
    ((560.0, 540.0), 230.0, 0.5),     # bridge, east end
    ((80.0, 360.0), 240.0, 0.5),      # bridge, west end
    ((-330.0, -330.0), 220.0, 0.45),  # path fork
    ((-280.0, -700.0), 260.0, 0.55),  # tower door
    ((-840.0, 680.0), 480.0, 0.35),   # around the campfire
]

# Ground vertex colour B = grass tint: 0.5 = as painted, lower = darker/mossier, higher = lighter/dryer.
# The material maps it to DARK_GRASS ... 1 ... LIGHT_GRASS (see ensure_ground_material).
grass_patch_noise = Waves(8, 500.0, 1500.0, path_rng)
grass_detail_noise = Waves(6, 160.0, 380.0, path_rng)
MOSS_SPOTS = []  # (x, y, radius, strength): darker, mossy grass; filled from the level by gather_moss_spots()


def gather_moss_spots():
    """Darker grass under trees and bushes and around rocks, crystals and the ruin, read from the open level."""
    MOSS_SPOTS[:] = []
    for a in actor_sub.get_all_level_actors():
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        folder = str(a.get_folder_path())
        if folder.startswith(FOLDER):
            continue
        sm = a.static_mesh_component.static_mesh
        name = sm.get_name() if sm else ""
        o, e = a.get_actor_bounds(False)
        if abs(o.x) > 2300 or abs(o.y) > 1800 or o.z < -300:
            continue
        foot = max(e.x, e.y)
        if "Tree" in name:
            MOSS_SPOTS.append((o.x, o.y, foot * 1.5 + 150, 0.38))
        elif "Bush" in name:
            MOSS_SPOTS.append((o.x, o.y, foot * 1.6 + 60, 0.28))
        elif "Rock" in name or "rock" in name or "crystal" in name.lower():
            MOSS_SPOTS.append((o.x, o.y, foot * 1.4 + 120, 0.3))
        elif folder.startswith("IslandRuin") and foot > 120 and "Paving" not in folder and "Ivy" not in folder:
            MOSS_SPOTS.append((o.x, o.y, foot * 1.2 + 90, 0.22))


def grass_tint(x, y, t):
    b = 0.5 + 0.2 * grass_patch_noise(x, y) + 0.07 * grass_detail_noise(x, y)
    for sx, sy, rad, strength in MOSS_SPOTS:
        d = math.hypot(x - sx, y - sy)
        if d < rad:
            b -= strength * (1.0 - smoothstep(rad * 0.35, rad, d))
    b -= 0.2 * smoothstep(0.86, 1.0, t)          # mossy, shaded rim along the island edge
    return min(0.95, max(0.04, b))


def _seg_dist(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(px - ax - dx * t, py - ay - dy * t)


def path_paint(x, y):
    """(dirt, pebbles) in [0, 1] for a ground point; edges wobble with noise so the path isn't a clean ribbon."""
    dirt = 0.0
    wob = 1.0 + 0.35 * path_edge_noise(x, y)
    for pts, hw in PATHS:
        d = min(_seg_dist(x, y, *a, *b) for a, b in zip(pts, pts[1:]))
        w = hw * wob
        dirt = max(dirt, 1.0 - smoothstep(w * 0.55, w, d))
    for (cx, cy), rad in DIRT_PATCHES:
        d = math.hypot(x - cx, y - cy)
        w = rad * (1.0 + 0.3 * path_edge_noise(x * 1.3, y * 1.3))
        dirt = max(dirt, 1.0 - smoothstep(w * 0.45, w, d))
    pebbles = dirt * smoothstep(0.0, 0.6, pebble_noise(x, y)) * 0.85
    # worn patches: blotchy, never fully bare (grass shows through), no pebbles
    for (cx, cy), rad, strength in WORN_PATCHES:
        d = math.hypot(x - cx, y - cy)
        if d < rad * 1.3:
            w = rad * (1.0 + 0.35 * path_edge_noise(x * 1.7 + 900.0, y * 1.7))
            blotch = 0.55 + 0.45 * smoothstep(-0.4, 0.5, grass_detail_noise(x * 1.4, y * 1.4))
            dirt = max(dirt, strength * blotch * (1.0 - smoothstep(w * 0.2, w, d)))
    return dirt, pebbles


def top_height(x, y, t):
    h = 18.0 * top_noise(x, y) + 5.0 * top_detail(x, y)
    h -= 55.0 * smoothstep(0.86, 1.0, t) ** 1.5      # rounded, eroded lip
    return h - crack_depth(x, y)


def paint_colour(x, y, t=0.0):
    dirt, peb = path_paint(x, y)
    return (1.0 - dirt, 1.0 - peb, grass_tint(x, y, t))


def build_top():
    verts, uvs, tris, cols = [], [], [], []
    h0 = top_height(0, 0, 0)
    wx, wy = warp(0.0, 0.0)
    verts.append((wx, wy, h0))
    uvs.append((wx / 400.0, wy / 400.0))
    cols.append(paint_colour(wx, wy))
    for i in range(1, NR + 1):
        t = 1.0 - (1.0 - i / NR) ** 1.25
        for j in range(NA):
            r = t * R_EDGE[j]
            x, y = r * math.cos(THETA[j]), r * math.sin(THETA[j])
            z = top_height(x, y, t)
            wx, wy = warp(x, y)
            verts.append((wx, wy, z))
            uvs.append((wx / 400.0, wy / 400.0))
            cols.append(paint_colour(wx, wy, t))

    def vid(i, j):
        return 1 + (i - 1) * NA + (j % NA)

    for j in range(NA):
        tris.append((0, vid(1, j + 1), vid(1, j)))
    for i in range(1, NR):
        for j in range(NA):
            a, b, c, d = vid(i, j), vid(i, j + 1), vid(i + 1, j + 1), vid(i + 1, j)
            tris.append((a, c, b))
            tris.append((a, d, c))
    edge = [verts[vid(NR, j)] for j in range(NA)]
    return verts, uvs, tris, edge, cols


# Cliff profile: (depth below the lip in cm, radius scale, how much of the notch cut survives, noise amplitude cm)
PROFILE = [
    (0, 1.00, 1.00, 0), (35, 1.02, 1.00, 10), (120, 1.025, 1.00, 30), (300, 1.015, 1.00, 50),
    (520, 0.995, 0.97, 65), (750, 0.96, 0.92, 75), (1000, 0.90, 0.84, 80), (1250, 0.82, 0.72, 85),
    (1500, 0.72, 0.56, 85), (1750, 0.61, 0.42, 85), (2000, 0.49, 0.30, 80), (2250, 0.37, 0.20, 70),
    (2480, 0.26, 0.11, 55), (2680, 0.16, 0.04, 40), (2840, 0.07, 0.0, 20),
]
TIP_DEPTH = 2960.0
lobes = periodic([(2, 0.22), (3, 0.20), (4, 0.10), (7, 0.05)])
wall_noise = Waves(12, 300.0, 1100.0)


def wall_ring_offset(depth):
    """The underside drifts sideways as it goes down, so the tip is not under the centre."""
    f = depth / TIP_DEPTH
    return (-260.0 * f * f, 140.0 * f * f)


def wall_point(j, level):
    """Position of the cliff vertex at angle index j and profile level (also used to place rocks)."""
    depth, scale, keep, amp = level
    th = THETA[j]
    f = depth / TIP_DEPTH
    lobe = max(-0.6, lobes(th) * smoothstep(0.2, 0.7, f))
    r = (R_BASE[j] - CUT[j] * keep) * scale * (1.0 + lobe)
    # mostly vertical streaks (column-like cliff blocks), a little horizontal strata
    n = wall_noise(th * 1800.0, depth * 0.45) + 0.35 * wall_noise(depth * 0.9 + 5000.0, th * 900.0)
    r += amp * n
    ox, oy = wall_ring_offset(depth)
    return warp(r * math.cos(th) + ox, r * math.sin(th) + oy, -depth)


# Cliff vertex colour: R = 1 - moss, G = 1 - darkening (see ensure_cliff_material).
cliff_moss_noise = Waves(8, 250.0, 900.0, path_rng)
cliff_dark_noise = Waves(8, 400.0, 1400.0, path_rng)


def cliff_colour(j, depth, th):
    f = depth / TIP_DEPTH
    lip = (1.0 - smoothstep(40.0, 300.0, depth)) * (0.55 + 0.45 * smoothstep(-0.5, 0.4, cliff_moss_noise(th * 900.0, 77.0)))
    patches = smoothstep(0.05, 0.6, cliff_moss_noise(th * 1800.0, depth * 0.7)) * (1.0 - smoothstep(500, 1900, depth))
    moss = min(0.9, 0.8 * lip + 0.6 * patches)                          # moss creeping over the edge, and in patches
    crevice = min(1.0, CUT[j] / 400.0) * (0.5 + 0.5 * smoothstep(0.0, 300.0, depth))
    dark = 0.15 + 0.35 * smoothstep(-0.2, 0.7, cliff_dark_noise(th * 1500.0, depth)) + 0.3 * smoothstep(0.4, 0.95, f)
    dark = min(0.85, dark + 0.4 * crevice)
    return (1.0 - moss, 1.0 - dark, 1.0)


def build_wall(edge):
    verts, uvs, tris, cols = [], [], [], []
    perim = sum(R_BASE) / NA * TAU
    rows = []
    for li, level in enumerate(PROFILE):
        row = []
        for j in range(NA):
            if li == 0:
                x, y, z = edge[j]
            else:
                x, y = wall_point(j, level)
                z = min(edge[j][2], 0.0) - level[0] + 25.0 * wall_noise(x * 0.7, y * 0.7)
            row.append(len(verts))
            verts.append((x, y, z))
            uvs.append((j / NA * perim / 500.0, z / 500.0))
            cols.append(cliff_colour(j, level[0], THETA[j]))
        rows.append(row)
    ox, oy = warp(*wall_ring_offset(TIP_DEPTH), -TIP_DEPTH)
    tip = len(verts)
    verts.append((ox, oy, -TIP_DEPTH))
    uvs.append((0.0, -TIP_DEPTH / 500.0))
    cols.append((1.0, 0.3, 1.0))
    for k in range(len(rows) - 1):
        up, lo = rows[k], rows[k + 1]
        for j in range(NA):
            a, b, c, d = up[j], up[(j + 1) % NA], lo[(j + 1) % NA], lo[j]
            tris.append((a, c, b))
            tris.append((a, d, c))
    last = rows[-1]
    for j in range(NA):
        tris.append((last[j], tip, last[(j + 1) % NA]))
    return verts, uvs, tris, cols


EDGE_Z = []   # z of the walkable lip per angle index, filled by build_terrain_asset (used to place rocks)


def to_buffers(verts, uvs, tris, cols=None):
    buf = unreal.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [unreal.Vector(x, y, z) for x, y, z in verts]
    buf.uv0 = [unreal.Vector2D(u, v) for u, v in uvs]
    buf.triangles = [unreal.IntVector(a, b, c) for a, b, c in tris]
    cols = cols or [(1.0, 1.0, 1.0)] * len(verts)
    buf.vertex_colors = [unreal.LinearColor(r, g, b, 1.0) for r, g, b in cols]
    return buf


# Materials are built once per version; a graph change means a new version number (a new asset), so the mesh
# never points at a half-built material. Earlier versions are deleted once nothing uses them.
DARK_GRASS = (0.42, 0.58, 0.48)      # vertex colour B = 0
LIGHT_GRASS = (1.28, 1.2, 0.74)      # vertex colour B = 1
MOSS_TINT = (0.45, 0.9, 0.32)        # multiplies the cliff rock colour where it's mossy
CLIFF_DARKEN = 0.4                   # cliff rock colour at full darkening
OLD_MATERIALS = ["/Game/PAB/Materials/Island/M_IslandTerrain", "/Game/PAB/Materials/Island/MI_IslandCliff_v1",
                 "/Game/PAB/Materials/Island/M_IslandCliff_v1"]
mel = unreal.MaterialEditingLibrary


def _expr(mat, cls, x, y, **props):
    e = mel.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def _const3(mat, rgb, x, y):
    return _expr(mat, unreal.MaterialExpressionConstant3Vector, x, y, constant=unreal.LinearColor(*rgb, 1.0))


def _wire(src, src_out, dst, dst_in):
    mel.connect_material_expressions(src, src_out, dst, dst_in)


def ensure_ground_material():
    """Copy of the Dreamscape mesh-terrain material with vertex-colour blends in front of its outputs:
    B tints the grass (0 = DARK_GRASS, 0.5 = unchanged, 1 = LIGHT_GRASS), then 1 - R lerps to its dirt textures
    (paths, worn ground) and 1 - G to its stone-ground textures (pebbly patches)."""
    if eal.does_asset_exist(MAT_GROUND):
        return unreal.load_asset(MAT_GROUND)
    eal.duplicate_asset(MAT_GROUND_SRC, MAT_GROUND)
    mat = unreal.load_asset(MAT_GROUND)
    samples = {str(e.get_editor_property("parameter_name")): e for e in mel.get_material_expressions(mat)
               if isinstance(e, unreal.MaterialExpressionTextureSampleParameter2D)}
    vc = _expr(mat, unreal.MaterialExpressionVertexColor, -1400, 900)
    masks = {}
    for ch, ypos in (("R", 900), ("G", 1000)):
        inv = _expr(mat, unreal.MaterialExpressionOneMinus, -1200, ypos)
        _wire(vc, ch, inv, "")
        masks[ch] = inv
    # grass tint from B: lerp(DARK, 1, sat(2B)) * lerp(1, LIGHT, sat(2B - 1))
    b2 = _expr(mat, unreal.MaterialExpressionMultiply, -1200, 1150, const_b=2.0)
    _wire(vc, "B", b2, "A")
    s1 = _expr(mat, unreal.MaterialExpressionSaturate, -1000, 1150)
    _wire(b2, "", s1, "")
    b2m1 = _expr(mat, unreal.MaterialExpressionSubtract, -1000, 1250, const_b=1.0)
    _wire(b2, "", b2m1, "A")
    s2 = _expr(mat, unreal.MaterialExpressionSaturate, -850, 1250)
    _wire(b2m1, "", s2, "")
    la = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -700, 1100)
    _wire(_const3(mat, DARK_GRASS, -900, 1000), "", la, "A")
    _wire(_const3(mat, (1.0, 1.0, 1.0), -900, 1060), "", la, "B")
    _wire(s1, "", la, "Alpha")
    lb = _expr(mat, unreal.MaterialExpressionLinearInterpolate, -700, 1250)
    _wire(_const3(mat, (1.0, 1.0, 1.0), -900, 1320), "", lb, "A")
    _wire(_const3(mat, LIGHT_GRASS, -900, 1380), "", lb, "B")
    _wire(s2, "", lb, "Alpha")
    tint = _expr(mat, unreal.MaterialExpressionMultiply, -500, 1150)
    _wire(la, "", tint, "A")
    _wire(lb, "", tint, "B")

    MP = unreal.MaterialProperty
    for i, (prop, dirt, stone, out) in enumerate([
            (MP.MP_BASE_COLOR, "dirt_tex_macro", "stone_tex_macro", "RGB"),
            (MP.MP_ROUGHNESS, "dirt_tex_rough", "stone_tex_rough", "R"),
            (MP.MP_NORMAL, "dirt_tex_nrm", "stone_tex_nrm", "RGB")]):
        old = mel.get_material_property_input_node(mat, prop)
        old_out = mel.get_material_property_input_node_output_name(mat, prop)
        if prop == MP.MP_BASE_COLOR:
            tinted = _expr(mat, unreal.MaterialExpressionMultiply, 150, -100)
            _wire(old, old_out, tinted, "A")
            _wire(tint, "", tinted, "B")
            old, old_out = tinted, ""
        l1 = _expr(mat, unreal.MaterialExpressionLinearInterpolate, 300, i * 250)
        _wire(old, old_out, l1, "A")
        _wire(samples[dirt], out, l1, "B")
        _wire(masks["R"], "", l1, "Alpha")
        l2 = _expr(mat, unreal.MaterialExpressionLinearInterpolate, 500, i * 250)
        _wire(l1, "", l2, "A")
        _wire(samples[stone], out, l2, "B")
        _wire(masks["G"], "", l2, "Alpha")
        mel.connect_material_property(l2, "", prop)
    mel.recompile_material(mat)
    eal.save_asset(MAT_GROUND, only_if_is_dirty=False)
    log("created " + MAT_GROUND)
    return mat


def ensure_cliff_material():
    """Copy of the Kobo rock master with moss (1 - R: base colour * MOSS_TINT) and darkening (1 - G) from vertex
    colours, and an instance of it carrying MI-Rock-08's settings. Returns the instance."""
    if eal.does_asset_exist(MAT_CLIFF):
        return unreal.load_asset(MAT_CLIFF)
    if not eal.does_asset_exist(MAT_CLIFF_MASTER):
        eal.duplicate_asset(MAT_CLIFF_MASTER_SRC, MAT_CLIFF_MASTER)
        mat = unreal.load_asset(MAT_CLIFF_MASTER)
        MP = unreal.MaterialProperty
        old = mel.get_material_property_input_node(mat, MP.MP_BASE_COLOR)
        old_out = mel.get_material_property_input_node_output_name(mat, MP.MP_BASE_COLOR)
        vc = _expr(mat, unreal.MaterialExpressionVertexColor, -600, 600)
        moss_amt = _expr(mat, unreal.MaterialExpressionOneMinus, -400, 600)
        _wire(vc, "R", moss_amt, "")
        dark_amt = _expr(mat, unreal.MaterialExpressionOneMinus, -400, 700)
        _wire(vc, "G", dark_amt, "")
        mossy = _expr(mat, unreal.MaterialExpressionMultiply, -200, 450)
        _wire(old, old_out, mossy, "A")
        _wire(_const3(mat, MOSS_TINT, -400, 450), "", mossy, "B")
        l = _expr(mat, unreal.MaterialExpressionLinearInterpolate, 0, 450)
        _wire(old, old_out, l, "A")
        _wire(mossy, "", l, "B")
        _wire(moss_amt, "", l, "Alpha")
        dk = _expr(mat, unreal.MaterialExpressionLinearInterpolate, 0, 650, const_a=1.0, const_b=CLIFF_DARKEN)
        _wire(dark_amt, "", dk, "Alpha")
        out = _expr(mat, unreal.MaterialExpressionMultiply, 200, 500)
        _wire(l, "", out, "A")
        _wire(dk, "", out, "B")
        mel.connect_material_property(out, "", MP.MP_BASE_COLOR)
        # the Kobo master also glows a little with its own colour (Emissive Intensity), which dominates at night:
        # give the glow the same moss tint and darkening
        e_old = mel.get_material_property_input_node(mat, MP.MP_EMISSIVE_COLOR)
        if e_old is not None:
            e_out = mel.get_material_property_input_node_output_name(mat, MP.MP_EMISSIVE_COLOR)
            e_moss = _expr(mat, unreal.MaterialExpressionMultiply, -200, 850)
            _wire(e_old, e_out, e_moss, "A")
            _wire(_const3(mat, MOSS_TINT, -400, 850), "", e_moss, "B")
            el = _expr(mat, unreal.MaterialExpressionLinearInterpolate, 0, 850)
            _wire(e_old, e_out, el, "A")
            _wire(e_moss, "", el, "B")
            _wire(moss_amt, "", el, "Alpha")
            e_final = _expr(mat, unreal.MaterialExpressionMultiply, 200, 850)
            _wire(el, "", e_final, "A")
            _wire(dk, "", e_final, "B")
            mel.connect_material_property(e_final, "", MP.MP_EMISSIVE_COLOR)
        mel.recompile_material(mat)
        eal.save_asset(MAT_CLIFF_MASTER, only_if_is_dirty=False)
    eal.duplicate_asset(MAT_CLIFF_SRC, MAT_CLIFF)
    mi = unreal.load_asset(MAT_CLIFF)
    mel.set_material_instance_parent(mi, unreal.load_asset(MAT_CLIFF_MASTER))
    eal.save_asset(MAT_CLIFF, only_if_is_dirty=False)
    log("created " + MAT_CLIFF)
    return mi


def delete_old_materials():
    for path in OLD_MATERIALS:
        if eal.does_asset_exist(path):
            try:
                eal.delete_asset(path)
                log("deleted unused " + path)
            except Exception as exc:     # still referenced somewhere: leave it
                log("kept %s (%s)" % (path, exc))


def build_terrain_asset():
    ensure_ground_material()
    ensure_cliff_material()
    gather_moss_spots()
    top_v, top_uv, top_t, edge, top_c = build_top()
    EDGE_Z[:] = [p[2] for p in edge]
    wall_v, wall_uv, wall_t, wall_c = build_wall(edge)
    dm = unreal.DynamicMesh()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(top_v, top_uv, top_t, top_c), 0)
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(wall_v, wall_uv, wall_t, wall_c), 1)
    unreal.GeometryScript_Normals.recompute_normals(dm, unreal.GeometryScriptCalculateNormalsOptions())
    # The index order above is counter-clockwise in a right-handed frame; UE is left-handed, so flip once.
    unreal.GeometryScript_Normals.flip_normals(dm)

    path = ASSET_DIR + "/" + ASSET_NAME
    if eal.does_asset_exist(path):
        sm = unreal.load_asset(path)
        opts = unreal.GeometryScriptCopyMeshToAssetOptions()
        opts.enable_recompute_normals = False
        opts.enable_recompute_tangents = True
        opts.replace_materials = False
        unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            dm, sm, opts, unreal.GeometryScriptMeshWriteLOD())
    else:
        opts = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_recompute_normals = False
        opts.enable_recompute_tangents = True
        opts.enable_collision = False
        sm, _ = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, path, opts)

    sm.static_materials = [
        unreal.StaticMaterial(material_interface=unreal.load_asset(MAT_GROUND), material_slot_name="Ground"),
        unreal.StaticMaterial(material_interface=unreal.load_asset(MAT_CLIFF), material_slot_name="Cliff"),
    ]
    body = sm.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_asset(path, only_if_is_dirty=False)
    delete_old_materials()
    log("terrain: %d verts, %d tris" % (len(top_v) + len(wall_v), len(top_t) + len(wall_t)))
    return sm


# ---------------------------------------------------------------- rocks
_rock_cache = {}


def rock(i):
    if i not in _rock_cache:
        m = unreal.load_asset(ROCK_DIR.format(i))
        b = m.get_bounding_box()
        _rock_cache[i] = (m, b.min, b.max)
    return _rock_cache[i]


BLOCKY = [1, 4, 5, 7, 8, 10, 11, 12, 13, 14]   # chunky cliff blocks
SPIRES = [2, 3, 6, 9]                           # tall pieces, hung upside down under the island


def near_notch(th, margin_deg):
    """True near a deep crack or bite, so rocks don't plug the crevices running down the cliff."""
    for deg, hwl, hwr, depth, sharp in NOTCHES:
        if depth < 220.0:
            continue
        d = (math.degrees(th) - deg + 180.0) % 360.0 - 180.0
        if -hwl - margin_deg < d < hwr + margin_deg:
            return True
    return False


def level_at(depth):
    """Interpolated PROFILE level for an arbitrary depth."""
    for a, b in zip(PROFILE, PROFILE[1:]):
        if a[0] <= depth <= b[0]:
            t = (depth - a[0]) / (b[0] - a[0])
            return tuple(a[k] + (b[k] - a[k]) * t for k in range(4))
    return PROFILE[-1]


def place_rock(idx, n, pos, yaw, pitch, roll, scale, anchor):
    """anchor: 'center' puts the bounds centre at pos, 'top' puts the bounds top (after rotation) at pos."""
    m, mn, mx = rock(idx)
    rot = unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)
    centre_local = unreal.Vector((mn.x + mx.x) * 0.5, (mn.y + mx.y) * 0.5, (mn.z + mx.z) * 0.5) * scale
    centre_off = unreal.MathLibrary.greater_greater_vector_rotator(centre_local, rot)
    loc = unreal.Vector(pos[0], pos[1], pos[2]) - centre_off
    if anchor == "top":
        # half height along world Z after rotation (approx. by the rotated local Z extent)
        half = (mx.z - mn.z) * 0.5 * scale * abs(math.cos(math.radians(pitch)) * math.cos(math.radians(roll)))
        loc.z -= half
    a = actor_sub.spawn_actor_from_object(m, loc, rot)
    a.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    a.set_actor_label("FloatingIsland_Rock_%02d" % n)
    a.set_folder_path(FOLDER + "/Rocks")
    a.static_mesh_component.set_collision_profile_name("BlockAll")
    return a


def rock_band(n, depth_range, scale_range, tilt, protrude, notch_margin, top_below_edge=None, gap=0.85):
    """Ring of rocks around the cliff at a depth band. protrude: fraction of the rock's half width that sticks
    out of the wall. top_below_edge: (min, max) cm, puts each rock's top that far under the walkable lip."""
    th0 = rng.uniform(0, TAU)
    th = th0
    while th < th0 + TAU - 0.05:
        idx = rng.choice(BLOCKY)
        _, mn, mx = rock(idx)
        s = rng.uniform(*scale_range)
        half_w = max(mx.x - mn.x, mx.y - mn.y) * 0.5 * s
        half_h = (mx.z - mn.z) * 0.5 * s
        j = int((th % TAU) / TAU * NA) % NA
        if not near_notch(th % TAU, notch_margin):
            if top_below_edge:
                ztop = min(EDGE_Z[j], 0.0) - rng.uniform(*top_below_edge)
                depth = -(ztop - half_h)
            else:
                depth = rng.uniform(*depth_range)
            x, y = wall_point(j, level_at(min(depth, PROFILE[-1][0])))
            ox, oy = warp(*wall_ring_offset(depth), -depth)
            dx, dy = x - ox, y - oy
            r = math.hypot(dx, dy) or 1.0
            inset = half_w * (1.0 - protrude)
            px, py = x - dx / r * inset, y - dy / r * inset
            place_rock(idx, n, (px, py, -depth), rng.uniform(0, 360), rng.uniform(-tilt, tilt),
                       rng.uniform(-tilt, tilt), s, "center")
            n += 1
        th += 2.0 * half_w * gap / ellipse_r(th % TAU)
    return n


def place_rocks():
    n = 0
    # Band 1: blocks right under the lip; their tops stay below the walkable edge.
    n = rock_band(n, None, (0.9, 1.35), 8, 0.45, 2.0, top_below_edge=(40.0, 110.0), gap=0.9)
    # Band 2: mid cliff, bigger blocks
    n = rock_band(n, (750.0, 1150.0), (1.3, 1.8), 18, 0.5, 1.0, gap=1.1)
    # Band 3: the bulging underside
    n = rock_band(n, (1450.0, 1900.0), (1.4, 2.0), 25, 0.55, 0.0, gap=1.25)
    # Hanging spires: upside down, their base sunk into the underside, pointing down.
    for k in range(11):
        th = TAU * (k + rng.uniform(0.1, 0.9)) / 11
        j = int(th / TAU * NA) % NA
        depth = rng.uniform(1400.0, 2500.0)
        x, y = wall_point(j, level_at(depth))
        ox, oy = warp(*wall_ring_offset(depth), -depth)
        inset = rng.uniform(0.3, 0.7)
        px, py = ox + (x - ox) * inset, oy + (y - oy) * inset
        s = rng.uniform(1.5, 2.4)
        place_rock(rng.choice(SPIRES), n, (px, py, -depth + 300.0), rng.uniform(0, 360),
                   180.0 + rng.uniform(-14, 14), rng.uniform(-14, 14), s, "top")
        n += 1
    return n


# ---------------------------------------------------------------- pebbles along the painted paths
PEBBLES = [  # (mesh, scale range)
    ("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/SM_Stone_Pebble_1", (0.5, 1.1)),
    ("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/SM_Stone_Pebble_2", (0.6, 1.3)),
    ("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/SM_Stone_Pebble_3", (0.6, 1.3)),
    ("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/SM_Stone_Small_1", (0.22, 0.4)),
    ("/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/SM_Stone_Small_4", (0.22, 0.4)),
]
SCATTER_PILE = "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Rocks_and_Stones/Meshes/SM_Stone_ScatterPile_1"


def terrain_z(x, y):
    """Height of the island terrain itself (None over a gap, or where a prop like the bridge is on top)."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    hit = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, 1500.0), unreal.Vector(x, y, -1500.0),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    t = hit.to_tuple()
    actor = t[9]
    if not t[0] or actor is None or actor.get_actor_label() != "FloatingIsland_Terrain":
        return None
    return t[4].z


def scatter_pebbles():
    prng = random.Random(SEED + 2000)
    n = 0

    def drop(x, y, mesh_path, s):
        nonlocal n
        z = terrain_z(x, y)
        if z is None:
            return
        a = actor_sub.spawn_actor_from_object(unreal.load_asset(mesh_path), unreal.Vector(x, y, z - 4.0 * s),
                                              unreal.Rotator(roll=prng.uniform(-10, 10), pitch=prng.uniform(-10, 10),
                                                             yaw=prng.uniform(0, 360)))
        a.set_actor_scale3d(unreal.Vector(s, s, s))
        a.set_actor_label("FloatingIsland_Pebble_%03d" % n)
        a.set_folder_path(FOLDER + "/Pebbles")
        a.static_mesh_component.set_collision_profile_name("NoCollision")
        n += 1

    for pts, hw in PATHS:
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            seg = math.hypot(bx - ax, by - ay)
            nx, ny = -(by - ay) / seg, (bx - ax) / seg
            d = prng.uniform(0, 80)
            while d < seg:
                t = d / seg
                # mostly near the edges of the path (kicked aside), some in the middle
                across = prng.choice([-1, 1]) * hw * prng.uniform(0.55, 1.15) if prng.random() < 0.7 \
                    else prng.uniform(-0.4, 0.4) * hw
                x, y = ax + (bx - ax) * t + nx * across, ay + (by - ay) * t + ny * across
                mesh_path, (s0, s1) = prng.choice(PEBBLES)
                drop(x, y, mesh_path, prng.uniform(s0, s1))
                if prng.random() < 0.06:
                    drop(x + prng.uniform(-60, 60), y + prng.uniform(-60, 60), SCATTER_PILE, prng.uniform(0.9, 1.4))
                d += prng.uniform(70.0, 170.0)
    for (cx, cy), rad in DIRT_PATCHES:   # a loose ring of stones around the campfire
        for _ in range(14):
            a = prng.uniform(0, TAU)
            r = rad * prng.uniform(0.45, 0.95)
            mesh_path, (s0, s1) = prng.choice(PEBBLES)
            drop(cx + math.cos(a) * r, cy + math.sin(a) * r, mesh_path, prng.uniform(s0, s1))
    return n


# ---------------------------------------------------------------- main
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    sm = build_terrain_asset()
    a = actor_sub.spawn_actor_from_object(sm, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    a.set_actor_label("FloatingIsland_Terrain")
    a.set_folder_path(FOLDER)
    count = place_rocks()
    log("placed %d rocks" % count)
    log("placed %d pebbles" % scatter_pebbles())
    return count


if not globals().get("NO_BUILD"):   # exec with NO_BUILD=True to only load the shape data (other scripts use it)
    build()
