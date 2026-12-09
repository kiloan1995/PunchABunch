"""
Punch A Bunch - content bootstrap.

Creates the blockout materials and maps that the C++ gameplay expects:
  /Game/PAB/Materials/M_PABToon, M_PABGlow, M_PABOutlinePP
  /Game/PAB/Maps/L_MainMenu, L_Greenhouse (day), L_Clocktower (night), L_Transition

Run headless (after compiling the editor target):
  UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script="<abs path>/make_content.py"
or from the editor: Tools > Execute Python Script.

Safe to re-run: existing maps are rebuilt; existing materials are kept unless FORCE_MATERIALS.
"""
import math
import unreal

FORCE_MATERIALS = False

MAT_DIR = "/Game/PAB/Materials"
MAP_DIR = "/Game/PAB/Maps"
HOVER_Z = 130.0

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def log(msg):
    unreal.log_warning("[PAB] " + str(msg))


def try_set(obj, prop, value):
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as exc:  # property names drift between engine versions
        log("could not set %s.%s: %s" % (obj.get_class().get_name(), prop, exc))
        return False


# ---------------------------------------------------------------------------------------------
# Materials
# ---------------------------------------------------------------------------------------------

def new_material(name):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        if not FORCE_MATERIALS:
            return None
        eal.delete_asset(path)
    return asset_tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


