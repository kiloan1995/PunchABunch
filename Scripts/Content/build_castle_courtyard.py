"""
Builds /Game/PAB/Maps/L_CastleCourtyard: a moonlit castle courtyard on a floating island
(artboard Artboard/styles_01.png, top-left panel).

Run in the open editor (Tools > Execute Python Script, or over the Unreal MCP server: exec this file).
Re-running rebuilds the map from scratch (all actors are wiped first), so hand edits to the map are lost.

Layout (the gameplay camera looks from +Y toward -Y, so -Y is "the back", +X is screen right):
  - round stone plaza (radius R) with a glowing rune circle in the middle; an invisible disk under it is the
    arena floor for the out-of-bounds check (blocks ECC_ArenaFloor + PhysicsBody, ignores pawns)
  - a low, NON-colliding curb with gaps around the edge: riders can always be knocked off on every side
  - castle facade with glowing windows and two spired towers behind the back edge, on its own rock
  - cover blocks, an orb pedestal and a blue fire brazier on the plaza (these block riders: obstacles)
  - lanterns, banners, trees, ivy and bushes along the back and side rim (decor, no rider collision)
  - burning barrels, 8 player starts, night lighting, fog and the outline post-process
"""
import math
import random

import unreal

MAP_PATH = "/Game/PAB/Maps/L_CastleCourtyard"
MAT_DIR = "/Game/PAB/Materials/Castle"
R = 1800.0          # plaza radius (cm)
HOVER_Z = 130.0     # riders hover here (UPABTuning::HoverHeight)
SEED = 11

eal = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
rng = random.Random(SEED)

M = {  # meshes
    "floor": "/Game/Kobo_Dungeon/Meshes/SM-Floor-01",
    "beam": "/Game/Kobo_Dungeon/Meshes/SM-Wall-01-02",          # 402 x 50 x 62 low stone beam
    "wall": "/Game/Kobo_Dungeon/Meshes/SM-Wall-05-01",          # 432 x 28 x 287 stone wall
    "pillar": "/Game/Kobo_Dungeon/Meshes/SM-Pillar-01",         # 143 x 144 x 302
    "frame": "/Game/Kobo_Dungeon/Meshes/SM-Gate-01-01",         # 140 x 16 x 222 arched frame
    "arch": "/Game/Kobo_Dungeon/Meshes/SM-Arch-01",             # 55 x 361 x 198 stone arch
    "block": "/Game/Stylized_Egypt/Meshes/building/SM_block_07",  # 200 cube, re-tinted to castle stone
    "pedestal": "/Game/Kobo_Dungeon/Meshes/SM-Brazier-02-01",   # 150 x 150 x 245
    "brazier": "/Game/Kobo_Dungeon/Meshes/SM-Brazier-01-01",    # 200 x 200 x 100
    "lantern": "/Game/Crystal_cave/Meshes/Lantern/SM_Lantern",  # 20 x 16 x 36
    "rock": "/Game/Stylized_PBR_Nature/Rocks/Assets/SM_S_Rock_09",
    "rock2": "/Game/Stylized_PBR_Nature/Rocks/Assets/SM_S_Rock_05",
    "rock3": "/Game/Stylized_PBR_Nature/Rocks/Assets/SM_R_Rock_03",
    "tree_purple": "/Game/StylizedForest/Meshes/SM_Env_Tree_Large_Twisted_Purple",
    "pine": "/Game/Stylized_PBR_Nature/Foliage/Assets/SM_Pine_Tree_1",
    "tree_round": "/Game/Stylized_PBR_Nature/Foliage/Assets/SM_Common_Tree_05",
    "bush": "/Game/StyleHex_Studio/Free_Packs/FREE_Stylized_Grass_Flowers_Foliage/Meshes/SM_Fol_Bush_2",
    "ivy": "/Game/Orasot_Bundle/StylizedForestLandscape/Meshes/SM_Ivy",
    "cube": "/Engine/BasicShapes/Cube",
    "cyl": "/Engine/BasicShapes/Cylinder",
    "sphere": "/Engine/BasicShapes/Sphere",
    "cone": "/Engine/BasicShapes/Cone",
    "plane": "/Engine/BasicShapes/Plane",
}


def log(msg):
    unreal.log_warning("[PAB castle] " + str(msg))


