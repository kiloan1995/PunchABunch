"""
Makes /Game/PAB/Maps/L_CustomCastle (the hand-built floating island) playable as an arena.

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file), or headless:
  UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<copy without spaces>/setup_custom_castle_arena.py
Re-running is safe: it replaces what an earlier run made (folder Gameplay/Arena, every PlayerStart) and re-applies
the collision rules. Run it again after you move props or reshape the island (build_floating_island.py).

What it does:
  1. Map end: reads the island terrain mesh (no physics needed) and copies its walkable top - the Ground section,
     minus every triangle that dips below TOP_MIN_Z, i.e. the curved-down lip and the cracks - into an invisible
     floor mesh (/Game/PAB/Meshes/FloatingIsland/SM_CustomCastle_ArenaFloor). That floor and the bridge deck are the
     only things that block the ArenaFloor trace channel, so a rider whose centre leaves the island's top or hangs
     over a crack starts the out-of-bounds (death) timer, like the holes in the Clocktower roof. Cliff rocks, the
     dock and distant islets below no longer count as ground.
  2. Riders hover at a fixed height (UPABTuning::HoverHeight, 130): props whose top is below LOW_PROP_TOP no longer
     block riders (they fly over rubble, slabs, barrels, the bridge and the dock). The terrain never blocks riders, so
     bumps in the ground can't snag them. Taller props (walls, columns, trees, lampposts, big rocks) stay obstacles.
  3. 8 player starts on open ground, spread around the middle and facing it.
"""
import math

import unreal

MAP_PATH = "/Game/PAB/Maps/L_CustomCastle"
FLOOR_ASSET = "/Game/PAB/Meshes/FloatingIsland/SM_CustomCastle_ArenaFloor"
FOLDER = "Gameplay/Arena"
TERRAIN_MESH = "SM_FloatingIsland_Terrain"
TERRAIN_FOLDER = "FloatingIsland"

HOVER_Z = 130.0          # UPABTuning::HoverHeight
RIDER_HALF_HEIGHT = 62.0
TOP_MIN_Z = -80.0        # top triangles reaching below this are the curved-down lip or a crack: not ground
GROUND_SECTION = 0       # material section of the terrain's walkable top ("Ground"; 1 = "Cliff")
GROUND_PROPS = ("SM_bridge_floor_01",)   # props that count as ground (actor labels)
RAYS = 360
LOW_PROP_TOP = 140.0     # props lower than this are flown over
SPAWNS = 8
SPAWN_CLEARANCE = 170.0  # free space around a spawn (rider radius 48 + room to turn)
SPAWN_EDGE_MARGIN = 350.0

eal = unreal.EditorAssetLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def log(msg):
    unreal.log_warning("[PAB castle arena] " + str(msg))


def open_map():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
        world = unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
    if world is None:
        raise RuntimeError("could not load " + MAP_PATH)
    return world


def all_actors(world):
    return unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)


def find_terrain(world):
    for a in all_actors(world):
        if not str(a.get_folder_path()).startswith(TERRAIN_FOLDER):
            continue
        for comp in a.get_components_by_class(unreal.StaticMeshComponent):
            sm = comp.get_editor_property("static_mesh")
            if sm and sm.get_name() == TERRAIN_MESH:
                return comp
    raise RuntimeError("island terrain (%s in folder %s) not found" % (TERRAIN_MESH, TERRAIN_FOLDER))


def read_terrain(terrain):
    """Vertices (world space), triangles and section index per triangle of the terrain mesh."""
    dm = unreal.DynamicMesh()
    sm = terrain.get_editor_property("static_mesh")
    dm, _ = unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
        sm, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    _, positions, _ = unreal.GeometryScript_MeshQueries.get_all_vertex_positions(dm, False)
    _, triangles, _ = unreal.GeometryScript_MeshQueries.get_all_triangle_indices(dm, False)
    _, sections, has_ids = unreal.GeometryScript_Materials.get_all_triangle_material_i_ds(dm)
    if not has_ids:
        raise RuntimeError("terrain mesh has no material sections")
    xf = terrain.get_world_transform()
    verts = [xf.transform_location(v) for v in positions.convert_vector_list_to_array()]
    tris = [(t.x, t.y, t.z) for t in triangles.convert_triangle_list_to_array()]
    return verts, tris, list(sections.convert_index_list_to_array())


# ---------------------------------------------------------------- 1. map end
def split_top(verts, tris, sections):
    """Walkable top triangles, and the vertices of top triangles that were left out (lip and cracks)."""
    ground, dropped = [], set()
    for t, sec in zip(tris, sections):
        if sec != GROUND_SECTION or t[0] < 0:
            continue
        if min(verts[i].z for i in t) >= TOP_MIN_Z:
            ground.append(t)
        else:
            dropped.update(t)
    return ground, dropped


