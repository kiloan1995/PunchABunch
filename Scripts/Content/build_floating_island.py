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
MAT_GROUND = "/Game/DreamscapeSeries/SharedResources/Materials/Terrain/M_Terrain_Mesh"
MAT_CLIFF = "/Game/Kobo_Nature/Materials/M-Instances/MI-Rocks/MI-Rock-08"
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

    def __init__(self, count, wavelength_min, wavelength_max):
        self.w = []
        for _ in range(count):
            ang = rng.uniform(0, TAU)
            k = TAU / rng.uniform(wavelength_min, wavelength_max)
            self.w.append((math.cos(ang) * k, math.sin(ang) * k, rng.uniform(0, TAU)))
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


def top_height(x, y, t):
    h = 18.0 * top_noise(x, y) + 5.0 * top_detail(x, y)
    h -= 55.0 * smoothstep(0.86, 1.0, t) ** 1.5      # rounded, eroded lip
    return h - crack_depth(x, y)


def build_top():
    verts, uvs, tris = [], [], []
    h0 = top_height(0, 0, 0)
    wx, wy = warp(0.0, 0.0)
    verts.append((wx, wy, h0))
    uvs.append((wx / 400.0, wy / 400.0))
    for i in range(1, NR + 1):
        t = 1.0 - (1.0 - i / NR) ** 1.25
        for j in range(NA):
            r = t * R_EDGE[j]
            x, y = r * math.cos(THETA[j]), r * math.sin(THETA[j])
            z = top_height(x, y, t)
            wx, wy = warp(x, y)
            verts.append((wx, wy, z))
            uvs.append((wx / 400.0, wy / 400.0))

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
    return verts, uvs, tris, edge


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


def build_wall(edge):
    verts, uvs, tris = [], [], []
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
        rows.append(row)
    ox, oy = warp(*wall_ring_offset(TIP_DEPTH), -TIP_DEPTH)
    tip = len(verts)
    verts.append((ox, oy, -TIP_DEPTH))
    uvs.append((0.0, -TIP_DEPTH / 500.0))
    for k in range(len(rows) - 1):
        up, lo = rows[k], rows[k + 1]
        for j in range(NA):
            a, b, c, d = up[j], up[(j + 1) % NA], lo[(j + 1) % NA], lo[j]
            tris.append((a, c, b))
            tris.append((a, d, c))
    last = rows[-1]
    for j in range(NA):
        tris.append((last[j], tip, last[(j + 1) % NA]))
    return verts, uvs, tris


EDGE_Z = []   # z of the walkable lip per angle index, filled by build_terrain_asset (used to place rocks)


def to_buffers(verts, uvs, tris):
    buf = unreal.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [unreal.Vector(x, y, z) for x, y, z in verts]
    buf.uv0 = [unreal.Vector2D(u, v) for u, v in uvs]
    buf.triangles = [unreal.IntVector(a, b, c) for a, b, c in tris]
    return buf


def build_terrain_asset():
    top_v, top_uv, top_t, edge = build_top()
    EDGE_Z[:] = [p[2] for p in edge]
    wall_v, wall_uv, wall_t = build_wall(edge)
    dm = unreal.DynamicMesh()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(top_v, top_uv, top_t), 0)
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, to_buffers(wall_v, wall_uv, wall_t), 1)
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
    return count


if not globals().get("NO_BUILD"):   # exec with NO_BUILD=True to only load the shape data (other scripts use it)
    build()