def find_mesh(path):
    """Asset paths in the index are exact; fall back to a registry search by name if a pack moved files."""
    if eal.does_asset_exist(path):
        return unreal.load_asset(path)
    name = path.rsplit("/", 1)[1]
    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    for data in reg.get_assets_by_path("/Game", recursive=True):
        if str(data.asset_name) == name and str(data.asset_class_path.asset_name) == "StaticMesh":
            return unreal.load_asset(str(data.package_name))
    raise RuntimeError("mesh not found: " + path)


_mesh_cache = {}


def mesh(key):
    if key not in _mesh_cache:
        _mesh_cache[key] = find_mesh(M.get(key, key))
    return _mesh_cache[key]


# ------------------------------------------------------------------ materials

def material_instance(name, parent_path, vectors=None, scalars=None):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = asset_tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", unreal.load_asset(parent_path))
    mel = unreal.MaterialEditingLibrary
    for k, v in (vectors or {}).items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v))
    for k, v in (scalars or {}).items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    eal.save_asset(path)
    return mi


def make_materials():
    toon, glow = "/Game/PAB/Materials/M_PABToon", "/Game/PAB/Materials/M_PABGlow"
    return {
        "window": material_instance("MI_Castle_WindowGlow", glow, {"Color": (1.0, 0.55, 0.15, 1)}, {"Emissive": 2.2}),
        "orb": material_instance("MI_Castle_OrbGlow", glow, {"Color": (0.75, 0.25, 1.0, 1)}, {"Emissive": 4.0}),
        "bluefire": material_instance("MI_Castle_BlueFire", glow, {"Color": (0.2, 0.6, 1.0, 1)}, {"Emissive": 4.0}),
        "rune": material_instance("MI_Castle_RuneGlow", glow, {"Color": (0.45, 0.2, 1.0, 1)}, {"Emissive": 0.45}),
        "lamp": material_instance("MI_Castle_LampGlow", glow, {"Color": (1.0, 0.65, 0.25, 1)}, {"Emissive": 3.0}),
        "moon": material_instance("MI_Castle_Moon", glow, {"Color": (0.75, 0.8, 1.0, 1)}, {"Emissive": 3.0}),
        "banner": material_instance("MI_Castle_Banner", toon, {"Color": (0.32, 0.12, 0.62, 1)}, {"Emissive": 0.05}),
        "gold": material_instance("MI_Castle_Gold", toon, {"Color": (1.0, 0.72, 0.2, 1)}, {"Emissive": 0.6}),
        "roof": material_instance("MI_Castle_Roof", toon, {"Color": (0.26, 0.16, 0.55, 1)}, {"Emissive": 0.0}),
        "plaza_dark": material_instance("MI_Castle_PlazaInlay", toon, {"Color": (0.2, 0.17, 0.34, 1)}, {"Emissive": 0.0}),
        "stone_block": material_instance("MI_Castle_StoneBlock", "/Game/Stylized_Egypt/Materials/building_materials/MI_block_01_Inst",
                                         {"hue_color": (0.5, 0.47, 0.68, 1), "edge_color": (0.78, 0.74, 0.92, 1),
                                          "color_sand": (0.34, 0.31, 0.46, 1)}),
        "cloud": material_instance("MI_Castle_Cloud", toon, {"Color": (0.36, 0.34, 0.8, 1)}, {"Emissive": 0.05}),
    }


# ------------------------------------------------------------------ placement helpers

def rotator(pitch=0.0, yaw=0.0, roll=0.0):
    r = unreal.Rotator()
    r.pitch, r.yaw, r.roll = pitch, yaw, roll
    return r


def polar(angle_deg, radius, z=0.0):
    a = math.radians(angle_deg)
    return (math.cos(a) * radius, math.sin(a) * radius, z)


def face_center(x, y):
    return math.degrees(math.atan2(-y, -x))