def outline_of(verts, ground):
    """Farthest walkable point in every 1 degree direction from the centre: (x, y, radius) per direction."""
    best = [0.0] * RAYS
    for t in ground:
        for i in t:
            v = verts[i]
            k = int(round(math.degrees(math.atan2(v.y, v.x)) * RAYS / 360.0)) % RAYS
            best[k] = max(best[k], math.hypot(v.x, v.y))
    for k in range(RAYS):
        if best[k] <= 0.0:
            best[k] = max(best[(k - 1) % RAYS], best[(k + 1) % RAYS])
    return [(math.cos(2.0 * math.pi * k / RAYS) * r, math.sin(2.0 * math.pi * k / RAYS) * r, r) for k, r in enumerate(best)]


def edge_radius(ring, x, y):
    k = int(round(math.degrees(math.atan2(y, x)) * RAYS / 360.0)) % RAYS
    return min(ring[(k + d) % RAYS][2] for d in (-2, -1, 0, 1, 2))


def build_floor_mesh(verts, ground):
    remap, out_v, out_t = {}, [], []
    for t in ground:
        tri = []
        for i in t:
            if i not in remap:
                remap[i] = len(out_v)
                out_v.append(verts[i])
            tri.append(remap[i])
        out_t.append(tri)
    buf = unreal.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [unreal.Vector(v.x, v.y, v.z) for v in out_v]
    buf.uv0 = [unreal.Vector2D(v.x / 1000.0, v.y / 1000.0) for v in out_v]
    buf.triangles = [unreal.IntVector(a, b, c) for a, b, c in out_t]
    dm = unreal.DynamicMesh()
    unreal.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, buf, 0)  # same winding as the terrain: faces up
    unreal.GeometryScript_Normals.recompute_normals(dm, unreal.GeometryScriptCalculateNormalsOptions())

    if eal.does_asset_exist(FLOOR_ASSET):
        sm = unreal.load_asset(FLOOR_ASSET)
        opts = unreal.GeometryScriptCopyMeshToAssetOptions()
        opts.enable_recompute_normals = False
        opts.enable_recompute_tangents = False
        unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm, sm, opts, unreal.GeometryScriptMeshWriteLOD())
    else:
        opts = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_recompute_normals = False
        opts.enable_recompute_tangents = False
        opts.enable_collision = False
        sm, _ = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, FLOOR_ASSET, opts)
    body = sm.get_editor_property("body_setup")
    if body:
        # The rider's out-of-bounds trace uses simple collision: let the exact surface (complex) count as simple.
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_asset(FLOOR_ASSET, only_if_is_dirty=False)
    log("floor mesh: %d triangles" % len(out_t))
    return sm


def place_floor(sm):
    actor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
    actor.set_actor_label("ArenaFloor")
    actor.set_folder_path(FOLDER)
    comp = actor.static_mesh_component
    comp.set_static_mesh(sm)
    comp.set_collision_profile_name("Custom")
    comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
    comp.set_collision_object_type(unreal.CollisionChannel.ECC_WORLD_STATIC)
    comp.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
    comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_ARENA_FLOOR, unreal.CollisionResponseType.ECR_BLOCK)
    comp.set_editor_property("cast_shadow", False)
    comp.set_visibility(False)          # selectable in the editor to check the outline, never drawn
    actor.set_actor_hidden_in_game(True)
    return actor


# ---------------------------------------------------------------- 2. collision rules
def apply_collision_rules(world, terrain, floor_actor):
    flown_over, obstacles, cleared = [], [], 0
    for a in all_actors(world):
        if a == floor_actor or isinstance(a, (unreal.Brush, unreal.PlayerStart)):
            continue
        ground_prop = a.get_actor_label() in GROUND_PROPS
        for comp in a.get_components_by_class(unreal.PrimitiveComponent):
            if comp.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION:
                continue
            # "Use Default Collision" re-reads the mesh asset's collision on load and would undo every change below.
            if isinstance(comp, unreal.StaticMeshComponent) and comp.get_editor_property("use_default_collision"):
                comp.set_editor_property("use_default_collision", False)
            # Only the ArenaFloor actor (and the bridge deck) is ground for the out-of-bounds check.
            if ground_prop:
                comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_ARENA_FLOOR, unreal.CollisionResponseType.ECR_BLOCK)
            elif comp.get_collision_response_to_channel(unreal.CollisionChannel.ECC_ARENA_FLOOR) != unreal.CollisionResponseType.ECR_IGNORE:
                comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_ARENA_FLOOR, unreal.CollisionResponseType.ECR_IGNORE)
                cleared += 1
            if comp == terrain:
                comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN, unreal.CollisionResponseType.ECR_IGNORE)
                continue
            if comp.get_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN) != unreal.CollisionResponseType.ECR_BLOCK:
                continue
            o, e = a.get_actor_bounds(False)
            bottom, top = o.z - e.z, o.z + e.z
            if top < 0.0 or bottom > HOVER_Z + RIDER_HALF_HEIGHT:
                continue  # entirely below or above the riders
            if top < LOW_PROP_TOP:
                comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_PAWN, unreal.CollisionResponseType.ECR_IGNORE)
                flown_over.append(a.get_actor_label())
            else:
                obstacles.append((a.get_actor_label(), o, e))
    log("ArenaFloor now ignored by %d other components" % cleared)
    log("flown over (%d): %s" % (len(flown_over), ", ".join(sorted(set(flown_over)))))
    log("obstacles (%d): %s" % (len(obstacles), ", ".join(sorted(set(n for n, _, _ in obstacles)))))
    return obstacles


