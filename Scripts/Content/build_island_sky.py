"""
Night sky and surroundings for the floating island in the CURRENTLY OPEN level (L_CustomCastle):
  - a sky dome: Epic's sky sphere with a night-tuned copy of the Dreamscape panning-cloud sky (zenith/horizon
    gradient, stars, slow clouds, the moon where the MoonLight comes from). The copy is flagged "Is Sky", so the
    height fog doesn't flatten it.
  - a sea of soft clouds below the island (wide horizontal sheets on two levels) and cloud puffs hugging the
    island's underside (crossed cards, so they read from above and from the side)
  - distant floating rocks: small copies of the island and upside-down rock spires, far out at varied heights
  - the existing ExponentialHeightFog retuned: clear around the island, thickening down towards the clouds,
    tinted like the horizon, glowing towards the moon
  - floating magical particles around the island (Crystal_cave NS_fyling_particle)

Run in the open editor after build_floating_island.py (Tools > Execute Python Script, or exec over MCP).
Re-running replaces what an earlier run made (outliner folder IslandSky) and re-applies the fog settings.
"""
import math
import random

import unreal

SEED = 51
FOLDER = "IslandSky"
MAT_DIR = "/Game/PAB/Materials/Island"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(SEED)

SKY_SPHERE = "/Game/Kobo_Nature/EpicGamesContent/SkySphere/SM_SkySphere"     # radius 4096 at scale 1
SKY_SRC = "/Game/DreamscapeSeries/SharedResources/Materials/Terrain/M_Sky_Panning_Clouds_Stylized"
SKY_MASTER = MAT_DIR + "/M_IslandSky_v1"
SKY_MI = MAT_DIR + "/MI_IslandNightSky_v1"
CLOUD_MASTER = MAT_DIR + "/M_IslandCloud_v2"
CLOUD_MI_PUFF = MAT_DIR + "/MI_IslandCloudPuff_v2"
CLOUD_MI_SHEET = MAT_DIR + "/MI_IslandCloudSheet_v2"
OLD_ASSETS = [MAT_DIR + "/MI_IslandCloudPuff_v1", MAT_DIR + "/MI_IslandCloudSheet_v1", MAT_DIR + "/M_IslandCloud_v1"]
PLANE = "/Engine/BasicShapes/Plane"                                         # 100 x 100, faces +Z
ISLAND_MESH = "/Game/PAB/Meshes/FloatingIsland/SM_FloatingIsland_Terrain"
SPIRES = ["/Game/Kobo_Nature/Meshes/SM-Rocks/SM-Rock-%02d" % i for i in (2, 6, 9)]
PARTICLES = "/Game/Crystal_cave/Fx/NS_fyling_particle"

# palette (linear)
ZENITH = (0.002, 0.004, 0.022)
HORIZON = (0.06, 0.03, 0.13)
SKY_CLOUDS = (0.045, 0.035, 0.10)
MOON = (1.0, 0.95, 1.15)
FOG = (0.025, 0.02, 0.065)
FOG_MOON_GLOW = (0.08, 0.06, 0.14)
CLOUD_TOP = (0.42, 0.36, 0.78)
CLOUD_BOTTOM = (0.07, 0.05, 0.18)


def log(msg):
    unreal.log_warning("[PAB sky] " + str(msg))


def wire(src, out, dst, inp):
    mel.connect_material_expressions(src, out, dst, inp)


def expr(mat, cls, x, y, **props):
    e = mel.create_material_expression(mat, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


# ---------------------------------------------------------------- materials (built once per version)
def ensure_sky_material():
    if not eal.does_asset_exist(SKY_MASTER):
        eal.duplicate_asset(SKY_SRC, SKY_MASTER)
        m = unreal.load_asset(SKY_MASTER)
        m.set_editor_property("is_sky", True)          # fog and atmosphere leave it alone
        mel.recompile_material(m)
        eal.save_asset(SKY_MASTER, only_if_is_dirty=False)
    if not eal.does_asset_exist(SKY_MI):
        factory = unreal.MaterialInstanceConstantFactoryNew()
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            SKY_MI.rsplit("/", 1)[1], MAT_DIR, unreal.MaterialInstanceConstant, factory)
        mel.set_material_instance_parent(mi, unreal.load_asset(SKY_MASTER))
        eal.save_asset(SKY_MI, only_if_is_dirty=False)
    mi = unreal.load_asset(SKY_MI)
    # (re)apply the night look every run, so tweaks above take effect without a new version
    moon = moon_direction()
    vec = {"Zenith Color": ZENITH, "Horizon color": HORIZON, "Cloud color": SKY_CLOUDS, "Sun color": MOON,
           "Overall Color": (1.0, 1.0, 1.0), "Light direction": tuple(-c for c in moon)}
    for k, v in vec.items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1.0))
    sc = {"Stars brightness": 1.1, "Sun Radius": 0.0016, "Sun brightness": 18.0, "Cloud opacity": 0.55,
          "Cloud speed": 0.02, "Horizon Falloff": 2.2}
    for k, v in sc.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    eal.save_asset(SKY_MI, only_if_is_dirty=False)
    return mi


