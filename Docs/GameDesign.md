# Punch A Bunch – The Broomstick Brawl

A cozy, colorful LAN party brawler. Chubby witches and wizards ride sparking brooms around floating arenas and try to bonk each other off. It uses the same kind of mechanics as *Lance A Lot* (throttle-only movement, mouse steering, last one standing), with its own original magic setting.

## Controls
| Input | Action |
|---|---|
| Mouse cursor | The broom turns toward the cursor. Turning is slower at higher speed. |
| W (hold) | Accelerate. Let go and the broom glides to a stop by itself. You can turn on the spot while standing. |
| Space (or Shift) | **Spark Burst**: a forward boost with sluggish steering and a 3 s cooldown. |
| LMB / RMB | Gadget actions (see below). |
| Tab | Scoreboard |
| Esc | Menu (leave the match) |
| Enter (host, lobby) | Start the match |
| 1 / 2 / 3 (host, lobby) | Try the Magnet / Glove / Lance in the lobby |

## Gadgets (one per round, rotating)
| Gadget | LMB | RMB |
|---|---|---|
| **Lodestone Charm** (magnet) | Hold to pull enemies in a cone toward you. You fly slower while pulling. | Push wave. Both use the same mana bar. |
| **Bonk Glove** (glove on a spring) | Quick jab | Hold to charge a long-reaching haymaker. You fly slower while charging. |
| **Unicorn Lance** | — | Hold to lower the lance: +35% speed, −25% steering. **The tip is lethal.** Two tips meeting clash and bounce both riders. |

## Rules
- **Mode: Last Man Standing tournament** of **3 rounds**. The most tournament points after the last round makes you the Grand Broom Champion.
- **Lives** per round (lobby, default 3). Respawn after 2 s with 1.5 s of blinking invulnerability.
- **Finish place:** the order in which wizards lose their last life. The last one flying finishes 1st. Wizards who lose their last life at the same moment (one barrel blast) share the better place.
- **Points per place:** 1st 8, 2nd 6, 3rd 5, 4th 4, 5th 3, 6th 2, 7th 1, 8th 0 (`PlacementPoints` in the tuning). The bigger gap at the top rewards winning; every place you climb still pays.
- **Tie-break** in the standings: more 1st places, then more knockouts.
- **Scoreboard** after every round: place, knockouts and points of that round plus the tournament total. After the last round the final standings and awards are shown. They stay up until the host presses *Back to the lobby*, which takes everybody back (`MatchEndTime` > 0 in the tuning returns automatically instead). Guests can hold *Hold to leave the lobby* for 2 s to leave the game for the main menu; letting go early resets the bar.
- **Broom speed** (lobby, 0.5x to 2x, default 1x) scales top speed, acceleration and braking.
- **Arenas:** a random order (each arena once before any repeats, never the same twice in a row), or one chosen arena on repeat. Rounds rotate gadgets (Magnet → Glove → Lance).
- **Off the arena:** a hidden ~3 s timer starts. There's no number on screen, but the broom sputters, sinks and fades, and the screen edges darken. Fly back over the tiles to reset it.
- Kill credit goes to whoever bonked you in the last 4 s. End-of-match awards are Busiest Glove, Menace of the Skies and Clumsiest Broom.

## Arenas
1. **Floating Ruins** (`L_CustomCastle`): the hand-built castle island. Arena setup: `setup_custom_castle_arena.py`.
2. **Forgotten Oasis (dusk)** (`L_FloatingDesert`): a red-rock mesa floating in pink haze, with a small lake, a creek that pours off the edge as a waterfall, a ruined colonnade, a domed temple with braziers and statues, and palms.
   - Terrain: `Scripts/Content/build_desert_island.py`. Dressing and lighting: `dress_desert_island.py`. Arena setup (floor, flown-over props, spawns): `setup_floating_desert_arena.py`. Rerun the arena setup after the dressing or any prop move.
   - The whole top counts as arena, lake and creek included (riders hover over the water). Temples, columns, statues, palm trunks and big rocks are obstacles; rubble, low rocks and the creek bridge are flown over.
3. **Crystal Castle (night)** (`L_CrystalCastle`, artboard `Artboard/styles_07.jpg`): a grassy plateau on a columnar grey-violet rock mass in violet fog, with a large shallow pond whose spillway pours off the front as a waterfall, crimson trees, tall rock pillars along the back rim and a floating roof gate beyond it.
   - Terrain: `Scripts/Content/build_crystal_island.py`, then `build_crystal_gate.py`, `scatter_crystal_rocks.py`, `scatter_crystal_plants.py`, `light_crystal_island.py`. Arena setup (floor, flown-over props, spawns): `setup_crystal_castle_arena.py`. Rerun the arena setup after any prop move.
   - The whole top counts as arena, pond and spillway included (riders hover over the water). The back pillars and the tall rim boulders are obstacles; low rim and lip rocks are flown over. Trees, the gate and the floating rocks have no collision. Spawns keep off the water.
