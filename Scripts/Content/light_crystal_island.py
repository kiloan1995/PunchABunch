"""
World lighting for the crystal castle island in the CURRENTLY OPEN level (L_CrystalCastle), after the artboard
Artboard/styles_07.jpg: a moonlit night. A huge pale-cream full moon stands high in the north behind the island,
the sky is indigo to violet with soft lavender clouds, everything in shade is violet, and violet mist fills the
depths below the island. Pushed darker than the artboard for a menacing mood (2026-12-11): a cold, dim moon, a weak
skylight, ink-violet mist instead of a bright lavender haze, hard contrast, so the blood-crimson foliage
(scatter_crystal_plants.py) stands out against near-black rock.

  - Moon: a directional light from the north-north-east, behind the island as the game camera sees it (the camera
    looks north). The plateau and the tops of rocks get warm cream light and the cliff edges catch rim light,
    while the cliff faces towards the camera stay in violet shade, as in the artboard.
  - Skylight: real-time capture of the night sky, tinted lavender, with a violet lower hemisphere so the undersides
    don't go black.
  - Night sky dome: Epic's sky sphere with a child of the night sky material made for L_CustomCastle
    (build_island_sky.py), recoloured: the moon is big and cream-yellow and sits where the moonlight comes from.
  - Height fog, set up like L_FloatingDesert and L_CustomCastle (hand-tuned there): a dense layer with a steep
    falloff whose base sits just above the plateau, so the fog thickens quickly down the cliffs and the island's
    underside sinks into violet mist (depth, not just a coloured background). Volumetric fog on, lit by the moon
    and the skylight.
  - Post process: soft bloom (moon glints on the pond), violet-tinted shadows, a light vignette.

Everything is movable: the project has no static lighting or Lumen (DGI method none, SSR reflections), and
exposure is fixed (no auto exposure), so the intensities below are the final brightness.

Run in the open editor (Tools > Execute Python Script, or exec over MCP) after build_crystal_island.py.
Re-running replaces what an earlier run made (outliner folder CrystalLighting).
"""
import math

import unreal

FOLDER = "CrystalLighting"
MAT_DIR = "/Game/PAB/Materials/CrystalIsland"
SKY_SPHERE = "/Game/Kobo_Nature/EpicGamesContent/SkySphere/SM_SkySphere"     # radius 4096 at scale 1
SKY_PARENT = "/Game/PAB/Materials/Island/M_IslandSky_v1"                     # night sky made by build_island_sky.py
SKY_MI = MAT_DIR + "/MI_CrystalNightSky"

# Moon: high in the north, a little to the right (east) of the island as the camera sees it
MOON_PITCH = -44.0                   # light travels down at this angle
MOON_YAW = 108.0                     # travels towards the south-south-west (+Y, slightly -X)
MOON_LUX = 1.8
MOON_COLOUR = (0.74, 0.78, 1.0)      # cold blue-white moonlight
SKY_LIGHT = 0.55                     # weak: the shade stays dark (it was 1.4, a bright lavender haze)
SKY_TINT = (0.72, 0.7, 1.0)
LOWER_HEMI = (0.05, 0.025, 0.08)

# Sky dome palette (linear)
ZENITH = (0.002, 0.002, 0.01)
HORIZON = (0.03, 0.018, 0.048)
SKY_CLOUDS = (0.07, 0.045, 0.11)
MOON_DISC = (1.0, 0.88, 0.6)

# Height fog: the same layer as the other arenas (L_FloatingDesert, L_CustomCastle), recoloured for the night
FOG_Z = 555.0                        # fog height: just above the plateau (z ~ 0)
FOG_DENSITY = 0.05
FOG_FALLOFF = 1.585                  # steep: thin at the camera, thick a few metres below the plateau
FOG_MAX_OPACITY = 0.8
FOG = (0.035, 0.022, 0.055)            # ink-violet mist (the desert's is a dusky pink 0.55, 0.36, 0.42)
FOG_MOON_GLOW = (0.16, 0.11, 0.11)     # faint glow looking towards the moon
FOG_GLOW_EXPONENT = 6.0
FOG_GLOW_START = 10000.0

# Volumetric fog (on the height fog), as in the other arenas, and how strongly the lights scatter in it
MOON_VOLUMETRIC = 1.0
SKY_VOLUMETRIC = 1.0
VOL_SCATTER_G = 0.2
VOL_ALBEDO = (0.6, 0.55, 0.78)       # darker, violet (the other arenas use white)
VOL_EMISSIVE = (0.0, 0.0, 0.0)
VOL_EXTINCTION = 1.0
VOL_START = 0.0
VOL_DISTANCE = 6000.0

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def log(msg):
    unreal.log_warning("[PAB crystal lighting] " + str(msg))


def spawn(cls, loc, rot=None, label=""):
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), rot or unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    a.set_folder_path(FOLDER)
    return a


def linear(rgb):
    return unreal.LinearColor(*rgb, 1.0)


def moon_rotator():
    return unreal.Rotator(roll=0.0, pitch=MOON_PITCH, yaw=MOON_YAW)


def towards_moon():
    """Unit vector from the world towards the moon (opposite of the moonlight's travel direction)."""
    f = unreal.MathLibrary.get_forward_vector(moon_rotator())
    return (-f.x, -f.y, -f.z)