def ensure_cloud_material():
    """Soft, unlit translucent cloud card: texture alpha * Opacity, colour from BottomColor to TopColor by the
    texture's brightness, soft where it meets geometry (depth fade)."""
    if not eal.does_asset_exist(CLOUD_MASTER):
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            CLOUD_MASTER.rsplit("/", 1)[1], MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property("two_sided", True)
        tex = expr(m, unreal.MaterialExpressionTextureSampleParameter2D, -800, 0, parameter_name="CloudTexture",
                   texture=unreal.load_asset("/Game/DreamscapeSeries/SharedResources/Textures/Effects/T_Cloud_Mask"))
        top = expr(m, unreal.MaterialExpressionVectorParameter, -800, 300, parameter_name="TopColor",
                   default_value=unreal.LinearColor(*CLOUD_TOP, 1.0))
        bottom = expr(m, unreal.MaterialExpressionVectorParameter, -800, 450, parameter_name="BottomColor",
                      default_value=unreal.LinearColor(*CLOUD_BOTTOM, 1.0))
        opacity = expr(m, unreal.MaterialExpressionScalarParameter, -800, 600, parameter_name="Opacity",
                       default_value=0.6)
        fade = expr(m, unreal.MaterialExpressionScalarParameter, -800, 700, parameter_name="FadeDistance",
                    default_value=300.0)
        col = expr(m, unreal.MaterialExpressionLinearInterpolate, -400, 300)
        wire(bottom, "", col, "A")
        wire(top, "", col, "B")
        wire(tex, "R", col, "Alpha")
        mel.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        # radial falloff from the card centre: the cloud textures don't fade to zero at their borders
        uv = expr(m, unreal.MaterialExpressionTextureCoordinate, -1100, 800)
        centre = expr(m, unreal.MaterialExpressionConstant2Vector, -1100, 900, r=0.5, g=0.5)
        dist = expr(m, unreal.MaterialExpressionDistance, -950, 850)
        wire(uv, "", dist, "A")
        wire(centre, "", dist, "B")
        inv = expr(m, unreal.MaterialExpressionMultiply, -800, 850, const_b=2.0)
        wire(dist, "", inv, "A")
        one_minus = expr(m, unreal.MaterialExpressionOneMinus, -680, 850)
        wire(inv, "", one_minus, "")
        sat = expr(m, unreal.MaterialExpressionSaturate, -580, 850)
        wire(one_minus, "", sat, "")
        radial = expr(m, unreal.MaterialExpressionPower, -480, 850, const_exponent=1.6)
        wire(sat, "", radial, "Base")
        ra = expr(m, unreal.MaterialExpressionMultiply, -550, 550)
        wire(tex, "R", ra, "A")
        wire(radial, "", ra, "B")
        a = expr(m, unreal.MaterialExpressionMultiply, -400, 600)
        wire(ra, "", a, "A")
        wire(opacity, "", a, "B")
        df = expr(m, unreal.MaterialExpressionDepthFade, -200, 650)
        names = [str(n) for n in mel.get_material_expression_input_names(df)]
        wire(a, "", df, names[0])
        wire(fade, "", df, names[1])
        mel.connect_material_property(df, "", unreal.MaterialProperty.MP_OPACITY)
        mel.recompile_material(m)
        eal.save_asset(CLOUD_MASTER, only_if_is_dirty=False)
    out = {}
    for path, tex_path, opacity in [
            (CLOUD_MI_PUFF, "/Game/DreamscapeSeries/SharedResources/Textures/Effects/T_Cloud_Mask", 0.55),
            (CLOUD_MI_SHEET, "/Game/DreamscapeSeries/DreamscapeMeadows/Textures/Effects/T_Cloud_Background", 0.75)]:
        if not eal.does_asset_exist(path):
            mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                path.rsplit("/", 1)[1], MAT_DIR, unreal.MaterialInstanceConstant,
                unreal.MaterialInstanceConstantFactoryNew())
            mel.set_material_instance_parent(mi, unreal.load_asset(CLOUD_MASTER))
            mel.set_material_instance_texture_parameter_value(mi, "CloudTexture", unreal.load_asset(tex_path))
            mel.set_material_instance_scalar_parameter_value(mi, "Opacity", opacity)
            eal.save_asset(path, only_if_is_dirty=False)
        out[path] = unreal.load_asset(path)
    return out


