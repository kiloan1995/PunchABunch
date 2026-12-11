"""
The floating roof gate from Artboard/styles_07.jpg, built from Asian_Village pieces in the CURRENTLY OPEN level
(L_CrystalCastle), after build_crystal_island.py.

In the artboard a post-less, torii-like gate floats beside the island: two long tiled roof wings whose outer ends
sweep up, a small two-tier roof in the middle with a round golden medallion under it, curved beams carrying it,
red lanterns and banners hanging below. The wings are not in line: seen from above the gate is a slight L, its wings
turning towards the island. Here:
  - wings: SM_roof_canopy_01, each on its own curved beam (SM_roof_border_05, upturned ends) with a lower beam
    (SM_wooden_beam_curved_01), the outer ends tilted up. The left wing turns BEND_L degrees towards the island,
    the right one BEND_R degrees (the L, opening towards the island).
  - the corner: a two-tier roof cap (SM_tower_top_03) on an ornate block, a golden medallion in front
    (SM_column_decoration_01 turned to face the island) and a lantern pendant below
  - SM_lantern_01 on SM_lantern_rope_01 under each wing, each with a warm point light; SM_flag_banner_02 at both ends
  - roof tiles tinted the artboard's dusky mauve (MI_CrystalRoof, a child of the pack's MI_roof_01_Inst: its
    hue_color is an overlay blend on the green tiles)

Placement: the gate hovers beyond the north rim, over open air: nothing (no terrain, cliff rock or pillar) is
beneath it. check_clearance() tests every piece's footprint against the island's outline (plus a margin for the
rocks on the cliff) and against every rock and pillar, and logs any overlap. Everything has no collision.

Run in the open editor (exec over MCP or Tools > Execute Python Script). Re-running replaces what an earlier run made
(outliner folder CrystalGate).
"""
import math

import unreal

HERE = "C:/Arbeit/repos games/PunchABunch/Scripts/Content/"
island = {"unreal": unreal, "NO_BUILD": True, "__file__": HERE + "build_crystal_island.py"}
exec(compile(open(HERE + "build_crystal_island.py", encoding="utf-8").read(), HERE + "build_crystal_island.py", "exec"),
     island)

FOLDER = "CrystalGate"
MAT_DIR = "/Game/PAB/Materials/CrystalIsland"
B = "/Game/Asian_Village/meshes/building/"
P = "/Game/Asian_Village/meshes/props/"
ROOF_MI_PARENT = "/Game/Asian_Village/materials/building_materials/base_materials/MI_roof_01_Inst"
ROOF_MI = MAT_DIR + "/MI_CrystalRoof"
ROOF_HUE = (0.95, 0.15, 0.72)         # overlay blend on the green tile texture (0.5 grey = unchanged): turns it dusky mauve

GATE_SCALE = 3.0                      # overall size: ~36 m from wing tip to wing tip
GATE_X = 250.0                        # world X of the corner (centre piece)
GATE_OUT = 1225.0                     # cm from the north rim (outwards) to the corner: the closest with nothing beneath
GATE_Z = 500.0                        # beam height (world Z; the plateau is at ~0)
BEND_L = 8.0                          # degrees the left (west) wing turns towards the island
BEND_R = 30.0                         # degrees the right (east) wing turns towards the island: the slight L
CLEAR_MARGIN = 250.0                  # cm beyond the rim that still counts as "over the island" (rocks on the cliff)

# intensity, attenuation radius, colour (scaled with GATE_SCALE)
LANTERN_LIGHT = (8.0, 420.0, (1.0, 0.5, 0.24))

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def log(msg):
    unreal.log_warning("[PAB crystal gate] " + str(msg))


def roof_material():
    if eal.does_asset_exist(ROOF_MI):
        mi = unreal.load_asset(ROOF_MI)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            ROOF_MI.rsplit("/", 1)[1], MAT_DIR, unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, unreal.load_asset(ROOF_MI_PARENT))
    mel.set_material_instance_vector_parameter_value(mi, "hue_color", unreal.LinearColor(*ROOF_HUE, 1.0))
    mel.update_material_instance(mi)
    eal.save_asset(ROOF_MI, only_if_is_dirty=False)
    return mi


