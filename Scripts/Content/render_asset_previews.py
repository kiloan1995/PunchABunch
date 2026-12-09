"""
Renders a preview of every static mesh in the project (all of /Game) into Saved/AssetPreviews.

Run it through Scripts/Content/render_asset_previews.ps1 (launches the editor, then builds contact sheets),
or by hand in an open editor via Tools > Execute Python Script (opens a new unsaved map; save your work first).
It runs inside the full editor (not a commandlet) so shaders compile and textures stream in between frames.

Every StaticMesh asset in every subfolder of the root is included. Per mesh it writes:
  <out>/<TopFolder>/<Sub_Folder_Path>__<Mesh>.png   two views side by side: 3/4 view and front view
(<TopFolder> = first folder below /Game, <Sub_Folder_Path> = the full rest of the folder path, so equally named
meshes in different folders never collide; very long names are shortened to "<hash>_<Mesh>").
Also <out>/index.json with path, size (cm), triangle count, nanite flag and materials for every mesh, and
<out>/failed.json listing meshes that could not be loaded or rendered (one failure never stops the run).

Already rendered meshes are skipped, so re-running after adding assets only renders the new ones.
Set PAB_PREVIEW_FORCE=1 to render everything again. PAB_PREVIEW_ROOT limits it to one content folder (default /Game).
"""
import hashlib
import json
import math
import os

import unreal

ROOT = os.environ.get("PAB_PREVIEW_ROOT", "/Game")
FORCE = os.environ.get("PAB_PREVIEW_FORCE", "0") == "1"
# Set by the .ps1 runner (its own editor instance). Run by hand inside an open editor, the editor stays open.
QUIT_WHEN_DONE = os.environ.get("PAB_PREVIEW_QUIT", "0") == "1"
OUT_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "AssetPreviews")
VIEW_SIZE = 640
FOV = 30.0
WARMUP_FRAMES = 90      # first asset: let the base materials compile
SETTLE_FRAMES = 25      # per mesh: texture streaming / Nanite
MIN_SIZE_FOR_FIGURE = 50.0  # cm; smaller meshes are framed without the scale figure
FIGURE_HEIGHT = 180.0   # cm, grey "person" cylinder for scale

# Two camera views (yaw, pitch) looking at the mesh: 3/4 from above, and straight from the front.
VIEWS = [(-135.0, -28.0), (-90.0, -4.0)]

eal = unreal.EditorAssetLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def log(msg):
    unreal.log_warning("PABPREVIEW " + msg)


def find_meshes():
    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    reg.wait_for_completion()
    out = []
    for data in reg.get_assets_by_path(ROOT, recursive=True):
        if str(data.asset_class_path.asset_name) != "StaticMesh":
            continue
        pkg = str(data.package_name)
        # Folders below /Game, without the package itself: e.g. [Kobo_Nature, Meshes, Rocks].
        rel = pkg[len("/Game"):].strip("/").split("/")[:-1] if pkg.startswith("/Game/") else pkg.strip("/").split("/")[:-1]
        # Top-level content folder is the category; the full remaining folder path groups the mesh, so meshes
        # with the same name in different subfolders never share an output file.
        category = rel[0] if rel else "Root"
        folder = "_".join(rel[1:]) if len(rel) > 1 else "_root"
        out.append({"package": pkg, "object": pkg + "." + str(data.asset_name),
                    "name": str(data.asset_name), "category": category, "folder": folder})
    out.sort(key=lambda m: (m["category"], m["folder"], m["name"]))
    return out


def _safe(text):
    # Plain ASCII file names: some asset folders contain emoji / dashes that trip up Windows tools.
    return "".join(c if (c.isascii() and (c.isalnum() or c in "-_.")) else "_" for c in text)


MAX_BASE_NAME = 120  # keeps <out>/_views/<Category>/<name>__v0.png well under the Windows 260-char path limit


