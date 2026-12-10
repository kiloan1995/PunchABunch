"""
Punch A Bunch - asset library.

Creates (or refills) /Game/PAB/Data/DA_PAB_Assets, the UPABAssetLibrary (Source/PunchABunch/Core/PABAssets.h)
that holds every asset the C++ code uses. Packaging cooks this data asset and everything it references:
an asset the code needs but this library does not list is NOT packaged.

When code starts using a new asset (sound, UI texture, arena map, ...), add it to the lists below and run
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

MENU_MAP = "/Game/PAB/Maps/L_MainMenu"
LOBBY_MAP = "/Game/PAB/Maps/L_Lobby"

# (map, name shown in the lobby, 16:9 lobby thumbnail), in lobby order
ARENAS = [
    ("/Game/PAB/Maps/L_Greenhouse", "Sunflower Greenhouse", "/Game/PAB/UI/Textures/T_UI_Arena_Greenhouse"),
    ("/Game/PAB/Maps/L_Clocktower", "Moonlit Clocktower", "/Game/PAB/UI/Textures/T_UI_Arena_Clocktower"),
    ("/Game/PAB/Maps/L_CastleCourtyard", "Castle Courtyard", "/Game/PAB/UI/Textures/T_UI_Arena_CastleCourtyard"),
    ("/Game/PAB/L_CustomCastle", "Floating Ruins", "/Game/PAB/UI/Textures/T_UI_Arena_CustomCastle"),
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
    "font": "/Game/PAB/UI/F_PAB",
}

# UI textures the code asks for by name (UI/PABUIStyle.cpp, the widgets). Keep in sync with the code:
# a missing one logs "UI texture '...' is not in the asset library" in editor/development builds.
UI_TEXTURE_DIR = "/Game/PAB/UI/Textures"
UI_TEXTURES = [
    "T_UI_ArrowLeft", "T_UI_ArrowRight",
    "T_UI_BtnPrimary_Normal", "T_UI_BtnPrimary_Hover", "T_UI_BtnPrimary_Pressed", "T_UI_BtnPrimary_Disabled",
    "T_UI_BtnSecondary_Normal", "T_UI_BtnSecondary_Hover", "T_UI_BtnSecondary_Pressed", "T_UI_BtnSecondary_Disabled",
    "T_UI_BtnSquare_Normal", "T_UI_BtnSquare_Hover", "T_UI_BtnSquare_Pressed",
    "T_UI_Crest", "T_UI_IconBack", "T_UI_IconCheck", "T_UI_IconDoor", "T_UI_IconGear", "T_UI_IconPeople",
    "T_UI_IconPlay", "T_UI_IconStar", "T_UI_Inset",
    "T_UI_NubCopper_L", "T_UI_NubCopper_R", "T_UI_NubGold_L", "T_UI_NubGold_R",
    "T_UI_Panel", "T_UI_Pendant", "T_UI_Plaque",
    "T_UI_Rank1", "T_UI_Rank2", "T_UI_Rank3", "T_UI_RankN",
    "T_UI_Ribbon", "T_UI_ScoreRow", "T_UI_ScoreRow_Me",
    "T_UI_SliderBar", "T_UI_SliderFill", "T_UI_SliderThumb", "T_UI_Sparkle",
    "T_UI_Tab_Hover", "T_UI_Tab_Normal", "T_UI_Tab_Selected", "T_UI_TextField",
    # lobby (UI/PABLobbyWidget.cpp)
    "T_UI_IconCrown", "T_UI_IconHourglass", "T_UI_IconHeart", "T_UI_IconBolt", "T_UI_IconHat", "T_UI_IconRefresh",
    "T_UI_AvatarFrame", "T_UI_AvatarHat", "T_UI_EmptySlot", "T_UI_ReadyBadge", "T_UI_ArenaRandom",
    # loading screen (UI/SPABLoadingScreen.cpp)
    "T_UI_LoadingScreen", "T_UI_LoadingSpinner",
]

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

    textures = dict(lib.get_editor_property("ui_textures").items())
    for name in UI_TEXTURES:
        tex = load(f"{UI_TEXTURE_DIR}/{name}")
        if tex:
            textures[name] = tex
    lib.set_editor_property("ui_textures", textures)

    unreal.EditorAssetLibrary.save_loaded_asset(lib, only_if_is_dirty=False)
    unreal.log(f"PAB asset library saved: {len(arenas)} arenas, {len(sfx)} sounds, {len(textures)} UI textures")
    if missing:
        unreal.log_error("PAB asset library: missing assets:\n  " + "\n  ".join(missing))


main()