class Frame:
    """A local frame of the gate (cm before GATE_SCALE): +X along the wing, +Y towards the island, Z up."""

    def __init__(self, origin, yaw_deg):
        self.o = origin
        self.yaw = yaw_deg
        a = math.radians(yaw_deg)
        self.ax = (math.cos(a), math.sin(a))
        self.ay = (-math.sin(a), math.cos(a))

    def world(self, x, y, z):
        s = GATE_SCALE
        return unreal.Vector(self.o[0] + (self.ax[0] * x + self.ay[0] * y) * s,
                             self.o[1] + (self.ax[1] * x + self.ay[1] * y) * s, self.o[2] + z * s)


SPAWNED = []


def place(frame, mesh_path, label, centre, rot=(0.0, 0.0, 0.0), scale=(1.0, 1.0, 1.0), roof=None):
    """Spawns the mesh with its bounds centre at `centre` (frame cm); rot = (pitch, yaw, roll) in the frame."""
    m = unreal.load_asset(mesh_path)
    b = m.get_bounding_box()
    sv = unreal.Vector(*(c * GATE_SCALE for c in scale))
    local_c = unreal.Vector((b.min.x + b.max.x) * 0.5 * sv.x, (b.min.y + b.max.y) * 0.5 * sv.y,
                            (b.min.z + b.max.z) * 0.5 * sv.z)
    r = unreal.Rotator(pitch=rot[0], yaw=rot[1] + frame.yaw, roll=rot[2])
    off = unreal.MathLibrary.greater_greater_vector_rotator(local_c, r)
    a = actor_sub.spawn_actor_from_object(m, frame.world(*centre) - off, r)
    a.set_actor_scale3d(sv)
    a.set_actor_label("CrystalGate_" + label)
    a.set_folder_path(FOLDER)
    c = a.static_mesh_component
    c.set_editor_property("use_default_collision", False)
    c.set_collision_profile_name("NoCollision")
    if roof is not None:
        for i, sm in enumerate(m.static_materials):
            if sm.material_interface and sm.material_interface.get_name() == "MI_roof_01_Inst":
                c.set_material(i, roof)
    SPAWNED.append(a)
    return a


def lantern(frame, label, x, y, z_top, rope_links):
    """A lantern hanging on `rope_links` rope pieces (76 cm each) from z_top, with a warm light."""
    z = z_top
    for k in range(rope_links):
        place(frame, P + "SM_lantern_rope_01", "%s_Rope%d" % (label, k), (x, y, z - 38.0))
        z -= 72.0
    place(frame, P + "SM_lantern_01", label, (x, y, z - 44.0))
    inten, radius, col = LANTERN_LIGHT
    pl = actor_sub.spawn_actor_from_class(unreal.PointLight, frame.world(x, y, z - 50.0))
    pl.set_actor_label("CrystalGate_%s_Light" % label)
    pl.set_folder_path(FOLDER)
    c = pl.point_light_component
    c.set_editor_property("intensity", inten * GATE_SCALE * GATE_SCALE)
    c.set_editor_property("attenuation_radius", radius * GATE_SCALE)
    c.set_editor_property("light_color", unreal.Color(r=int(255 * col[0]), g=int(255 * col[1]),
                                                      b=int(255 * col[2]), a=255))
    c.set_editor_property("cast_shadows", False)
    c.set_editor_property("source_radius", 15.0 * GATE_SCALE)


def rim_point(x_target):
    """The north rim's point closest to world X x_target."""
    best = None
    for j in range(island["NA"]):
        ex, ey = island["edge_xy"](j)
        if ey < 0 and (best is None or abs(ex - x_target) < abs(best[0] - x_target)):
            best = (ex, ey)
    return best