def base_name(m):
    name = _safe("%s__%s" % (m["folder"], m["name"]))
    if len(name) > MAX_BASE_NAME:
        # Deep folder paths: keep the mesh name readable, make it unique with a hash of the full object path.
        digest = hashlib.sha1(m["object"].encode("utf-8")).hexdigest()[:8]
        tail = _safe(m["name"])[:MAX_BASE_NAME - 10]
        name = "%s_%s" % (digest, tail)
    return name


def output_file(m):
    return os.path.join(OUT_DIR, _safe(m["category"]), base_name(m) + ".png")


def view_file(m, view_index):
    return os.path.join(OUT_DIR, "_views", _safe(m["category"]), "%s__v%d.png" % (base_name(m), view_index))


class Renderer:
    def __init__(self):
        self.meshes = find_meshes()
        self.index_path = os.path.join(OUT_DIR, "index.json")
        self.index = {}
        if os.path.exists(self.index_path) and not FORCE:
            with open(self.index_path, "r", encoding="utf-8") as f:
                self.index = {e["object"]: e for e in json.load(f)}
        # Forget meshes that no longer exist (deleted assets) and entries written under an older naming scheme.
        current = {m["object"]: m for m in self.meshes}
        self.index = {k: e for k, e in self.index.items()
                      if k in current and e.get("preview") == self._preview_rel(current[k])}
        # Not rendered yet = neither the joined preview nor both raw views exist (a hand run in the editor leaves
        # only the views until the .ps1 -SheetsOnly step joins them).
        self.todo = [m for m in self.meshes if FORCE or not self._rendered(m)]
        self.failed = []
        self.failed_path = os.path.join(OUT_DIR, "failed.json")
        log("%d static meshes under %s, %d to render -> %s" % (len(self.meshes), ROOT, len(self.todo), OUT_DIR))
        self.state = "setup"
        self.wait = 0
        self.current = None
        self.actor = None
        self.views_done = []
        self.handle = None

    @staticmethod
    def _preview_rel(m):
        return os.path.relpath(output_file(m), OUT_DIR).replace("\\", "/")

    def _rendered(self, m):
        if m["object"] not in self.index:
            return False
        if os.path.exists(output_file(m)):
            return True
        return all(os.path.exists(view_file(m, i)) for i in range(len(VIEWS)))

    # ------------------------------------------------------------------ scene
    def build_scene(self):
        # Unsaved blank map (/Temp/Untitled_N); nothing is written to disk.
        unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        self.world = editor_sub.get_editor_world()
        if not self.world.get_path_name().startswith("/Temp/"):
            # Never spawn the preview setup into a real map.
            raise RuntimeError("could not open a temporary map (now in %s)" % self.world.get_path_name())
        sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500), unreal.Rotator(0, -50, -40))
        sun.light_component.set_intensity(3.142)
        sun.light_component.set_editor_property("atmosphere_sun_light", True)
        actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
        sky = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 300))
        sky.light_component.set_editor_property("real_time_capture", True)
        sky.light_component.set_intensity(1.5)

        floor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, -1))
        floor.static_mesh_component.set_static_mesh(eal.load_asset("/Engine/BasicShapes/Plane.Plane"))
        floor.set_actor_scale3d(unreal.Vector(400, 400, 1))
        floor.static_mesh_component.set_material(0, eal.load_asset("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"))

        self.figure = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
        self.figure.static_mesh_component.set_static_mesh(eal.load_asset("/Engine/BasicShapes/Cylinder.Cylinder"))
        self.figure.set_actor_scale3d(unreal.Vector(0.45, 0.45, FIGURE_HEIGHT / 100.0))

        self.rt = unreal.RenderingLibrary.create_render_target2d(self.world, VIEW_SIZE, VIEW_SIZE, unreal.TextureRenderTargetFormat.RTF_RGBA8)
        self.cap_actor = actor_sub.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(0, 0, 0))
        cap = self.cap_actor.capture_component2d
        cap.set_editor_property("texture_target", self.rt)
        cap.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        cap.set_editor_property("capture_every_frame", False)
        cap.set_editor_property("capture_on_movement", False)
        cap.set_editor_property("fov_angle", FOV)
        # Auto exposure off: fixed exposure, min = max brightness = 1.
        flags = list(cap.get_editor_property("show_flag_settings"))
        eye = unreal.EngineShowFlagsSetting()
        eye.set_editor_property("show_flag_name", "EyeAdaptation")
        eye.set_editor_property("enabled", False)
        flags.append(eye)
        cap.set_editor_property("show_flag_settings", flags)
        pps = cap.get_editor_property("post_process_settings")
        pps.set_editor_property("override_auto_exposure_method", True)
        pps.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
        pps.set_editor_property("override_auto_exposure_min_brightness", True)
        pps.set_editor_property("auto_exposure_min_brightness", 1.0)
        pps.set_editor_property("override_auto_exposure_max_brightness", True)
        pps.set_editor_property("auto_exposure_max_brightness", 1.0)
        pps.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
        pps.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
        pps.set_editor_property("override_auto_exposure_bias", True)
        pps.set_editor_property("auto_exposure_bias", 0.0)
        pps.set_editor_property("override_motion_blur_amount", True)
        pps.set_editor_property("motion_blur_amount", 0.0)
        cap.set_editor_property("post_process_settings", pps)
        cap.set_editor_property("post_process_blend_weight", 1.0)
        self.cap = cap

    # ------------------------------------------------------------------ per mesh
    def place(self, m):
        mesh = eal.load_asset(m["object"])
        if not isinstance(mesh, unreal.StaticMesh):
            self.fail(m, "failed to load (LFS pointer / missing dependency?)")
            return False
        bounds = mesh.get_bounds()
        ext = bounds.box_extent
        org = bounds.origin
        # Stand it on the floor, centered.
        loc = unreal.Vector(-org.x, -org.y, ext.z - org.z)
        self.actor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc)
        comp = self.actor.static_mesh_component
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_static_mesh(mesh)
        comp.prestream_textures(30.0, True)

        size = unreal.Vector(ext.x * 2, ext.y * 2, ext.z * 2)
        use_figure = max(size.x, size.y, size.z) >= MIN_SIZE_FOR_FIGURE
        # Frame the mesh (plus the figure standing beside it, if shown).
        min_x, max_x, min_y, max_y, max_z = -ext.x, ext.x, -ext.y, ext.y, size.z
        if use_figure:
            fx = ext.x + 70.0
            self.figure.set_actor_location(unreal.Vector(fx, 0, FIGURE_HEIGHT * 0.5), False, True)
            max_x = fx + 25.0
            max_z = max(max_z, FIGURE_HEIGHT)
        else:
            self.figure.set_actor_location(unreal.Vector(0, 0, -100000), False, True)
        self.frame_center = unreal.Vector((min_x + max_x) * 0.5, (min_y + max_y) * 0.5, max_z * 0.5)
        half = unreal.Vector((max_x - min_x) * 0.5, (max_y - min_y) * 0.5, max_z * 0.5)
        self.frame_radius = max(10.0, math.sqrt(half.x ** 2 + half.y ** 2 + half.z ** 2))

        materials = []
        for i in range(comp.get_num_materials()):
            mat = comp.get_material(i)
            materials.append(mat.get_path_name() if mat else None)
        tris = 0
        try:
            tris = mesh.get_num_triangles(0)
        except Exception:
            pass
        nanite = False
        try:
            nanite = mesh.get_editor_property("nanite_settings").enabled
        except Exception:
            pass
        self.index[m["object"]] = {
            "object": m["object"], "category": m["category"], "folder": m["folder"], "mesh": m["name"],
            "size_cm": [round(size.x, 1), round(size.y, 1), round(size.z, 1)],
            "pivot_offset_cm": [round(org.x, 1), round(org.y, 1), round(org.z - ext.z, 1)],
            "triangles_lod0": tris, "nanite": nanite, "materials": materials,
            "preview": self._preview_rel(m),
        }
        return True

    def aim(self, yaw, pitch):
        dist = self.frame_radius / math.sin(math.radians(FOV * 0.5)) * 1.05
        rot = unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw)
        fwd = rot.get_forward_vector()
        cam = unreal.Vector(self.frame_center.x - fwd.x * dist, self.frame_center.y - fwd.y * dist, self.frame_center.z - fwd.z * dist)
        self.cap_actor.set_actor_location_and_rotation(cam, rot, False, True)

    def export_view(self, m, view_index):
        path = view_file(m, view_index)
        folder, file_name = os.path.split(path)
        name = file_name[:-len(".png")]
        os.makedirs(folder, exist_ok=True)
        unreal.RenderingLibrary.export_render_target(self.world, self.rt, folder, file_name)
        # Depending on the engine version the exporter may or may not append its own extension.
        for candidate in (path + ".png", os.path.join(folder, name)):
            if not os.path.exists(path) and os.path.exists(candidate):
                os.replace(candidate, path)
        if not os.path.exists(path):
            raise RuntimeError("export produced no file for " + name)
        return path

    def fail(self, m, reason):
        log("FAILED %s: %s" % (m["object"], reason))
        self.failed.append({"object": m["object"], "reason": reason})
        self.index.pop(m["object"], None)

    def save_index(self):
        os.makedirs(OUT_DIR, exist_ok=True)
        with open(self.index_path, "w", encoding="utf-8") as f:
            json.dump(sorted(self.index.values(), key=lambda e: e["object"]), f, indent=1)
        with open(self.failed_path, "w", encoding="utf-8") as f:
            json.dump(self.failed, f, indent=1)

    # ------------------------------------------------------------------ state machine (one step per editor tick)
    def tick(self, _dt):
        try:
            self.step()
        except Exception as e:
            if self.state == "setup" or not self.current:
                # Scene could not be built: nothing can render, never leave the editor hanging.
                log("ERROR %r" % e)
                self.finish()
                return
            # One broken mesh must not stop the run: record it and move on to the next one.
            self.fail(self.current, repr(e))
            self.wait = 0
            self.state = "next"

    def step(self):
        if self.wait > 0:
            self.wait -= 1
            return
        if self.state == "setup":
            self.build_scene()
            self.state = "next"
            self.wait = WARMUP_FRAMES
        elif self.state == "next":
            if self.actor:
                actor_sub.destroy_actor(self.actor)
                self.actor = None
            if not self.todo:
                self.finish()
                return
            self.current = self.todo.pop(0)
            if self.place(self.current):
                self.view_index = 0
                self.state = "capture"
                self.wait = SETTLE_FRAMES
        elif self.state == "capture":
            yaw, pitch = VIEWS[self.view_index]
            self.aim(yaw, pitch)
            self.state = "shoot"
            self.wait = 2
        elif self.state == "shoot":
            self.cap.capture_scene()
            self.state = "export"
            self.wait = 1
        elif self.state == "export":
            self.export_view(self.current, self.view_index)
            self.view_index += 1
            if self.view_index < len(VIEWS):
                self.state = "capture"
            else:
                log("rendered %s (%d left)" % (self.current["object"], len(self.todo)))
                self.save_index()
                self.state = "next"

    def finish(self):
        self.save_index()
        if self.handle:
            unreal.unregister_slate_post_tick_callback(self.handle)
            self.handle = None
        log("done: %d static meshes, %d in index, %d failed (see failed.json) -> %s"
            % (len(self.meshes), len(self.index), len(self.failed), OUT_DIR))
        log("run render_asset_previews.ps1 -SheetsOnly for contact sheets")
        if QUIT_WHEN_DONE:
            unreal.SystemLibrary.quit_editor()


renderer = Renderer()
renderer.handle = unreal.register_slate_post_tick_callback(renderer.tick)
