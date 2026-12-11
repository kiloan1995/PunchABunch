"""
Scatters rocks on and around the crystal castle island (artboard Artboard/styles_07.jpg) in the CURRENTLY OPEN level
(L_CrystalCastle), after build_crystal_island.py and build_crystal_gate.py.

In the artboard the island's lip is broken up by chunky, moss-topped boulders, loose chunks float just off the
edge and below it, and rock spires rise out of the mist all around. Here, with the island's rocks (SM_cliff_01..03,
MI_CrystalRock_*):
  - Rim: clusters of 1-3 boulders straddling the outline, half sunk, at irregular gaps. Kept clear of the waterfall
    mouth (it has its own lip rocks) and the back pillars. Collision on (they stand on the walkable top).
  - Floating: chunks 4-20 m off the rim: a flat moss-topped slab, mostly with a narrower upside-down rock hanging
    under it (the point), sometimes with small fragments drifting beside it. Near the front (camera side, +Y) they stay well below the lip so they never cover the plateau.
  - Spires: tall, stretched rocks rising from below the island 45-95 m out, fading into the fog, often with
    shorter ones leaning against them. Sometimes a small chunk floats above one.
Floating rocks and spires have no collision. Nothing goes into the gate's bounds (plus a margin).

Run in the open editor (exec over MCP or Tools > Execute Python Script). Re-running replaces what an earlier run made
(outliner folder CrystalRocks).
"""
import math
import random

import unreal

HERE = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/"
island = {"unreal": unreal, "NO_BUILD": True, "__file__": HERE + "build_crystal_island.py"}
exec(compile(open(HERE + "build_crystal_island.py", encoding="utf-8").read(), HERE + "build_crystal_island.py", "exec"),
     island)

SEED = 31
FOLDER = "CrystalRocks"
TAU = 2.0 * math.pi

RIM_CLUSTERS = 15              # boulder clusters along the rim
RIM_WIDTH = (120.0, 340.0)     # cm, boulder width
RIM_INSET = 0.3                # fraction of the width a rim boulder sits inside the outline
RIM_SKIP_MOUTH_DEG = 22.0      # no rim boulders this close to the waterfall mouth
RIM_SKIP_PILLAR_DEG = 9.0      # ... or to a back pillar

FLOAT_COUNT = 12
FLOAT_OUT = (400.0, 2000.0)    # cm beyond the rim
FLOAT_WIDTH = (180.0, 520.0)
FLOAT_Z = (-1800.0, 250.0)     # bounds centre height (the plateau is at ~0)
FRONT_Y = 500.0                # south of this (towards the camera) floating rocks stay below FRONT_MAX_Z
FRONT_MAX_Z = -900.0
FLOAT_SKIP_MOUTH_DEG = 18.0    # keeps them out of the waterfall

SPIRE_COUNT = 16
SPIRE_DIST = (4500.0, 9500.0)  # cm from the island's centre
SPIRE_WIDTH = (350.0, 900.0)
SPIRE_TOP = (-1400.0, 1500.0)  # top height
SPIRE_FOOT = -4500.0           # where the spires start (deep in the fog)

GATE_MARGIN = 450.0            # cm kept clear around the gate's bounds
MIN_GAP = 150.0                # cm between floating rocks / spires

eal = unreal.EditorAssetLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)


def log(msg):
    unreal.log_warning("[PAB crystal rocks] " + str(msg))


def rock_dims(idx):
    _, mn, mx = island["rock"](idx)
    return mx.x - mn.x, mx.y - mn.y, mx.z - mn.z


def place(idx, label, centre, rot, scale, stretch_z=1.0, collide=False, sub=""):
    """Spawns rock idx with its bounds centre at `centre`; returns (actor, world box (x0, y0, z0, x1, y1, z1))."""
    m, mn, mx = island["rock"](idx)
    sv = unreal.Vector(scale, scale, scale * stretch_z)
    c = unreal.Vector((mn.x + mx.x) * 0.5 * sv.x, (mn.y + mx.y) * 0.5 * sv.y, (mn.z + mx.z) * 0.5 * sv.z)
    off = unreal.MathLibrary.greater_greater_vector_rotator(c, rot)
    a = actor_sub.spawn_actor_from_object(m, unreal.Vector(*centre) - off, rot)
    a.set_actor_scale3d(sv)
    a.set_actor_label("CrystalRocks_" + label)
    a.set_folder_path(FOLDER + ("/" + sub if sub else ""))
    smc = a.static_mesh_component
    smc.set_material(0, unreal.load_asset(island["MI_ROCK"].format(idx)))
    smc.set_editor_property("use_default_collision", False)
    smc.set_collision_profile_name("BlockAll" if collide else "NoCollision")
    o, e = a.get_actor_bounds(False)
    return a, (o.x - e.x, o.y - e.y, o.z - e.z, o.x + e.x, o.y + e.y, o.z + e.z)


def lerp_(a, b, t):
    return a + (b - a) * t