def place(key, loc, yaw=0.0, scale=1.0, folder="Decor", label=None, collide="none", pitch=0.0, roll=0.0,
          material=None, align="bottom"):
    """Spawns a static mesh so that its bounding box's bottom-center (or center) lands on loc.

    collide: "none" (pure decor), "block" (blocks riders and everything), "floor" (invisible arena floor).
    """
    sm = mesh(key)
    b = sm.get_bounds()
    s = scale if isinstance(scale, (tuple, list)) else (scale, scale, scale)
    rot = rotator(pitch, yaw, roll)
    off_z = b.origin.z - (b.box_extent.z if align == "bottom" else 0.0)
    local = unreal.Vector(b.origin.x * s[0], b.origin.y * s[1], off_z * s[2])
    world_off = unreal.MathLibrary.greater_greater_vector_rotator(local, rot)  # "Rotate Vector"
    pos = unreal.Vector(loc[0] - world_off.x, loc[1] - world_off.y, loc[2] - world_off.z)
    actor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, pos, rot)
    actor.set_actor_scale3d(unreal.Vector(*s))
    comp = actor.get_component_by_class(unreal.StaticMeshComponent)
    comp.set_static_mesh(sm)
    if material is not None:
        for i in range(comp.get_num_materials()):
            comp.set_material(i, material)
    # Collision goes through profiles: plain set_collision_enabled() is undone when the component re-registers.
    # Only the invisible ArenaFloor disk may block ECC_ArenaFloor, otherwise that object would count as safe ground
    # for the out-of-bounds check.
    if collide == "none":
        comp.set_collision_profile_name("NoCollision")
        comp.set_editor_property("can_character_step_up_on", unreal.CanBeCharacterBase.ECB_NO)
    elif collide == "floor":
        comp.set_collision_profile_name("Custom")
        comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        comp.set_collision_object_type(unreal.CollisionChannel.ECC_WORLD_STATIC)
        comp.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
        comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_ARENA_FLOOR, unreal.CollisionResponseType.ECR_BLOCK)
        comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_PHYSICS_BODY, unreal.CollisionResponseType.ECR_BLOCK)
        actor.set_actor_hidden_in_game(True)
    else:  # "block": solid obstacle for riders and props, but never arena floor
        comp.set_collision_profile_name("BlockAll")
        comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_ARENA_FLOOR, unreal.CollisionResponseType.ECR_IGNORE)
    comp.set_editor_property("cast_shadow", collide != "floor")
    actor.set_folder_path(folder)
    if label:
        actor.set_actor_label(label)
    return actor


def point_light(loc, color, intensity, radius, folder="Lights", label=None):
    light = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*loc))
    comp = light.get_component_by_class(unreal.PointLightComponent)
    comp.set_intensity(intensity)
    comp.set_light_color(unreal.LinearColor(*color))
    comp.set_attenuation_radius(radius)
    comp.set_editor_property("cast_shadows", False)
    light.set_folder_path(folder)
    if label:
        light.set_actor_label(label)
    return light


def pab_class(name):
    cls = unreal.load_class(None, "/Script/PunchABunch." + name)
    if cls is None:
        raise RuntimeError("C++ class %s not found - compile the editor target first" % name)
    return cls


# ------------------------------------------------------------------ map