# ---------------------------------------------------------------- helpers
def moon_direction():
    """Unit vector from the world towards the moon (opposite of the MoonLight's travel direction)."""
    for a in actor_sub.get_all_level_actors():
        if a.get_actor_label() == "MoonLight":
            f = a.get_actor_forward_vector()
            return (-f.x, -f.y, -f.z)
    return (0.7, -0.2, 0.67)


def spawn(mesh_path, loc, rot, scale, label, sub="", material=None, shadows=False):
    a = actor_sub.spawn_actor_from_object(unreal.load_asset(mesh_path), unreal.Vector(*loc), rot)
    a.set_actor_scale3d(unreal.Vector(*scale) if isinstance(scale, (tuple, list)) else unreal.Vector(scale, scale, scale))
    a.set_actor_label(label)
    a.set_folder_path(FOLDER + ("/" + sub if sub else ""))
    comp = a.static_mesh_component
    comp.set_collision_profile_name("NoCollision")
    comp.set_editor_property("cast_shadow", shadows)
    if material is not None:
        for i in range(comp.get_num_materials()):
            comp.set_material(i, material)
    return a


def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


# ---------------------------------------------------------------- pieces
def build_sky():
    mi = ensure_sky_material()
    a = spawn(SKY_SPHERE, (0, 0, 0), unreal.Rotator(0, 0, 0), 25.0, "NightSky", material=mi)   # ~1 km radius
    try:
        a.static_mesh_component.set_editor_property("affect_distance_field_lighting", False)
    except Exception:
        pass


# The game camera (APABRider::CameraBoom) has a fixed world rotation: pitch -58, yaw -90 (looking north, -Y).
# Cloud cards all face it, with their long axis along the screen's horizontal (world X), so they read as soft
# clouds from the gameplay view instead of slivers at random angles.
CAMERA_PITCH, CAMERA_YAW = -58.0, -90.0
CARD_SPIN = 6.0     # max random spin in the card plane, degrees


def camera_facing(spin=0.0):
    p, y = math.radians(CAMERA_PITCH), math.radians(CAMERA_YAW)
    fwd = unreal.Vector(math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p))
    normal = unreal.Vector(-fwd.x, -fwd.y, -fwd.z)                     # card faces back towards the camera
    base = unreal.MathLibrary.make_rot_from_zx(normal, unreal.Vector(1.0, 0.0, 0.0))   # long axis = world X
    if not spin:
        return base
    return unreal.MathLibrary.compose_rotators(base, unreal.MathLibrary.rotator_from_axis_and_angle(normal, spin))


def build_clouds():
    mats = ensure_cloud_material()
    sheet, puff = mats[CLOUD_MI_SHEET], mats[CLOUD_MI_PUFF]
    n = 0
    # sea of clouds: two loose layers of wide cards far below
    for layer_z, count, size in [(-5200.0, 34, (35.0, 75.0)), (-7600.0, 30, (55.0, 110.0))]:
        for _ in range(count):
            a = rng.uniform(0, math.tau)
            r = rng.uniform(1500.0, 26000.0)
            x, y = math.cos(a) * r, math.sin(a) * r
            s = rng.uniform(*size)
            spawn(PLANE, (x, y, layer_z + rng.uniform(-500, 500)), camera_facing(rng.uniform(-CARD_SPIN, CARD_SPIN)),
                  (s, s * rng.uniform(0.45, 0.7), 1.0), "CloudSheet_%02d" % n, "Clouds", sheet)
            n += 1
    # puffs drifting around the island's underside: one card each, plus a smaller one just behind for depth
    for i in range(22):
        a = rng.uniform(0, math.tau)
        r = rng.uniform(1200.0, 4200.0)
        x, y = math.cos(a) * r * 1.2, math.sin(a) * r
        z = rng.uniform(-3600.0, -1200.0) if r < 3000 else rng.uniform(-2600.0, -600.0)
        s = rng.uniform(9.0, 18.0)
        rot = camera_facing(rng.uniform(-CARD_SPIN, CARD_SPIN))
        spawn(PLANE, (x, y, z), rot, (s * 1.6, s, 1.0), "CloudPuff_%02d_a" % i, "Clouds", puff)
        back = unreal.MathLibrary.get_up_vector(rot) * -(s * 25.0)      # further from the camera
        side = unreal.MathLibrary.get_forward_vector(rot) * rng.uniform(-s * 35.0, s * 35.0)
        spawn(PLANE, (x + back.x + side.x, y + back.y + side.y, z + back.z + side.z),
              camera_facing(rng.uniform(-CARD_SPIN, CARD_SPIN)), (s * 1.2, s * 0.8, 1.0),
              "CloudPuff_%02d_b" % i, "Clouds", puff)