def boxes_overlap(a, b, margin=0.0):
    return all(a[k] - margin < b[k + 3] and b[k] - margin < a[k + 3] for k in range(3))


def angle_diff(a, b):
    return abs(math.atan2(math.sin(a - b), math.cos(a - b)))


def rand_rot(tilt):
    return unreal.Rotator(roll=rng.uniform(-tilt, tilt), pitch=rng.uniform(-tilt, tilt), yaw=rng.uniform(0, 360))


# ---------------------------------------------------------------- the island's outline
RIM = [island["edge_xy"](j) for j in range(island["NA"])]
RIM_ANG = [math.atan2(y, x) for x, y in RIM]
MOUTH_ANG = math.atan2(island["MOUTH"][1], island["MOUTH"][0])
PILLAR_ANGS = []


def rim_at(ang):
    """(x, y, outward unit vector) of the rim point closest in direction to `ang`."""
    j = min(range(len(RIM)), key=lambda i: angle_diff(RIM_ANG[i], ang))
    x, y = RIM[j]
    r = math.hypot(x, y)
    return x, y, (x / r, y / r)


def rim_radius(ang):
    x, y, _ = rim_at(ang)
    return math.hypot(x, y)


def find_existing():
    """The gate's bounds and the back pillars' directions, read from the level."""
    gate = None
    for a in actor_sub.get_all_level_actors():
        fp = str(a.get_folder_path())
        o, e = a.get_actor_bounds(False)
        if fp == "CrystalGate":
            b = (o.x - e.x, o.y - e.y, o.z - e.z, o.x + e.x, o.y + e.y, o.z + e.z)
            gate = b if gate is None else tuple(min(gate[k], b[k]) if k < 3 else max(gate[k], b[k]) for k in range(6))
        elif fp == island["FOLDER"] + "/Pillars":
            PILLAR_ANGS.append(math.atan2(o.y, o.x))
    return gate


# ---------------------------------------------------------------- rim boulders
def place_rim(n_clusters):
    n = 0
    base = rng.uniform(0, TAU)
    for k in range(n_clusters):
        ang = base + TAU * (k + rng.uniform(-0.3, 0.3)) / n_clusters
        if angle_diff(ang, MOUTH_ANG) < math.radians(RIM_SKIP_MOUTH_DEG):
            continue
        if any(angle_diff(ang, p) < math.radians(RIM_SKIP_PILLAR_DEG) for p in PILLAR_ANGS):
            continue
        size = rng.choice((1, 2, 2, 3))
        for i in range(size):
            # the first boulder is the biggest; the others lean against it along the rim
            a2 = ang + (0.0 if i == 0 else rng.choice((-1, 1)) * rng.uniform(0.6, 1.1) * 260.0 / rim_radius(ang))
            x, y, (ox, oy) = rim_at(a2)
            w = rng.uniform(*RIM_WIDTH) * (1.0 if i == 0 else rng.uniform(0.45, 0.7))
            idx = 3 if rng.random() < 0.6 else 2
            dx, dy, dz = rock_dims(idx)
            s = w / max(dx, dy)
            stretch = rng.uniform(0.7, 1.15)
            h_rock = dz * s * stretch
            ix, iy = x - ox * w * RIM_INSET, y - oy * w * RIM_INSET
            h, _ = island["top_sample"](ix, iy, 0.97)
            sink = rng.uniform(0.3, 0.5)    # fraction of the rock's height below the ground
            place(idx, "Rim_%02d" % n, (ix, iy, h + h_rock * (0.5 - sink)), rand_rot(10), s, stretch,
                  collide=True, sub="Rim")
            n += 1
    return n


