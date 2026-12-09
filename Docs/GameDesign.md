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
| **Unicorn Lance** | Thrust (a short forward lunge) | Hold to lower the lance: +35% speed, −50% steering. **The tip is lethal.** Two tips meeting clash and bounce both riders. |

## Rules
- **3 lives** per round. Respawn after 2 s with 1.5 s of blinking invulnerability.
- **Last wizard standing** wins the round. The first to **3 round wins** is the Grand Broom Champion.
- Rounds rotate gadgets (Magnet → Glove → Lance) and alternate arenas (Greenhouse ↔ Clocktower).
- **Off the arena:** a hidden ~3 s timer starts. There's no number on screen, but the broom sputters, sinks and fades, and the screen edges darken. Fly back over the tiles to reset it.
- Kill credit goes to whoever bonked you in the last 4 s. End-of-match awards are Busiest Glove, Menace of the Skies and Clumsiest Broom.

## Arenas
1. **Sunflower Greenhouse (day):** a grassy hex-tile island with flower beds, a glass gazebo, lamp posts, pumpkins and floating islets.
   - **Prickly Brambles:** they bounce you back, and the 3rd prick in one life pops you. The berries glow angrier when they hit someone.
   - **Bouncy Toadstools:** they fling you away hard. Use them to combo enemies into brambles or off the edge.
2. **Moonlit Clocktower (night):** slate tiles, a glowing clock tower, lanterns, braziers with flickering fire, ember chimneys, fireflies, the moon and stars.
   - **4 Portals:** a fixed cycle A→B→C→D→A. You keep your speed and leave along the exit arrow. The floating orb shows the color of the destination portal.
   - **Roof holes:** gaps with glowing rims that count as out of bounds.

### Burning barrels (both arenas)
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
- **Fonts:** import a rounded font (for example an OFL font such as Fredoka or Baloo) as `/Game/PAB/UI/F_PAB` and the UI picks it up automatically.

## Menus & flow
- **Main menu:** Play / Options / Quit.
  - **Play** has your wizard name, *Host a game*, a list of LAN games with a Refresh button, and *Join by IP*.
  - **Options** has two tabs. Graphics: window mode, resolution, quality preset, V-Sync, frame limit. Audio: Master, Music and Effects volume.
  - Settings are saved to `Saved/Config/<platform>/GameUserSettings.ini`.
- **Lobby** (`L_Lobby`):
  - Shows the wizard list with HOST / READY tags and the host's LAN IP.
  - Everyone picks a house color.
  - The host sets the match rules: rounds to win, lives per round, first arena, and arena rotation (alternate / greenhouse only / clocktower only).
  - Guests press *I'm ready!*. The host's *Start* button unlocks once every guest is ready.
- **Match:** the arenas use the lobby's rules. When the match ends, everyone returns to the lobby.
- **In game:** Esc opens the pause menu (Resume / Options / Leave).
- **Shortcut for testing:** opening an arena map directly (for example PIE in `L_Greenhouse`) still gives the in-arena warm-up lobby, where you press Enter to start.

## Audio
- `Scripts/Content/make_audio.py` synthesizes the placeholder sound effects and two music loops (`MUS_Menu`, `MUS_Battle`) and imports them into `/Game/PAB/Audio`.
- To replace a sound, import a file with the same name (for example `S_Boost`, `S_Hit`, `MUS_Battle`). A missing sound is simply silent.
- The Effects volume scales every sound effect. Music plays through one persistent component that follows the Music volume. The Master volume drives the audio device.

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
| `-PABRoundsToWin=N` | Sets the default rounds to win, for quick test matches. |
| `-PABMenuPage=1` / `2` | Opens the main menu on Play / Options. |
| `-PABOptionsTab=1` | Opens the Options screen on the Audio tab. |
| `-PABIgniteBarrels` | Lights every barrel 4 s after an arena loads, with an 8 s fuse. |

Quick two-window test on one PC:
```
UnrealEditor.exe PunchABunch.uproject /Game/PAB/Maps/L_Lobby?listen -game -windowed -PABAutoStart -PABRoundsToWin=1
UnrealEditor.exe PunchABunch.uproject 127.0.0.1 -game -windowed -PABAutoReady
```