- The *Prickly Brambles* and *Bouncy Toadstools* (from the removed Sunflower Greenhouse) only appear on the main-menu backdrop now.

### Burning barrels (not placed in any arena at the moment)
- **A physics prop.** It stands upright until something bumps it, then slides, tips over and rolls.
  - Riders bowl it along when they fly into it.
  - The Lodestone pull drags it closer, and the push or a punch knocks it away.
  - It can roll off the edge or into a roof hole. It disappears there and returns later.
- **It ignites** when a wizard touches it or anything hits it: a magnet push, glove punch, lance tip, or another barrel's explosion.
- **It burns for 10–15 s**, a random time chosen when it's lit:
  - The barrel shakes, swells and glows hotter.
  - A pulsing red ring on the floor marks the blast radius.
  - The crackling speeds up as the blast gets closer.
- **Then it explodes:**
  - Every wizard inside about 3.5 m is knocked out. Credit goes to whoever shoved the victim in, otherwise to whoever lit the barrel.
  - Wizards out to about 7.5 m get shoved.
  - Nearby barrels are thrown and lit with a short fuse, which can set off a chain reaction.
- **It returns** to its starting spot after 20 s, and again at every new round.
- All of these numbers are under *Punch A Bunch Tuning → Burning Barrel*.

## Idea backlog
- **Gadgets:**
  - Bubble Wand: trap a target in a drifting bubble.
  - Frog Hex: the target's steering is inverted for 2 s.
  - Snowball Sling
  - Gust Fan: a wind cone.
  - Sticky Jam Trail
  - Swap Spell: trade places with the target.
- **Hazards:**
  - Snapping Venus Trap
  - Sweeping Clock Hand
  - Bubbling Cauldron that lobs fireballs
  - Gust Vents
  - Frost patch with low grip
  - Moving lily-pad platforms
  - Grumpy Owl that swoops across a lane
  - Collapsing bridge
  - Haunted Armchair
  - Teleporting Bookshelf
- **Modes:**
  - Teams by house
  - "Hat Grab" (steal hats instead of lives)
  - King of the Rune Circle
- **Feel:**
  - Squash/stretch on boost
  - Camera shake on hits
  - Hit-stop on lance kills
  - Emotes on the number keys

## How it is built
- **C++** (`Source/PunchABunch`):
  - `Player/`: rider, predicted broom movement, controller
  - `Gadgets/`
  - `Arena/`: procedural island, hazards
  - `Core/`: game mode with the round flow, game state, player state, LAN sessions in the GameInstance, tuning
  - `UI/`: HUD and menu built in C++
  - `FX/`: shape helpers and CPU particles
- **Tuning:** every number lives in *Project Settings → Game → Punch A Bunch Tuning* (`Config/DefaultGame.ini`).
- **Content:**
  - `Scripts/Content/make_content.py` generates the materials (toon, glow, outline post-process) and the maps.
  - The blockout visuals are engine basic shapes. To swap in real art, replace the parts in `APABRider` and `APABArenaIsland` with your meshes, or use Niagara in place of `UPABParticles`.
- **UI:** every screen is a Widget Blueprint in `/Game/PAB/UI/Widgets` (look, layout, fonts, animations); the C++ classes in `Source/PunchABunch/UI` only bind to the named widgets and hold the logic. Reusable parts: `WBP_PAB_Button` (+ `ServerEntry`, `HoldButton`, `IconButton`, `Tab`, `ArrowLeft/Right`), `WBP_PAB_Selector(Compact)`, `WBP_PAB_Slider`, `WBP_PAB_Plaque`, the lobby rows, HUD card and score rows.

## Menus & flow
- **Main menu:** Play / Options / Quit. It shares the lobby's map, `L_Lobby` (the game's start map): opened without `listen` it gets the menu game mode, hosted as a listen server it is the lobby (`UPABGameInstance::OverrideGameModeClass`).
  - **Play** has your wizard name, *Host a game*, a list of LAN games with a Refresh button, and *Join by IP*.
  - **Options** has two tabs. Graphics: window mode, resolution, quality preset, V-Sync, frame limit. Audio: Master, Music and Effects volume.
  - Settings are saved to `Saved/Config/<platform>/GameUserSettings.ini`.
- **Lobby** (`L_Lobby`):
  - Shows the wizard list with HOST / READY tags and the host's LAN IP.
  - Everyone picks a house color.
  - The host sets the rules: lives per round, broom speed, and the arena (random order, or one arena on repeat). The arena list is `PAB::GetArenas()` in `Core/PABTypes.cpp`.