# ---------------------------------------------------------------- 3. spawns
def place_spawns(ring, cracks, obstacles):
    def clear(x, y):
        for _, o, e in obstacles:
            if abs(x - o.x) < e.x + SPAWN_CLEARANCE and abs(y - o.y) < e.y + SPAWN_CLEARANCE:
                return False
        if math.hypot(x, y) > edge_radius(ring, x, y) - SPAWN_EDGE_MARGIN:
            return False
        return all((x - cx) ** 2 + (y - cy) ** 2 > SPAWN_CLEARANCE ** 2 for cx, cy in cracks)

    candidates = []
    for k in range(0, RAYS, 5):
        ex, ey, _ = ring[k]
        for frac in (0.65, 0.55, 0.45, 0.35, 0.25):
            if clear(ex * frac, ey * frac):
                candidates.append((ex * frac, ey * frac))
    if len(candidates) < SPAWNS:
        raise RuntimeError("only %d clear spawn spots found" % len(candidates))

    # Spread them out: start near the front (+Y, toward the camera), then keep taking the farthest spot.
    chosen = [max(candidates, key=lambda c: c[1] - abs(c[0]) * 0.5)]
    while len(chosen) < SPAWNS:
        chosen.append(max(candidates, key=lambda c: min((c[0] - p[0]) ** 2 + (c[1] - p[1]) ** 2 for p in chosen)))
    for i, (x, y) in enumerate(chosen):
        yaw = math.degrees(math.atan2(-y, -x))
        s = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, y, HOVER_Z), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
        s.set_actor_label("Spawn_%d" % i)
        s.set_folder_path(FOLDER + "/Spawns")
    nearest = min(math.hypot(a[0] - b[0], a[1] - b[1]) for i, a in enumerate(chosen) for b in chosen[i + 1:])
    log("spawns: %s (closest pair %.0f cm apart)" % (", ".join("(%.0f, %.0f)" % c for c in chosen), nearest))


# ---------------------------------------------------------------- main
def run():
    world = open_map()
    old = [a for a in all_actors(world) if str(a.get_folder_path()).startswith(FOLDER) or isinstance(a, unreal.PlayerStart)]
    if old:
        actor_sub.destroy_actors(old)
    terrain = find_terrain(world)
    verts, tris, sections = read_terrain(terrain)
    ground, dropped = split_top(verts, tris, sections)
    ring = outline_of(verts, ground)
    radii = [r for _, _, r in ring]
    # Left-out top points well inside the outline are cracks; spawns keep away from them.
    cracks = [(verts[i].x, verts[i].y) for i in dropped
              if math.hypot(verts[i].x, verts[i].y) < edge_radius(ring, verts[i].x, verts[i].y) - 150.0]
    top_max = max(verts[i].z for t in ground for i in t)
    log("terrain: %d verts, %d tris; walkable top %d tris, outline radius %.0f..%.0f cm, highest ground z=%.0f, %d crack points" % (
        len(verts), len(tris), len(ground), min(radii), max(radii), top_max, len(cracks)))
    floor = place_floor(build_floor_mesh(verts, ground))
    obstacles = apply_collision_rules(world, terrain, floor)
    place_spawns(ring, cracks, obstacles + EXTRA_OBSTACLES)
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP_PATH):
        raise RuntimeError("could not save " + MAP_PATH)
    log("saved " + MAP_PATH)


EXTRA_OBSTACLES = []     # (label, centre, half extents) kept clear of spawns, e.g. water; set by other maps' setups

if not globals().get("NO_RUN"):   # exec with NO_RUN=True to reuse the functions for another map (see setup_floating_desert_arena.py)
    run()