def open_fresh_map():
    current = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name()
    if current.split(".")[0] != MAP_PATH:
        if eal.does_asset_exist(MAP_PATH):
            if not level_sub.load_level(MAP_PATH):
                raise RuntimeError("could not load " + MAP_PATH)
        elif not level_sub.new_level(MAP_PATH):
            raise RuntimeError("could not create " + MAP_PATH)
    # Rebuild from scratch: wipe everything the script placed before.
    doomed = [a for a in actor_sub.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
    if doomed:
        actor_sub.destroy_actors(doomed)


def build_lighting(mats):
    moon = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 2000), rotator(-42.0, 60.0))
    moon.set_actor_label("MoonLight")
    moon.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    dl = moon.get_component_by_class(unreal.DirectionalLightComponent)
    dl.set_intensity(1.6)
    dl.set_light_color(unreal.LinearColor(0.55, 0.6, 1.0, 1.0))
    dl.set_editor_property("atmosphere_sun_light", False)
    dl.set_editor_property("cast_shadows", True)

    actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_actor_label("SkyAtmosphere")
    sky = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    sky.set_actor_label("SkyLight")
    sky.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc = sky.get_component_by_class(unreal.SkyLightComponent)
    sc.set_editor_property("real_time_capture", True)
    sc.set_intensity(2.8)
    sc.set_editor_property("lower_hemisphere_color", unreal.LinearColor(0.12, 0.06, 0.25, 1.0))
    sc.set_light_color(unreal.LinearColor(0.7, 0.62, 1.0, 1.0))

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, -900))
    fog.set_actor_label("Fog")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.012)
    fc.set_editor_property("fog_height_falloff", 0.06)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.05, 0.05, 0.26, 1.0))
    fc.set_editor_property("start_distance", 1500.0)

    ppv = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("PostProcess")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    for prop, value in (
        ("override_color_saturation", True), ("color_saturation", unreal.Vector4(1.3, 1.3, 1.3, 1.0)),
        ("override_color_contrast", True), ("color_contrast", unreal.Vector4(1.05, 1.05, 1.05, 1.0)),
        ("override_bloom_intensity", True), ("bloom_intensity", 1.5),
        ("override_auto_exposure_bias", True), ("auto_exposure_bias", 0.6),
        ("override_vignette_intensity", True), ("vignette_intensity", 0.5),
        ("override_white_temp", True), ("white_temp", 7600.0),
    ):
        try:
            s.set_editor_property(prop, value)
        except Exception as exc:
            log("post process %s: %s" % (prop, exc))
    outline = unreal.load_asset("/Game/PAB/Materials/M_PABOutlinePP")
    if outline:
        wb = unreal.WeightedBlendable()
        wb.set_editor_property("weight", 1.0)
        wb.set_editor_property("object", outline)
        blendables = unreal.WeightedBlendables()
        blendables.set_editor_property("array", [wb])
        s.set_editor_property("weighted_blendables", blendables)
    ppv.set_editor_property("settings", s)

    # Moon disc and cloud banks below the island (the gameplay camera looks steeply down, so the "sky" it sees
    # is the void under the island).
    place("sphere", (9000, -26000, -9000), scale=30, folder="Sky", label="Moon", material=mats["moon"], align="center")
    for i in range(14):
        a = rng.uniform(0, 360)
        d = rng.uniform(5200, 9000)
        x, y, _ = polar(a, d)
        place("sphere", (x, y, rng.uniform(-3200, -1800)), yaw=rng.uniform(0, 360),
              scale=(rng.uniform(18, 32), rng.uniform(12, 20), rng.uniform(4, 7)), folder="Sky",
              label="Cloud_%02d" % i, material=mats["cloud"], align="center")


def build_plaza(mats):
    # Visual floor: stone tiles on a grid, kept to the circle.
    tile_scale = 0.6
    step_x, step_y = 430.0 * tile_scale, 395.0 * tile_scale
    n = int(R / step_x) + 2
    count = 0
    for ix in range(-n, n + 1):
        for iy in range(-n, n + 1):
            x, y = ix * step_x, iy * step_y
            if math.hypot(x, y) > R - 40:
                continue
            place("floor", (x, y, -4), yaw=rng.choice((0.0, 180.0)), scale=tile_scale, folder="Plaza/Tiles", label="Tile_%03d" % count)
            count += 1
    # Under-layer so no void shows through tile gaps.
    place("cyl", (0, 0, -40), scale=(2 * (R + 120) / 100.0, 2 * (R + 120) / 100.0, 0.36), folder="Plaza",
          label="PlazaBase", material=mats["plaza_dark"])
    # Invisible arena floor for the out-of-bounds trace (and resting surface for barrels).
    place("cyl", (0, 0, -30), scale=(2 * (R + 80) / 100.0, 2 * (R + 80) / 100.0, 0.3), folder="Plaza",
          label="ArenaFloor", collide="floor")

    # Rune circle: two glowing rings and a star of glowing rays in the middle.
    place("cyl", (0, 0, 0), scale=(9.6, 9.6, 0.06), folder="Plaza/Rune", label="RuneRingOuter", material=mats["rune"])
    place("cyl", (0, 0, 0.5), scale=(9.0, 9.0, 0.06), folder="Plaza/Rune", label="RuneRingInner", material=mats["plaza_dark"])
    place("cyl", (0, 0, 1.0), scale=(3.4, 3.4, 0.06), folder="Plaza/Rune", label="RuneCore", material=mats["rune"])
    place("cyl", (0, 0, 1.5), scale=(2.9, 2.9, 0.06), folder="Plaza/Rune", label="RuneCoreInner", material=mats["plaza_dark"])
    for i in range(8):
        length = 420.0 if i % 2 == 0 else 260.0
        x, y, _ = polar(i * 45.0, 145 + length * 0.5)
        place("cube", (x, y, 1.0), yaw=i * 45.0, scale=(length / 100.0, 0.16, 0.03), folder="Plaza/Rune",
              label="RuneRay_%d" % i, material=mats["rune"])

    # Low curb around the rim: decor only (no collision) and with gaps, so the edge stays open everywhere.
    seg = 402.0
    circumference = 2 * math.pi * (R + 40)
    segments = int(circumference / seg)
    gaps = {int(segments * f) for f in (0.08, 0.2, 0.33, 0.45, 0.58, 0.62, 0.92)}
    for i in range(segments):
        if i in gaps:
            continue
        ang = 360.0 * (i + 0.5) / segments
        x, y, _ = polar(ang, R + 40)
        place("beam", (x, y, -2), yaw=ang + 90.0, folder="Plaza/Curb", label="Curb_%02d" % i)
        if rng.random() < 0.35 and not (40 < ang < 140):  # ivy on the curb, not in front of the camera
            place("ivy", (x, y, 58), yaw=ang + 90.0 + rng.uniform(-20, 20), scale=rng.uniform(0.9, 1.4), folder="Plaza/Ivy")