def wing(side, frame, roof):
    """One wing in its own frame: the corner at the frame's origin, the wing along +X (right) or -X (left)."""
    n = "R" if side > 0 else "L"
    place(frame, B + "SM_roof_border_05", "Beam" + n, (side * 310.0, 0.0, 0.0), scale=(0.5, 1.4, 1.2))
    place(frame, B + "SM_wooden_beam_curved_01", "BeamLower" + n, (side * 300.0, 0.0, -95.0), scale=(0.75, 1.2, 1.0))
    place(frame, B + "SM_roof_canopy_01", "Wing" + n, (side * 330.0, 0.0, 120.0),
          rot=(side * 6.0, 0.0, 0.0), scale=(0.36, 0.42, 0.42), roof=roof)
    for i, x in enumerate((230.0, 470.0)):
        lantern(frame, "Lantern%s%d" % (n, i), side * x, 0.0, -85.0 if i == 0 else -30.0, 2 if i == 0 else 1)
    place(frame, P + "SM_flag_banner_02", "Banner" + n, (side * 600.0, 0.0, -170.0),
          rot=(0.0, 0.0 if side > 0 else 180.0, 0.0), scale=(0.75, 0.75, 0.75))


def lerp(a, b, t):
    return a + (b - a) * t


def check_clearance():
    """Logs every gate piece whose footprint lies over the island (outline + CLEAR_MARGIN) or over a rock/pillar."""
    rim = [island["edge_xy"](j) for j in range(island["NA"])]
    rim_angles = [math.atan2(y, x) for x, y in rim]

    def over_island(x, y):
        a = math.atan2(y, x)
        # the outline is star-shaped around the origin: compare with the rim radius in this direction
        k = min(range(len(rim)), key=lambda i: abs(math.atan2(math.sin(rim_angles[i] - a), math.cos(rim_angles[i] - a))))
        return math.hypot(x, y) < math.hypot(*rim[k]) + CLEAR_MARGIN

    rocks = []
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(island["FOLDER"] + "/"):
            o, e = a.get_actor_bounds(False)
            rocks.append((a.get_actor_label(), o.x - e.x, o.x + e.x, o.y - e.y, o.y + e.y))
    problems = []
    for g in SPAWNED:
        # the piece's real (rotated) footprint: a 7 x 7 grid over its local bounds, in world space
        mb = g.static_mesh_component.static_mesh.get_bounding_box()
        t = g.get_actor_transform()
        pts = []
        for i in range(7):
            for k in range(7):
                lp = unreal.Vector(lerp(mb.min.x, mb.max.x, i / 6.0), lerp(mb.min.y, mb.max.y, k / 6.0), mb.min.z)
                w = unreal.MathLibrary.transform_location(t, lp)
                pts.append((w.x, w.y))
        if any(over_island(x, y) for x, y in pts):
            problems.append("%s over the island" % g.get_actor_label())
        for name, x0, x1, y0, y1 in rocks:
            if any(x0 < x < x1 and y0 < y < y1 for x, y in pts):
                problems.append("%s over %s" % (g.get_actor_label(), name))
    for p in problems:
        log("clearance: " + p)
    return problems


def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def build():
    clear_previous()
    SPAWNED[:] = []
    roof = roof_material()
    rx, ry = rim_point(GATE_X)
    corner = (GATE_X, ry - GATE_OUT, GATE_Z)

    # wings: +X east; both wings turn towards the island (+Y), the L opening towards it
    wing(-1.0, Frame(corner, -BEND_L), roof)
    wing(1.0, Frame(corner, BEND_R), roof)

    # the corner: faces halfway between the two wings
    c = Frame(corner, (BEND_R - BEND_L) * 0.5)
    place(c, B + "SM_tower_top_03", "CentreRoof", (0.0, 0.0, 215.0), scale=(0.4, 0.4, 0.4), roof=roof)
    place(c, B + "SM_column_decoration_02", "CentreBlock", (0.0, 0.0, 70.0), scale=(1.5, 1.5, 1.6))
    place(c, B + "SM_column_decoration_01", "Medallion", (0.0, 75.0, 40.0), rot=(0.0, 0.0, 90.0),
          scale=(1.9, 1.9, 0.35))
    lantern(c, "Pendant", 0.0, 0.0, -110.0, 2)

    problems = check_clearance()
    log("gate built, corner at (%.0f, %.0f, %.0f), %d pieces, %d clearance problems"
        % (corner[0], corner[1], corner[2], len(SPAWNED), len(problems)))
    return problems


if not globals().get("NO_BUILD"):
    build()