# ---------------------------------------------------------------- floating chunks
def place_floating(count, keep_out):
    n = 0
    tries = 0
    boxes = []
    while n < count and tries < count * 40:
        tries += 1
        ang = rng.uniform(0, TAU)
        if angle_diff(ang, MOUTH_ANG) < math.radians(FLOAT_SKIP_MOUTH_DEG):
            continue
        x, y, (ox, oy) = rim_at(ang)
        out = rng.uniform(*FLOAT_OUT)
        cx, cy = x + ox * out, y + oy * out
        z = rng.uniform(*FLOAT_Z)
        if cy > FRONT_Y:
            z = min(z, FRONT_MAX_Z - rng.uniform(0.0, 700.0))
        w = rng.uniform(*FLOAT_WIDTH)
        # rough footprint before spawning: the slab, the hanging point below it and its fragments
        est = (cx - w * 1.2, cy - w * 1.2, z - w * 1.6, cx + w * 1.2, cy + w * 1.2, z + w * 0.6)
        if any(boxes_overlap(est, b, GATE_MARGIN if b is keep_out else MIN_GAP) for b in boxes + [keep_out] if b):
            continue
        idx = rng.choice((2, 3, 3))
        dx, dy, dz = rock_dims(idx)
        s = w / max(dx, dy)
        st1 = rng.uniform(0.35, 0.55)       # a flat-ish slab with the moss on top
        top_h = dz * s * st1
        _, b1 = place(idx, "Float_%02d" % n, (cx, cy, z), rand_rot(14), s, st1, sub="Floating")
        b2 = b1
        if rng.random() < 0.7:
            # the hanging point: an upside-down rock, much narrower and longer, off-centre and leaning
            idx2 = rng.choice((1, 2))
            dx2, dy2, dz2 = rock_dims(idx2)
            w2 = w * rng.uniform(0.35, 0.6)
            s2 = w2 / max(dx2, dy2)
            st2 = rng.uniform(0.5, 0.9)
            h2 = dz2 * s2 * st2
            r2 = unreal.Rotator(roll=180.0 + rng.uniform(-18, 18), pitch=rng.uniform(-18, 18), yaw=rng.uniform(0, 360))
            _, b2 = place(idx2, "Float_%02d_Under" % n,
                          (cx + rng.uniform(-0.2, 0.2) * w, cy + rng.uniform(-0.2, 0.2) * w,
                           z - top_h * 0.3 - h2 * 0.45), r2, s2, st2, sub="Floating")
        for f in range(rng.choice((0, 0, 1, 2))):   # small fragments drifting beside it
            fa = rng.uniform(0, TAU)
            fw = w * rng.uniform(0.15, 0.3)
            fd = w * rng.uniform(0.75, 1.1)
            place(3, "Float_%02d_Bit%d" % (n, f), (cx + math.cos(fa) * fd, cy + math.sin(fa) * fd,
                                                  z + rng.uniform(-0.6, 0.3) * w),
                  rand_rot(35), fw / max(rock_dims(3)[:2]), rng.uniform(0.5, 0.9), sub="Floating")
        boxes.append(tuple(min(b1[k], b2[k]) if k < 3 else max(b1[k], b2[k]) for k in range(6)))
        n += 1
    return n, boxes


# ---------------------------------------------------------------- distant spires
def place_spires(count, keep_out, taken):
    n = 0
    tries = 0
    boxes = list(taken)
    while n < count and tries < count * 40:
        tries += 1
        ang = TAU * (n + rng.uniform(0.0, 1.0)) / count
        dist = rng.uniform(*SPIRE_DIST)
        cx, cy = math.cos(ang) * dist * 1.15, math.sin(ang) * dist   # the island is wider in X: so is the ring
        w = rng.uniform(*SPIRE_WIDTH)
        top = rng.uniform(*SPIRE_TOP)
        est = (cx - w * 1.1, cy - w * 1.1, SPIRE_FOOT, cx + w * 1.1, cy + w * 1.1, top)   # with its side spires
        if any(boxes_overlap(est, b, GATE_MARGIN if b is keep_out else MIN_GAP) for b in boxes + [keep_out] if b):
            continue
        idx = 1 if rng.random() < 0.6 else 2
        dx, dy, dz = rock_dims(idx)
        s = w / max(dx, dy)
        height = top - SPIRE_FOOT
        stretch = max(1.0, height / (dz * s))
        _, b = place(idx, "Spire_%02d" % n, (cx, cy, top - height * 0.5), rand_rot(3), s, stretch, sub="Spires")
        boxes.append(b)
        for m in range(rng.choice((0, 1, 1, 2))):   # shorter spires leaning against it
            ma = rng.uniform(0, TAU)
            mw = w * rng.uniform(0.4, 0.7)
            mtop = lerp_(SPIRE_FOOT, top, rng.uniform(0.6, 0.85))
            mh = mtop - SPIRE_FOOT
            ms = mw / max(dx, dy)
            place(idx, "Spire_%02d_Side%d" % (n, m), (cx + math.cos(ma) * (w + mw) * 0.4,
                                                    cy + math.sin(ma) * (w + mw) * 0.4, mtop - mh * 0.5),
                  rand_rot(6), ms, max(1.0, mh / (dz * ms)), sub="Spires")
        if rng.random() < 0.35:   # a small chunk hovering above the spire
            idx3 = 3
            w3 = w * rng.uniform(0.35, 0.55)
            s3 = w3 / max(rock_dims(idx3)[:2])
            place(idx3, "Spire_%02d_Chunk" % n, (cx + rng.uniform(-0.2, 0.2) * w, cy + rng.uniform(-0.2, 0.2) * w,
                                                  top + w3 * rng.uniform(0.6, 1.1)), rand_rot(20), s3, 0.6,
                  sub="Spires")
        n += 1
    return n


# ---------------------------------------------------------------- main
def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    PILLAR_ANGS[:] = []
    gate = find_existing()
    n_rim = place_rim(RIM_CLUSTERS)
    n_float, float_boxes = place_floating(FLOAT_COUNT, gate)
    n_spire = place_spires(SPIRE_COUNT, gate, float_boxes)
    log("placed %d rim boulders, %d floating chunks, %d spires" % (n_rim, n_float, n_spire))
    return n_rim, n_float, n_spire


if not globals().get("NO_BUILD"):
    build()