def build_island_rock():
    # Upside-down rocks form the island's underside.
    spots = [(0, 0, 1.0, 3.4), (900, 500, 0.0, 2.6), (-950, 400, 0.0, 2.6), (300, -1000, 0.0, 2.8), (-500, -900, 0.0, 2.4),
             (1300, -400, 0.0, 2.0), (-1350, -350, 0.0, 2.0), (0, 1250, 0.0, 2.2)]
    for i, (x, y, _, s) in enumerate(spots):
        key = ("rock", "rock2", "rock3")[i % 3]
        place(key, (x, y, -20), yaw=rng.uniform(0, 360), pitch=180.0, scale=s, folder="Island", label="IslandRock_%d" % i,
              align="bottom")
    # The castle's own rock, behind the back edge with a gap of open air.
    place("rock", (0, -(R + 1150), -10), yaw=10, pitch=180.0, scale=(2.6, 1.6, 2.4), folder="Island", label="CastleRock")
    place("cyl", (0, -(R + 1150), -40), scale=(26, 11, 0.4), folder="Island", label="CastleGround")


def build_castle(mats):
    cy = -(R + 1050)          # facade line
    width_n = 4               # wall panels across
    pw, ph = 432.0, 287.0
    x0 = -pw * (width_n - 1) / 2.0
    for row in range(3):
        for col in range(width_n):
            place("wall", (x0 + col * pw, cy, row * 235 - 30), yaw=0, folder="Castle/Facade", label="Facade_%d_%d" % (row, col),
                  collide="block")
    # Glowing windows: arched frames with a glow pane behind them.
    win_spots = [(-560, 330), (560, 330), (-560, 620), (-150, 620), (150, 620), (560, 620)]
    for i, (x, z) in enumerate(win_spots):
        place("plane", (x, cy + 22, z + 100), pitch=0, roll=90.0, yaw=0.0, scale=(1.2, 1.9, 1.0), folder="Castle/Windows",
              label="WindowGlow_%d" % i, material=mats["window"], align="center")
        place("frame", (x, cy + 30, z - 10), yaw=0.0, scale=(1.0, 1.0, 1.0), folder="Castle/Windows", label="WindowFrame_%d" % i)
        point_light((x, cy + 250, z + 100), (1.0, 0.6, 0.25), 25, 800, folder="Castle/Lights")
    # Big glowing door with a stone arch.
    place("plane", (0, cy + 22, 190), roll=90.0, scale=(2.4, 3.6, 1.0), folder="Castle", label="DoorGlow",
          material=mats["window"], align="center")
    place("arch", (0, cy + 40, -10), yaw=90.0, scale=(1.4, 0.85, 1.9), folder="Castle", label="DoorArch")
    point_light((0, cy + 400, 220), (1.0, 0.55, 0.2), 80, 1400, folder="Castle/Lights", label="DoorLight")
    # Gable roof (placeholder shape).
    place("cone", (0, cy - 150, 2 * 235 + ph - 70), scale=(19.0, 6.0, 4.5), folder="Castle", label="Roof", material=mats["roof"])

    # Two towers flanking the facade.
    for side in (-1, 1):
        tx = side * (pw * width_n / 2.0 + 120)
        for lvl in range(4):
            place("pillar", (tx, cy - 40, lvl * 290 - 30), yaw=rng.uniform(0, 90), scale=(1.6, 1.6, 1.0),
                  folder="Castle/Towers", label="Tower_%s_%d" % ("LR"[side > 0], lvl), collide="block")
        place("cone", (tx, cy - 40, 4 * 290 - 40), scale=(3.0, 3.0, 5.2), folder="Castle/Towers",
              label="Spire_%s" % "LR"[side > 0], material=mats["roof"])
        place("sphere", (tx, cy - 40, 4 * 290 + 470), scale=0.35, folder="Castle/Towers", material=mats["gold"])
        for lvl in (1, 2, 3):
            place("plane", (tx, cy + 82, lvl * 290 + 60), roll=90.0, scale=(0.45, 0.8, 1.0), folder="Castle/Windows",
                  material=mats["window"], align="center")

    # Pines and a purple tree behind and beside the castle.
    for i, (x, y, s) in enumerate([(-2300, cy - 500, 1.2), (-1700, cy - 750, 1.0), (2200, cy - 450, 1.3), (1600, cy - 800, 0.9),
                                   (-300, cy - 1100, 1.1), (700, cy - 1000, 1.0)]):
        place("pine", (x, y, -40), yaw=rng.uniform(0, 360), scale=s, folder="Castle/Trees", label="Pine_%d" % i)