def build_distant_rocks():
    n = 0
    for i in range(9):      # little floating islets: the island mesh itself, much smaller, at distance
        a = (i + rng.uniform(0.15, 0.85)) / 9 * math.tau
        r = rng.uniform(7000.0, 15000.0)
        s = rng.uniform(0.18, 0.4)
        z = rng.uniform(-2500.0, 2500.0)
        spawn(ISLAND_MESH, (math.cos(a) * r, math.sin(a) * r, z),
              unreal.Rotator(roll=rng.uniform(-6, 6), pitch=rng.uniform(-6, 6), yaw=rng.uniform(0, 360)), s,
              "DistantIslet_%02d" % i, "DistantRocks", shadows=False)
        # a few loose rocks floating around each islet
        for _ in range(rng.randint(2, 4)):
            ox, oy = rng.uniform(-900, 900) * s * 6, rng.uniform(-900, 900) * s * 6
            spawn(rng.choice(SPIRES), (math.cos(a) * r + ox, math.sin(a) * r + oy, z + rng.uniform(-900, 300) * s * 6),
                  unreal.Rotator(roll=rng.uniform(-30, 30), pitch=180.0 + rng.uniform(-30, 30), yaw=rng.uniform(0, 360)),
                  rng.uniform(0.3, 0.9) * s * 6, "DistantRock_%02d" % n, "DistantRocks")
            n += 1
    for i in range(14):     # single drifting rock spires, closer in
        a = rng.uniform(0, math.tau)
        r = rng.uniform(5000.0, 12000.0)
        spawn(rng.choice(SPIRES), (math.cos(a) * r, math.sin(a) * r, rng.uniform(-3000.0, 2500.0)),
              unreal.Rotator(roll=rng.uniform(-25, 25), pitch=180.0 + rng.uniform(-25, 25), yaw=rng.uniform(0, 360)),
              rng.uniform(0.5, 1.4), "FloatingRock_%02d" % i, "DistantRocks")


def tune_fog():
    for a in actor_sub.get_all_level_actors():
        if isinstance(a, unreal.ExponentialHeightFog):
            a.set_actor_location(unreal.Vector(0, 0, -1500.0), False, False)
            c = a.component
            c.set_editor_property("fog_density", 0.007)
            c.set_editor_property("fog_height_falloff", 0.18)       # clear above the island, thick by the clouds
            c.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(*FOG, 1.0))
            c.set_editor_property("directional_inscattering_luminance", unreal.LinearColor(*FOG_MOON_GLOW, 1.0))
            c.set_editor_property("directional_inscattering_exponent", 6.0)
            c.set_editor_property("start_distance", 2500.0)          # the island itself stays crisp
            c.set_editor_property("fog_max_opacity", 0.7)
            log("fog tuned on " + a.get_actor_label())


def build_particles():
    system = unreal.load_asset(PARTICLES)
    if system is None:
        log("particle system missing: " + PARTICLES)
        return
    spots = [(0, 0, 250), (-1100, 300, 220), (900, 350, 250), (-300, -800, 300), (1300, -500, 220),
             (-1500, -100, 260), (300, 900, 230), (-700, 1000, 240)]
    for i, (x, y, z) in enumerate(spots):
        a = actor_sub.spawn_actor_from_object(system, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
        a.set_actor_label("MagicMotes_%02d" % i)
        a.set_folder_path(FOLDER + "/Particles")
        a.set_actor_scale3d(unreal.Vector(1.5, 1.5, 1.0))     # half the spread of the first version


def delete_old_assets():
    for path in OLD_ASSETS:
        if eal.does_asset_exist(path):
            try:
                eal.delete_asset(path)
            except Exception as exc:
                log("kept %s (%s)" % (path, exc))


def build():
    clear_previous()
    delete_old_assets()
    build_sky()
    build_clouds()
    build_distant_rocks()
    tune_fog()
    build_particles()
    log("sky and surroundings built")


build()
