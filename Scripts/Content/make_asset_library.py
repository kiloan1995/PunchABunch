"""
Punch A Bunch - asset library.

Creates (or refills) /Game/PAB/Data/DA_PAB_Assets, the UPABAssetLibrary (Source/PunchABunch/Core/PABAssets.h)
that holds every asset the C++ code uses. Packaging cooks this data asset and everything it references:
an asset the code needs but this library does not list is NOT packaged.

When code starts using a new asset (sound, screen widget, arena map, ...), add it to the lists below and run
this again, or edit DA_PAB_Assets in the editor. Entries that already exist in the asset but are not listed
here are kept, so hand edits survive a rerun.

Run headless (path without spaces, see Scripts/Build notes):
  UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<abs path>/make_asset_library.py
or in the editor: Tools > Execute Python Script.
"""
import re

import unreal

LIBRARY_DIR = "/Game/PAB/Data"
LIBRARY_NAME = "DA_PAB_Assets"

MENU_MAP = "/Game/PAB/Maps/L_Lobby"         # the menu shares the lobby map (UPABGameInstance::OverrideGameModeClass)
LOBBY_MAP = "/Game/PAB/Maps/L_Lobby"

# (map, name shown in the lobby, 16:9 lobby thumbnail), in lobby order
ARENAS = [
    ("/Game/PAB/Maps/L_CustomCastle", "Floating Ruins", "/Game/PAB/UI/Textures/T_UI_Arena_CustomCastle"),
    ("/Game/PAB/Maps/L_FloatingDesert", "Forgotten Oasis", "/Game/PAB/UI/Textures/T_UI_Arena_FloatingDesert"),
    ("/Game/PAB/Maps/L_CrystalCastle", "Crystal Castle", "/Game/PAB/UI/Textures/T_UI_Arena_CrystalCastle"),
]

# EPABSfx entry -> sound
SFX = {name: f"/Game/PAB/Audio/S_{name}" for name in [
    "Click", "Hover", "Boost", "Jab", "Haymaker", "Hit", "Poof", "Push", "Thrust", "Clash", "Portal",
    "Prick", "Boing", "Countdown", "Go", "RoundWin", "Ready", "Ignite", "Sizzle", "Explosion",
]}

MUSIC = {
    "music_calm": "/Game/PAB/Audio/MUS_Menu",
    "music_medium": "/Game/PAB/Audio/MUS_Battle",
    "music_quick": "/Game/PAB/Audio/MUS_Quick",
}

OBJECTS = {
    "toon_material": "/Game/PAB/Materials/M_PABToon",
    "glow_material": "/Game/PAB/Materials/M_PABGlow",
    "sphere_mesh": "/Engine/BasicShapes/Sphere",
    "cylinder_mesh": "/Engine/BasicShapes/Cylinder",
    "cone_mesh": "/Engine/BasicShapes/Cone",
    "cube_mesh": "/Engine/BasicShapes/Cube",
}

# Screens the code creates (property -> Widget Blueprint). Their look, and every UI texture and font they use,
# is designed in these Blueprints (/Game/PAB/UI/Widgets); they are cooked through this reference.
WIDGETS = {
    "main_menu_widget": "/Game/PAB/UI/Widgets/WBP_PAB_MainMenu",
    "lobby_host_widget": "/Game/PAB/UI/Widgets/WBP_PAB_LobbyHost",
    "lobby_client_widget": "/Game/PAB/UI/Widgets/WBP_PAB_LobbyClient",
    "options_widget": "/Game/PAB/UI/Widgets/WBP_PAB_Options",
    "dialog_widget": "/Game/PAB/UI/Widgets/WBP_PAB_Dialog",
    "hud_widget": "/Game/PAB/UI/Widgets/WBP_PAB_HUD",
    "loading_screen_widget": "/Game/PAB/UI/Widgets/WBP_PAB_LoadingScreen",
}

missing = []


def load(path):
    asset = unreal.load_asset(path)
    if asset is None:
        missing.append(path)
    return asset


def sfx_enum(name):
    """RoundWin -> unreal.PABSfx.ROUND_WIN"""
    return getattr(unreal.PABSfx, re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper())


def get_or_create_library():
    path = f"{LIBRARY_DIR}/{LIBRARY_NAME}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.PABAssetLibrary.static_class())
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    return tools.create_asset(LIBRARY_NAME, LIBRARY_DIR, unreal.PABAssetLibrary, factory)


def main():
    lib = get_or_create_library()
    if lib is None:
        raise RuntimeError("Could not create the asset library")

    lib.set_editor_property("menu_map", load(MENU_MAP))
    lib.set_editor_property("lobby_map", load(LOBBY_MAP))
    arenas = []
    for map_path, name, thumb in ARENAS:
        entry = unreal.PABArenaEntry()
        entry.set_editor_property("map", load(map_path))
        entry.set_editor_property("name", name)
        entry.set_editor_property("thumbnail", load(thumb))
        arenas.append(entry)
    lib.set_editor_property("arenas", arenas)

    sfx = dict(lib.get_editor_property("sfx").items())
    for name, path in SFX.items():
        sound = load(path)
        if sound:
            sfx[sfx_enum(name)] = sound
    lib.set_editor_property("sfx", sfx)

    for prop, path in MUSIC.items():
        loop = lib.get_editor_property(prop)
        loop.set_editor_property("sound", load(path))
        lib.set_editor_property(prop, loop)

    for prop, path in OBJECTS.items():
        lib.set_editor_property(prop, load(path))

    for prop, path in WIDGETS.items():
        bp = load(path)
        if bp:
            lib.set_editor_property(prop, bp.generated_class())

    unreal.EditorAssetLibrary.save_loaded_asset(lib, only_if_is_dirty=False)
    unreal.log(f"PAB asset library saved: {len(arenas)} arenas, {len(sfx)} sounds, {len(WIDGETS)} screens")
    if missing:
        unreal.log_error("PAB asset library: missing assets:\n  " + "\n  ".join(missing))


main()