def build_rim(mats):
    """Lantern posts, banners, towers and plants along the back and side rim (angles measured from +X, back = 270)."""
    # Lantern posts on the back half of the rim.
    for i, ang in enumerate((200, 225, 250, 290, 315, 340)):
        x, y, _ = polar(ang, R + 110)
        place("pillar", (x, y, -10), yaw=rng.uniform(0, 90), scale=(0.75, 0.75, 0.55), folder="Rim/Posts", label="Post_%d" % i)
        place("lantern", (x, y, 156), yaw=ang + 90, scale=4.0, folder="Rim/Posts", label="Lantern_%d" % i)
        place("sphere", (x, y, 210), scale=0.32, folder="Rim/Posts", material=mats["lamp"], align="center")
        point_light((x, y, 230), (1.0, 0.62, 0.28), 35, 1000, label="LanternLight_%d" % i)
    # Banners between the back posts, hanging toward the plaza.
    for i, ang in enumerate((237.5, 302.5)):
        x, y, _ = polar(ang, R + 160)
        yaw = face_center(x, y)
        place("cube", (x, y, 330), yaw=yaw + 90, scale=(2.2, 0.1, 0.1), folder="Rim/Banners", material=mats["gold"], align="center")
        place("cube", (x, y, 330 - 210), yaw=yaw + 90, scale=(1.9, 0.04, 4.2), folder="Rim/Banners", label="Banner_%d" % i,
              material=mats["banner"], align="center")
        fx, fy, _ = polar(ang, R + 150)
        place("cube", (fx, fy, 150), yaw=yaw + 90, roll=45.0, scale=(0.05, 0.6, 0.6), folder="Rim/Banners",
              material=mats["gold"], align="center")
    # Side towers on the back-left and back-right corners, outside the plaza.
    for side, ang in (("L", 208), ("R", 332)):
        x, y, _ = polar(ang, R + 420)
        place("rock3", (x, y, 0), yaw=rng.uniform(0, 360), pitch=180.0, scale=1.4, folder="Rim/Towers")
        for lvl in range(3):
            place("pillar", (x, y, lvl * 290 - 20), yaw=rng.uniform(0, 90), scale=(1.3, 1.3, 1.0), folder="Rim/Towers",
                  label="RimTower_%s_%d" % (side, lvl))
        place("cone", (x, y, 3 * 290 - 30), scale=(2.4, 2.4, 4.0), folder="Rim/Towers", material=mats["roof"])
        place("plane", polar(ang, R + 340, 560), yaw=0, roll=90.0, scale=(0.4, 0.7, 1.0), folder="Rim/Towers",
              material=mats["window"], align="center")
    # Trees and bushes on the sides (never in front of the camera).
    for i, (ang, key, s) in enumerate([(165, "tree_round", 0.55), (190, "tree_purple", 0.55), (350, "tree_purple", 0.5),
                                        (15, "tree_round", 0.5), (255, "pine", 0.6), (285, "pine", 0.55)]):
        x, y, _ = polar(ang, R + 380)
        place(key, (x, y, -30), yaw=rng.uniform(0, 360), scale=s, folder="Rim/Trees", label="RimTree_%d" % i)
    for i in range(16):
        ang = rng.choice([rng.uniform(150, 215), rng.uniform(325, 390), rng.uniform(230, 310)])
        x, y, _ = polar(ang, R + rng.uniform(120, 260))
        place("bush", (x, y, -20), yaw=rng.uniform(0, 360), scale=rng.uniform(0.6, 1.0), folder="Rim/Bushes")