def build_sky_material():
    if eal.does_asset_exist(SKY_MI):
        mi = unreal.load_asset(SKY_MI)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            SKY_MI.rsplit("/", 1)[1], MAT_DIR, unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, unreal.load_asset(SKY_PARENT))
    mel.clear_all_material_instance_parameters(mi)
    for k, v in {"Zenith Color": ZENITH, "Horizon color": HORIZON, "Cloud color": SKY_CLOUDS,
                 "Sun color": MOON_DISC, "Overall Color": (1.0, 1.0, 1.0),
                 "Light direction": tuple(-c for c in towards_moon())}.items():
        mel.set_material_instance_vector_parameter_value(mi, k, linear(v))
    for k, v in {"Stars brightness": 0.7, "Sun Radius": 0.04, "Sun brightness": 14.0, "Cloud opacity": 0.7,
                 "Cloud speed": 0.015, "Horizon Falloff": 2.0}.items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    mel.update_material_instance(mi)
    eal.save_asset(SKY_MI, only_if_is_dirty=False)
    return mi


def clear_previous():
    for a in actor_sub.get_all_level_actors():
        if str(a.get_folder_path()).startswith(FOLDER):
            actor_sub.destroy_actor(a)


def light():
    clear_previous()

    moon = spawn(unreal.DirectionalLight, (0, 0, 3000), moon_rotator(), "MoonLight")
    c = moon.light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity", MOON_LUX)
    c.set_editor_property("light_color", unreal.Color(r=int(255 * MOON_COLOUR[0]), g=int(255 * MOON_COLOUR[1]),
                                                      b=int(255 * MOON_COLOUR[2]), a=255))
    c.set_editor_property("light_source_angle", 1.5)          # soft moon shadows
    c.set_editor_property("atmosphere_sun_light", False)      # no sky atmosphere: the night sky is a dome
    c.set_editor_property("dynamic_shadow_distance_movable_light", 12000.0)
    c.set_editor_property("cast_shadows", True)
    c.set_editor_property("volumetric_scattering_intensity", MOON_VOLUMETRIC)    # moon shafts in the mist
    c.set_editor_property("cast_volumetric_shadow", True)

    sky = spawn(unreal.SkyLight, (0, 0, 3000), label="SkyLight")
    c = sky.light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("real_time_capture", True)
    c.set_editor_property("intensity", SKY_LIGHT)
    c.set_editor_property("light_color", unreal.Color(r=int(255 * SKY_TINT[0]), g=int(255 * SKY_TINT[1]),
                                                      b=int(255 * SKY_TINT[2]), a=255))
    c.set_editor_property("lower_hemisphere_is_black", False)
    c.set_editor_property("lower_hemisphere_color", linear(LOWER_HEMI))
    c.set_editor_property("volumetric_scattering_intensity", SKY_VOLUMETRIC)

    dome = actor_sub.spawn_actor_from_object(unreal.load_asset(SKY_SPHERE), unreal.Vector(0, 0, 0))
    dome.set_actor_label("NightSky")
    dome.set_folder_path(FOLDER)
    dome.set_actor_scale3d(unreal.Vector(25.0, 25.0, 25.0))   # ~1 km radius
    dc = dome.static_mesh_component
    dc.set_material(0, build_sky_material())
    dc.set_collision_profile_name("NoCollision")
    dc.set_editor_property("cast_shadow", False)

    fog = spawn(unreal.ExponentialHeightFog, (0, 0, FOG_Z), label="HeightFog")
    c = fog.component
    c.set_editor_property("fog_density", FOG_DENSITY)
    c.set_editor_property("fog_height_falloff", FOG_FALLOFF)
    c.set_editor_property("fog_inscattering_luminance", linear(FOG))
    c.set_editor_property("directional_inscattering_luminance", linear(FOG_MOON_GLOW))
    c.set_editor_property("directional_inscattering_exponent", FOG_GLOW_EXPONENT)
    c.set_editor_property("directional_inscattering_start_distance", FOG_GLOW_START)
    c.set_editor_property("start_distance", 0.0)
    c.set_editor_property("fog_max_opacity", FOG_MAX_OPACITY)
    # volumetric fog: lit by the moon and the skylight, shadowed by the island and its rock pillars
    c.set_editor_property("enable_volumetric_fog", True)
    c.set_editor_property("volumetric_fog_scattering_distribution", VOL_SCATTER_G)
    c.set_editor_property("volumetric_fog_albedo", unreal.Color(r=int(255 * VOL_ALBEDO[0]), g=int(255 * VOL_ALBEDO[1]),
                                                                b=int(255 * VOL_ALBEDO[2]), a=255))
    c.set_editor_property("volumetric_fog_emissive", linear(VOL_EMISSIVE))
    c.set_editor_property("volumetric_fog_extinction_scale", VOL_EXTINCTION)
    c.set_editor_property("volumetric_fog_start_distance", VOL_START)
    c.set_editor_property("volumetric_fog_distance", VOL_DISTANCE)

    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="PostProcess")
    pp.set_editor_property("unbound", True)
    s = pp.get_editor_property("settings")
    for prop, value in (("bloom_intensity", 0.9), ("bloom_threshold", 0.8), ("vignette_intensity", 0.7),
                        ("ambient_occlusion_intensity", 0.7), ("ambient_occlusion_radius", 160.0),
                        ("color_contrast", unreal.Vector4(1.15, 1.15, 1.15, 1.0)),
                        ("color_saturation", unreal.Vector4(1.0, 0.9, 1.0, 1.0)),
                        ("color_gain_shadows", unreal.Vector4(0.82, 0.76, 0.98, 1.0)),
                        ("color_gain_highlights", unreal.Vector4(1.04, 1.0, 0.94, 1.0))):
        s.set_editor_property("override_" + prop, True)
        s.set_editor_property(prop, value)
    pp.set_editor_property("settings", s)

    sky.light_component.recapture_sky()
    log("moonlight, skylight, night sky, fog and post process placed")


if not globals().get("NO_LIGHT"):
    light()