- **Making a hand-built map an arena** (example: `L_CustomCastle`, "Floating Ruins", set up by `Scripts/Content/setup_custom_castle_arena.py`):
  - The walkable ground sits at about Z = 0; riders hover at Z = 130 and sweep a capsule (radius 48, half height 62), so anything that blocks Pawn between Z 68 and 192 is a wall.
  - The out-of-bounds (death) timer runs while a downward trace on the **ArenaFloor** channel finds nothing below the rider. Exactly one invisible mesh should block that channel: everything else (cliffs, rocks below the edge, docks, distant islands) must ignore it, or a rider knocked off above it never dies. Note that the BlockAll profile also blocks ArenaFloor. Holes and cracks are left out of the floor mesh, so they count as off the arena.
  - Add 10 PlayerStarts at Z = 130 on open ground, then add the map to `PAB::GetArenas()`.
  - Check the result in game with the console command `pab.ArenaMap [cell cm]`: it logs a top-down text map (`#` arena, `.` off the arena, `S` spawn).
  - Guests press *I'm ready!*. The host's *Start* button unlocks once every guest is ready.
- **Match:** the arenas use the lobby's rules. When the match ends, everyone returns to the lobby.
- **In game:** Esc opens the pause menu (Resume / Options / Leave).
- **Shortcut for testing:** opening an arena map directly (for example PIE in `L_CrystalCastle`) still gives the in-arena warm-up lobby, where you press Enter to start.

## Audio
- `Scripts/Content/make_audio.py` synthesizes the placeholder sound effects and three music loops (`MUS_Menu`, `MUS_Battle`, `MUS_Quick`) and imports them into `/Game/PAB/Audio`. Set `PAB_AUDIO_ONLY=MUS_Quick` (comma-separated names) to import only some of them.
- **Dynamic music** (`FX/PABMusic`): three loops, set in *Project Settings → Game → Punch A Bunch Music* with a volume and a fade-in time each (default 5 s).
  - **Calm:** main menu, lobby, round-end and final scoreboards. **Medium:** warm-up, countdown and play. **Quick:** while an action moment is running.
  - The music runs in a game-instance subsystem, so it plays on without a break through every level change. Every change is an equal-power crossfade over the target loop's fade time.
  - **Sync mode** *Restart* (default): a loop starts from its top when it fades in; fine for loops with different tempos. *Layered*: all loops start together and run all the time, only their volumes change; use it for three versions of one piece with the same BPM and length, and every crossfade stays on the beat.
  - **Action moments** in code: `UPABMusicSubsystem::Get(this)->StartAction(Name)` / `StopAction(Name)`, or `TriggerAction(Seconds)`. The quick loop holds for `ActionHoldTime` (3 s) after the last action ends.
  - Console: `pab.Music.Action [seconds]`, `pab.Music.Mood calm|medium`, `pab.Music.Debug` (on-screen readout of the loop volumes).
- To replace a sound, import a file with the same name (for example `S_Boost`, `S_Hit`, `MUS_Battle`). A missing sound is simply silent.
- The Effects volume scales every sound effect. The Music volume scales the music loops. The Master volume drives the audio device.

## Running
1. **Build the editor target:** `Build.bat PunchABunchEditor Win64 Development -Project=<path>/PunchABunch.uproject`, or in VS Code: Ctrl+Shift+B → *PunchABunchEditor Win64 Development Build*.
2. **Generate the content.** The project path contains a space, so first copy the scripts to a folder without spaces, or run them from *Tools → Execute Python Script* in the editor. Then run:
   - `UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<path>/make_content.py -AllowCommandletRendering`
     This creates the materials and maps. Existing maps are skipped, so your hand edits are safe. Set `REBUILD_MAPS` in the script to force a rebuild.
   - `UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<path>/make_audio.py`
     This creates the placeholder sounds.
3. **Play:** `UnrealEditor.exe PunchABunch.uproject -game -windowed -ResX=1280 -ResY=720` opens the main menu. One player hosts; the others use Find or join by IP.

### Test flags
| Flag | Effect |
|---|---|
| `-PABAutoStart` | The host starts as soon as 2+ wizards are in and everyone is ready (once per session). |
| `-PABAutoReady` | The guest marks itself ready automatically. |
| `-PABRounds=N` | Sets the number of tournament rounds, for quick test matches. |
| `-PABAutoEndRound=N` | Ends every round N seconds after it starts (most lives left wins). The console command `pab.EndRound` does the same once, on the host. |
| `-PABMenuPage=1` / `2` | Opens the main menu on Play / Options. |
| `-PABOptionsTab=1` | Opens the Options screen on the Audio tab. |
| `-PABIgniteBarrels` | Lights every barrel 4 s after an arena loads, with an 8 s fuse. |

Quick two-window test on one PC:
```
UnrealEditor.exe PunchABunch.uproject /Game/PAB/Maps/L_Lobby?listen -game -windowed -PABAutoStart -PABRounds=1
UnrealEditor.exe PunchABunch.uproject 127.0.0.1 -game -windowed -PABAutoReady
```