def build_gameplay(mats):
    # Cover blocks: pairs of 140 cm stone cubes (taller than the rider's capsule bottom at Z 68), as in the artboard.
    for i, ang in enumerate((30, 90, 150, 210, 270, 330)):
        x, y, _ = polar(ang, R * 0.46)
        for j, side in enumerate((-1, 1)):
            ox, oy, _ = polar(ang + 90.0, side * 72.0)
            place("block", (x + ox, y + oy, -2), yaw=ang + rng.uniform(-6, 6), scale=0.7, folder="Gameplay/Cover",
                  label="Cover_%d_%d" % (i, j), collide="block", material=mats["stone_block"])
        if i % 2 == 0:  # every other pair gets a third, smaller cube on the side
            ox, oy, _ = polar(ang, 120.0)
            place("block", (x + ox, y + oy, -2), yaw=ang + rng.uniform(-10, 10), scale=0.5, folder="Gameplay/Cover",
                  label="Cover_%d_2" % i, collide="block", material=mats["stone_block"])

    # Orb pedestal (back-left) and blue fire brazier (front-right): obstacles that block riders.
    ox, oy, _ = polar(218, R * 0.78)
    place("pedestal", (ox, oy, 0), folder="Gameplay/Orb", label="OrbPedestal", collide="block")
    place("sphere", (ox, oy, 330), scale=0.9, folder="Gameplay/Orb", label="Orb", material=mats["orb"], align="center")
    place("cyl", (ox, oy, 330), scale=(1.5, 1.5, 0.04), roll=70.0, folder="Gameplay/Orb", material=mats["gold"], align="center")
    point_light((ox, oy, 340), (0.7, 0.3, 1.0), 160, 1300, label="OrbLight")

    bx, by, _ = polar(22, R * 0.8)
    place("block", (bx, by, -2), yaw=22, scale=(0.75, 0.75, 0.62), folder="Gameplay/Brazier", label="BrazierBase",
          collide="block", material=mats["stone_block"])
    place("brazier", (bx, by, 124), folder="Gameplay/Brazier", label="BlueBrazier", collide="block")
    place("sphere", (bx, by, 210), scale=(1.2, 1.2, 0.8), folder="Gameplay/Brazier", label="BlueFire", material=mats["bluefire"],
          align="center")
    point_light((bx, by, 280), (0.25, 0.55, 1.0), 160, 1300, label="BlueFireLight")

    # Burning barrels and player starts.
    for i, (x, y, _) in enumerate([polar(0, R * 0.6), polar(120, R * 0.6), polar(240, R * 0.6)]):
        b = actor_sub.spawn_actor_from_class(pab_class("PABBurningBarrel"), unreal.Vector(x, y, 70))
        b.set_actor_label("BurningBarrel_%d" % i)
        b.set_folder_path("Gameplay/Barrels")
    for i in range(8):
        ang = 360.0 * i / 8 + 22.5
        x, y, _ = polar(ang, R * 0.72)
        s = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, y, HOVER_Z), rotator(0, face_center(x, y)))
        s.set_actor_label("Spawn_%d" % i)
        s.set_folder_path("Gameplay/Spawns")


def build():
    unreal.EditorAssetLibrary.make_directory(MAT_DIR)
    mats = make_materials()
    open_fresh_map()
    build_lighting(mats)
    build_island_rock()
    build_plaza(mats)
    build_castle(mats)
    build_rim(mats)
    build_gameplay(mats)
    level_sub.save_current_level()
    n = len(actor_sub.get_all_level_actors())
    log("built %s with %d actors" % (MAP_PATH, n))
    return "built %s with %d actors" % (MAP_PATH, n)


RESULT = build()
