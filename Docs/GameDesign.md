# Punch A Bunch – The Broomstick Brawl

A cozy, colorful LAN party brawler. Chubby witches and wizards ride sparking brooms around floating arenas and try to bonk each other off. It uses the same kind of mechanics as *Lance A Lot* (throttle-only movement, mouse steering, last one standing), with its own original magic setting.

## Controls
| Input | Action |
|---|---|
| Mouse cursor | The broom turns toward the cursor. Turning is slower at higher speed. |
| W / S | Speed up / slow down. You never fully stop. |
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
- **Sudden Gloom:** after 90 s the arena rim crumbles inward.
- Kill credit goes to whoever bonked you in the last 4 s. End-of-match awards are Busiest Glove, Menace of the Skies and Clumsiest Broom.

## Arenas
1. **Sunflower Greenhouse (day):** a grassy hex-tile island with flower beds, a glass gazebo, lamp posts, pumpkins and floating islets.
   - **Prickly Brambles:** they bounce you back, and the 3rd prick in one life pops you. The berries glow angrier when they hit someone.
   - **Bouncy Toadstools:** they fling you away hard. Use them to combo enemies into brambles or off the edge.
2. **Moonlit Clocktower (night):** slate tiles, a glowing clock tower, lanterns, braziers with flickering fire, ember chimneys, fireflies, the moon and stars.
   - **4 Portals:** a fixed cycle A→B→C→D→A. You keep your speed and leave along the exit arrow. The floating orb shows the color of the destination portal.
   - **Roof holes:** gaps with glowing rims that count as out of bounds.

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

## Running
1. Build the editor target: `Build.bat PunchABunchEditor Win64 Development -Project=<path>/PunchABunch.uproject`.
2. Generate the content. Run this once, and again after you change the script:
   `UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<path>/make_content.py -AllowCommandletRendering`
   The project path contains a space, so copy the script to a folder without spaces first, or run it from the editor's *Tools → Execute Python Script*.
3. **Test in the editor:** open `L_Greenhouse`, set *Play → Number of Players = 3* and *Net Mode = Play As Listen Server*, then press Play.
4. **LAN:** start the game on each PC (`UnrealEditor.exe PunchABunch.uproject -game -windowed -ResX=1280 -ResY=720`). One player clicks *Host a LAN game*. The others click *Find LAN games*, or type the host's IP and click *Join*.
