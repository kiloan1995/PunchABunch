"""
Punch A Bunch - imports the menu art into /Game/PAB/UI.

  Textures/*.png -> /Game/PAB/UI/Textures (UI compression, no mips, never streamed)
  Fonts/*.ttf    -> /Game/PAB/UI/Fonts    (FontFace assets) + /Game/PAB/UI/F_PAB composite font
                    with typefaces Regular / Bold / ExtraBold / Black (Alegreya, SIL OFL 1.1).

Regenerate the PNGs first with generate_ui_art.py (plain Python + pillow). Then run in the open
editor (Tools > Execute Python Script, or MCP execute_python exec), or headless:
  UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<copy of this file>
Safe to re-run: existing assets are re-imported in place.
"""
import os
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else \
    os.path.join(unreal.Paths.project_dir(), "Scripts", "Content", "UI")
TEX_SRC = os.path.join(HERE, "Textures")
FONT_SRC = os.path.join(HERE, "Fonts")
TEX_DST = "/Game/PAB/UI/Textures"
FONT_DST = "/Game/PAB/UI/Fonts"
FONT_ASSET = "/Game/PAB/UI/F_PAB"
TYPEFACES = [("Regular", "Alegreya-Regular"), ("Bold", "Alegreya-Bold"), ("ExtraBold", "Alegreya-ExtraBold"), ("Black", "Alegreya-Black")]

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log_warning("[PAB UI] " + str(msg))


def import_files(files, dest, factory=None):
    tasks = []
    for f in files:
        t = unreal.AssetImportTask()
        t.filename = f
        t.destination_path = dest
        t.replace_existing = True
        t.automated = True
        t.save = False
        if factory is not None:
            t.factory = factory
        tasks.append(t)
    tools.import_asset_tasks(tasks)
    out = []
    for t in tasks:
        out += list(t.imported_object_paths)
    return out


def import_textures():
    pngs = sorted(os.path.join(TEX_SRC, f) for f in os.listdir(TEX_SRC) if f.lower().endswith(".png"))
    paths = import_files(pngs, TEX_DST)
    for p in paths:
        tex = eal.load_asset(p)
        if not isinstance(tex, unreal.Texture2D):
            continue
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("srgb", True)
        eal.save_loaded_asset(tex, False)
    log("textures: %d" % len(paths))


def import_fonts():
    ttfs = [os.path.join(FONT_SRC, f + ".ttf") for _, f in TYPEFACES]
    factory = unreal.FontFileImportFactory()
    paths = import_files(ttfs, FONT_DST, factory)
    for p in paths:
        a = eal.load_asset(p)
        if isinstance(a, unreal.FontFace):
            a.set_editor_property("loading_policy", unreal.FontLoadingPolicy.INLINE)
            a.set_editor_property("hinting", unreal.FontHinting.AUTO)
            eal.save_loaded_asset(a, False)
        elif isinstance(a, unreal.Font):  # batch import may create one Font per face; we only keep F_PAB
            eal.delete_asset(p)
    log("font faces: %s" % paths)

    font = eal.load_asset(FONT_ASSET) if eal.does_asset_exist(FONT_ASSET) else None
    if font is None:
        font = tools.create_asset("F_PAB", "/Game/PAB/UI", unreal.Font, unreal.FontFactory())
    entries = []
    for name, face in TYPEFACES:
        obj = FONT_DST + "/" + face + "." + face
        entries.append('(Name="%s",Font=(FontFaceAsset="/Script/Engine.FontFace\'%s\'"))' % (name, obj))
    text = "(DefaultTypeface=(Fonts=(%s)))" % ",".join(entries)
    font.set_editor_property("font_cache_type", unreal.FontCacheType.RUNTIME)
    cf = font.get_editor_property("composite_font")
    cf.import_text(text)
    font.set_editor_property("composite_font", cf)
    eal.save_loaded_asset(font, False)
    log("F_PAB: " + font.get_editor_property("composite_font").export_text())


import_textures()
import_fonts()