def expr(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def vector_param(mat, name, default, x, y):
    e = expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", default)
    return e


def scalar_param(mat, name, default, x, y):
    e = expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", default)
    return e


def const(mat, value, x, y):
    e = expr(mat, unreal.MaterialExpressionConstant, x, y)
    e.set_editor_property("r", value)
    return e


def mul(mat, a, b, x, y, a_out="", b_out=""):
    e = expr(mat, unreal.MaterialExpressionMultiply, x, y)
    mel.connect_material_expressions(a, a_out, e, "A")
    mel.connect_material_expressions(b, b_out, e, "B")
    return e


def finish(mat, name):
    try_set(mat, "used_with_instanced_static_meshes", True)
    mel.recompile_material(mat)
    eal.save_asset(MAT_DIR + "/" + name)
    log("material " + name)


def make_toon():
    name = "M_PABToon"
    mat = new_material(name)
    if not mat:
        return
    color = vector_param(mat, "Color", unreal.LinearColor(1, 1, 1, 1), -900, 0)
    emissive = scalar_param(mat, "Emissive", 0.0, -900, 200)
    rim_strength = scalar_param(mat, "Rim", 0.35, -900, 320)

    # Slight saturation boost of the albedo for the candy look.
    sat = expr(mat, unreal.MaterialExpressionPower, -650, 0)
    mel.connect_material_expressions(color, "", sat, "Base")
    sat.set_editor_property("const_exponent", 1.15)
    mel.connect_material_property(sat, "", unreal.MaterialProperty.MP_BASE_COLOR)

    fres = expr(mat, unreal.MaterialExpressionFresnel, -900, 450)
    fres.set_editor_property("exponent", 3.5)
    rim = mul(mat, fres, rim_strength, -650, 400)
    rim_col = mul(mat, rim, color, -450, 400)
    glow = mul(mat, color, emissive, -650, 200)
    add = expr(mat, unreal.MaterialExpressionAdd, -250, 300)
    mel.connect_material_expressions(glow, "", add, "A")
    mel.connect_material_expressions(rim_col, "", add, "B")
    mel.connect_material_property(add, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.connect_material_property(const(mat, 0.7, -450, 600), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(const(mat, 0.25, -450, 700), "", unreal.MaterialProperty.MP_SPECULAR)
    finish(mat, name)


def make_glow():
    name = "M_PABGlow"
    mat = new_material(name)
    if not mat:
        return
    try_set(mat, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    color = vector_param(mat, "Color", unreal.LinearColor(1, 0.7, 0.2, 1), -700, 0)
    strength = scalar_param(mat, "Emissive", 6.0, -700, 200)
    glow = mul(mat, color, strength, -400, 100)
    mel.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(mat, name)


OUTLINE_HLSL = r"""
float2 uv = ViewportUVToBufferUV(UV);
float2 px = View.BufferSizeAndInvSize.zw * Thickness;
float dc = SceneTextureLookup(uv, 1, false).r;
float dl = SceneTextureLookup(uv + float2(-px.x, 0), 1, false).r;
float dr = SceneTextureLookup(uv + float2( px.x, 0), 1, false).r;
float du = SceneTextureLookup(uv + float2(0, -px.y), 1, false).r;
float dd = SceneTextureLookup(uv + float2(0,  px.y), 1, false).r;
float depthEdge = saturate(((abs(dl - dc) + abs(dr - dc) + abs(du - dc) + abs(dd - dc)) / max(dc, 1.0)) * DepthSens - 0.05);
float3 nc = SceneTextureLookup(uv, 8, false).xyz;
float3 nl = SceneTextureLookup(uv + float2(-px.x, 0), 8, false).xyz;
float3 nr = SceneTextureLookup(uv + float2( px.x, 0), 8, false).xyz;
float3 nu = SceneTextureLookup(uv + float2(0, -px.y), 8, false).xyz;
float3 nd = SceneTextureLookup(uv + float2(0,  px.y), 8, false).xyz;
float normalEdge = saturate((4.0 - dot(nc, nl) - dot(nc, nr) - dot(nc, nu) - dot(nc, nd)) * NormalSens - 0.25);
float edge = max(depthEdge, normalEdge) * saturate(1.0 - dc / 25000.0);
float3 col = Col.rgb;
return lerp(col, col * 0.18, edge * 0.85);
"""


def make_outline():
    name = "M_PABOutlinePP"
    mat = new_material(name)
    if not mat:
        return
    try_set(mat, "material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    for loc_name in ("BL_SCENE_COLOR_AFTER_TONEMAPPING", "BL_AFTER_TONEMAPPING"):
        if hasattr(unreal.BlendableLocation, loc_name):
            try_set(mat, "blendable_location", getattr(unreal.BlendableLocation, loc_name))
            break

    scene = expr(mat, unreal.MaterialExpressionSceneTexture, -900, 0)
    scene.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    screen = expr(mat, unreal.MaterialExpressionScreenPosition, -900, -200)

    custom = expr(mat, unreal.MaterialExpressionCustom, -500, 0)
    custom.set_editor_property("code", OUTLINE_HLSL)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "PAB Outline")
    inputs = []
    for input_name in ("UV", "Col", "Thickness", "DepthSens", "NormalSens"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", input_name)
        inputs.append(ci)
    custom.set_editor_property("inputs", inputs)

    mel.connect_material_expressions(screen, "ViewportUV", custom, "UV")
    mel.connect_material_expressions(scene, "Color", custom, "Col")
    mel.connect_material_expressions(scalar_param(mat, "Thickness", 1.3, -900, 200), "", custom, "Thickness")
    mel.connect_material_expressions(scalar_param(mat, "DepthSensitivity", 8.0, -900, 300), "", custom, "DepthSens")
    mel.connect_material_expressions(scalar_param(mat, "NormalSensitivity", 0.9, -900, 400), "", custom, "NormalSens")
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_asset(MAT_DIR + "/" + name)
    log("material " + name)


# ---------------------------------------------------------------------------------------------
# Maps
# ---------------------------------------------------------------------------------------------

level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def rerun(actor):
    """Refresh procedural preview in the editor (runtime rebuilds in BeginPlay anyway)."""
    fn = getattr(actor, "rerun_construction_scripts", None)
    if fn:
        fn()


def pab_class(name):
    cls = unreal.load_class(None, "/Script/PunchABunch." + name)
    if cls is None:
        raise RuntimeError("C++ class %s not found - compile the editor target first" % name)
    return cls


def new_map(name):
    path = MAP_DIR + "/" + name
    if eal.does_asset_exist(path):
        # Re-use the existing map: load it and wipe its actors.
        if not level_sub.load_level(path):
            raise RuntimeError("could not load " + path)
        doomed = [a for a in actor_sub.get_all_level_actors()
                  if not isinstance(a, (unreal.WorldSettings, unreal.Brush))]
        if doomed:
            actor_sub.destroy_actors(doomed)
        log("map %s (rebuilt)" % name)
        return
    try:
        ok = level_sub.new_level(path, False)
    except TypeError:
        ok = level_sub.new_level(path)
    if not ok:
        raise RuntimeError("could not create " + path)
    log("map " + name)


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    actor = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), rotator(rot[0], rot[1], rot[2]))
    if label:
        actor.set_actor_label(label)
    return actor


def rotator(pitch, yaw, roll=0.0):
    r = unreal.Rotator()
    r.pitch = pitch
    r.yaw = yaw
    r.roll = roll
    return r


def set_movable(actor):
    root = actor.get_editor_property("root_component")
    if root:
        root.set_mobility(unreal.ComponentMobility.MOVABLE)


def setup_lighting(night):
    sun = spawn(unreal.DirectionalLight, (0, 0, 2000), label="Moon" if night else "Sun")
    sun.set_actor_rotation(rotator(-35.0 if night else -50.0, 35.0 if night else -60.0), False)
    set_movable(sun)
    light = sun.get_editor_property("directional_light_component")
    if night:
        light.set_intensity(1.4)
        light.set_light_color(unreal.LinearColor(0.55, 0.65, 1.0, 1.0))
        try_set(light, "atmosphere_sun_light", False)
    else:
        light.set_intensity(9.0)
        light.set_light_color(unreal.LinearColor(1.0, 0.93, 0.8, 1.0))
        try_set(light, "atmosphere_sun_light", True)
    try_set(light, "cast_shadows", True)

    spawn(unreal.SkyAtmosphere, (0, 0, 0), label="SkyAtmosphere")

    sky = spawn(unreal.SkyLight, (0, 0, 500), label="SkyLight")
    set_movable(sky)
    sky_comp = sky.get_editor_property("light_component")
    try_set(sky_comp, "real_time_capture", True)
    sky_comp.set_intensity(2.5 if night else 1.0)
    if night:
        try_set(sky_comp, "lower_hemisphere_color", unreal.LinearColor(0.1, 0.06, 0.2, 1.0))
        try_set(sky_comp, "light_color", unreal.Color(170, 160, 255, 255))

    fog = spawn(unreal.ExponentialHeightFog, (0, 0, -600), label="Fog")
    fog_comp = fog.get_editor_property("component")
    try_set(fog_comp, "fog_density", 0.006 if night else 0.004)
    try_set(fog_comp, "fog_height_falloff", 0.15)
    if night:
        try_set(fog_comp, "fog_inscattering_luminance", unreal.LinearColor(0.05, 0.03, 0.14, 1.0))
        try_set(fog_comp, "fog_inscattering_color", unreal.LinearColor(0.12, 0.06, 0.3, 1.0))
    else:
        try_set(fog_comp, "fog_inscattering_luminance", unreal.LinearColor(0.6, 0.75, 1.0, 1.0))

    ppv = spawn(unreal.PostProcessVolume, (0, 0, 0), label="PostProcess")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    for prop, value in (
        ("override_color_saturation", True), ("color_saturation", unreal.Vector4(1.3, 1.3, 1.3, 1.0)),
        ("override_color_contrast", True), ("color_contrast", unreal.Vector4(1.05, 1.05, 1.05, 1.0)),
        ("override_bloom_intensity", True), ("bloom_intensity", 1.4 if night else 0.8),
        ("override_auto_exposure_bias", True), ("auto_exposure_bias", 0.5 if night else 0.0),
        ("override_vignette_intensity", True), ("vignette_intensity", 0.5 if night else 0.3),
        ("override_white_temp", True), ("white_temp", 7200.0 if night else 6200.0),
    ):
        try_set(s, prop, value)
    outline = unreal.load_asset(MAT_DIR + "/M_PABOutlinePP")
    if outline:
        wb = unreal.WeightedBlendable()
        wb.set_editor_property("weight", 1.0)
        wb.set_editor_property("object", outline)
        blendables = unreal.WeightedBlendables()
        blendables.set_editor_property("array", [wb])
        try_set(s, "weighted_blendables", blendables)
    ppv.set_editor_property("settings", s)


def spawn_island(name, theme, holes=()):
    island = spawn(pab_class("PABArenaIsland"), (0, 0, 0), label="ArenaIsland")
    island.set_editor_property("arena_name", name)
    island.set_editor_property("theme", theme)
    hole_structs = []
    for (x, y, r) in holes:
        h = unreal.PABHole()
        h.set_editor_property("center", unreal.Vector2D(x, y))
        h.set_editor_property("radius", r)
        hole_structs.append(h)
    island.set_editor_property("holes", hole_structs)
    rerun(island)
    return island


def spawn_player_starts(rx=2000.0, ry=1500.0, scale=0.6, count=8):
    for i in range(count):
        a = 2.0 * math.pi * i / count
        x, y = math.cos(a) * rx * scale, math.sin(a) * ry * scale
        yaw = math.degrees(math.atan2(-y, -x))
        spawn(unreal.PlayerStart, (x, y, HOVER_Z), (0, yaw, 0), label="Spawn_%d" % i)


def face_center_yaw(x, y):
    return math.degrees(math.atan2(-y, -x))


def build_greenhouse():
    new_map("L_Greenhouse")
    setup_lighting(night=False)
    spawn_island("Sunflower Greenhouse", unreal.PABArenaTheme.GREENHOUSE)
    spawn_player_starts()
    spawn(pab_class("PABBramble"), (-650, -380, HOVER_Z), label="Bramble_A")
    spawn(pab_class("PABBramble"), (720, 420, HOVER_Z), label="Bramble_B")
    spawn(pab_class("PABToadstool"), (-250, 520, HOVER_Z), label="Toadstool_A")
    spawn(pab_class("PABToadstool"), (330, -560, HOVER_Z), label="Toadstool_B")
    level_sub.save_current_level()


def build_clocktower():
    new_map("L_Clocktower")
    setup_lighting(night=True)
    island = spawn_island("Moonlit Clocktower", unreal.PABArenaTheme.CLOCKTOWER,
                          holes=[(-520, 230, 230), (540, -260, 230), (1250, 640, 200), (-1250, -640, 200)])
    try_set(island, "lamp_intensity", 60.0)
    rerun(island)
    spawn_player_starts()

    colors = [unreal.LinearColor(0.1, 0.9, 1.0, 1), unreal.LinearColor(1.0, 0.2, 0.85, 1),
              unreal.LinearColor(1.0, 0.8, 0.1, 1), unreal.LinearColor(0.4, 1.0, 0.2, 1)]
    spots = [(-1440, 0), (0, -1060), (1440, 0), (0, 1060)]
    portals = []
    for i, (x, y) in enumerate(spots):
        p = spawn(pab_class("PABPortal"), (x, y, HOVER_Z), (0, face_center_yaw(x, y), 0), label="Portal_%s" % "ABCD"[i])
        p.set_editor_property("portal_color", colors[i])
        portals.append(p)
    for i, p in enumerate(portals):  # fixed cycle A->B->C->D->A
        p.set_editor_property("destination", portals[(i + 1) % len(portals)])
        rerun(p)
    level_sub.save_current_level()


def build_menu():
    new_map("L_MainMenu")
    setup_lighting(night=False)
    island = spawn_island("Menu", unreal.PABArenaTheme.GREENHOUSE)
    spawn(pab_class("PABToadstool"), (-300, 200, HOVER_Z))
    spawn(pab_class("PABBramble"), (500, -200, HOVER_Z))
    cam = spawn(unreal.CameraActor, (0, 3600, 1800), label="MenuCamera")
    cam.set_actor_rotation(rotator(-22.0, -90.0), False)
    world = unreal.EditorLevelLibrary.get_editor_world()
    ws = world.get_world_settings()
    try_set(ws, "default_game_mode", pab_class("PABMenuGameMode"))
    level_sub.save_current_level()


def build_lobby():
    """Cozy night backdrop for the lobby screen (no pawns, just a camera)."""
    new_map("L_Lobby")
    setup_lighting(night=True)
    island = spawn_island("Lobby", unreal.PABArenaTheme.CLOCKTOWER)
    cam = spawn(unreal.CameraActor, (0, 3900, 1500), label="LobbyCamera")
    cam.set_actor_rotation(rotator(-16.0, -90.0), False)
    world = unreal.EditorLevelLibrary.get_editor_world()
    ws = world.get_world_settings()
    try_set(ws, "default_game_mode", pab_class("PABLobbyGameMode"))
    level_sub.save_current_level()


def build_transition():
    new_map("L_Transition")
    level_sub.save_current_level()


# Maps you may have edited by hand are left alone unless listed here (or REBUILD_ALL_MAPS).
REBUILD_ALL_MAPS = False
REBUILD_MAPS = set()


def build_if_needed(name, fn):
    if REBUILD_ALL_MAPS or name in REBUILD_MAPS or not eal.does_asset_exist(MAP_DIR + "/" + name):
        fn()
    else:
        log("map %s exists - skipped" % name)


BARREL_SPOTS = {
    "L_Greenhouse": [(-1250, 330), (1300, 300), (60, -300)],
    "L_Clocktower": [(-300, -520), (320, 520), (950, -300)],
}


def add_barrels_if_missing(map_name):
    """Adds burning barrels to an arena that has none yet (keeps hand-edited maps intact)."""
    path = MAP_DIR + "/" + map_name
    if not eal.does_asset_exist(path) or map_name not in BARREL_SPOTS:
        return
    level_sub.load_level(path)
    cls = pab_class("PABBurningBarrel")
    if any(a.get_class() == cls for a in actor_sub.get_all_level_actors()):
        log("%s already has barrels - skipped" % map_name)
        return
    for i, (x, y) in enumerate(BARREL_SPOTS[map_name]):
        spawn(cls, (x, y, 70), label="BurningBarrel_%d" % i)
    level_sub.save_current_level()
    log("%s: added %d burning barrels" % (map_name, len(BARREL_SPOTS[map_name])))


def main():
    make_toon()
    make_glow()
    make_outline()
    build_if_needed("L_Transition", build_transition)
    build_if_needed("L_Greenhouse", build_greenhouse)
    build_if_needed("L_Clocktower", build_clocktower)
    build_if_needed("L_MainMenu", build_menu)
    build_if_needed("L_Lobby", build_lobby)
    add_barrels_if_missing("L_Greenhouse")
    add_barrels_if_missing("L_Clocktower")
    log("content done")


main()
