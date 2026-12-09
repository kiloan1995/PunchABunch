"""
Punch A Bunch - placeholder audio generator.

Synthesizes cute placeholder sound effects and three seamless music loops with plain Python
(no dependencies), then imports them as SoundWaves into /Game/PAB/Audio:
  S_Click, S_Hover, S_Boost, S_Jab, S_Haymaker, S_Hit, S_Poof, S_Push, S_Thrust, S_Clash,
  S_Portal, S_Prick, S_Boing, S_Countdown, S_Go, S_RoundWin, S_Ready, S_Ignite, S_Sizzle, S_Explosion,
  MUS_Menu (calm music-box loop), MUS_Battle (bouncy loop), MUS_Quick (frantic action loop)

Set the environment variable PAB_AUDIO_ONLY to a comma-separated list of names (e.g. MUS_Quick)
to generate and import only those, leaving every other sound untouched.

The game looks sounds up by these names, so you can replace any of them with real audio later
by importing a file with the same name.

Run inside Unreal (imports the sounds):
  UnrealEditor-Cmd.exe PunchABunch.uproject -run=pythonscript -script=<abs path>/make_audio.py
Run with normal Python to only write the .wav files (to ./GeneratedAudio next to this script):
  python make_audio.py
"""
import math
import os
import random
import struct
import tempfile
import wave

SR = 32000
TAU = 2.0 * math.pi

try:
    import unreal  # noqa: F401
    IN_UNREAL = True
except ImportError:
    IN_UNREAL = False


# ------------------------------------------------------------------------------------------
# Tiny synth toolkit
# ------------------------------------------------------------------------------------------

def buf(seconds):
    return [0.0] * int(seconds * SR)


def note_hz(name):
    """'C5' / 'F#4' / 'Bb3' -> Hz."""
    names = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
    semis = names[name[0]]
    rest = name[1:]
    if rest.startswith("#"):
        semis += 1
        rest = rest[1:]
    elif rest.startswith("b"):
        semis -= 1
        rest = rest[1:]
    octave = int(rest)
    midi = 12 * (octave + 1) + semis
    return 440.0 * 2 ** ((midi - 69) / 12.0)


def tone(out, start, dur, freq, amp=0.5, decay=6.0, attack=0.005, wave_kind="sine",
         freq_end=None, vibrato=0.0, vib_rate=6.0, wrap=False):
    """Add an enveloped oscillator note into `out` (optionally wrapping around for loops)."""
    n = int(dur * SR)
    s0 = int(start * SR)
    phase = 0.0
    length = len(out)
    for i in range(n):
        t = i / SR
        f = freq if freq_end is None else freq * (freq_end / freq) ** (t / dur)
        if vibrato:
            f *= 1.0 + vibrato * math.sin(TAU * vib_rate * t)
        phase += TAU * f / SR
        if wave_kind == "sine":
            v = math.sin(phase)
        elif wave_kind == "tri":
            v = 2.0 / math.pi * math.asin(math.sin(phase))
        elif wave_kind == "bell":
            v = math.sin(phase) + 0.35 * math.sin(2.0 * phase) + 0.12 * math.sin(3.01 * phase)
        else:  # soft square
            v = math.tanh(3.0 * math.sin(phase))
        env = min(1.0, t / attack) if attack > 0 else 1.0
        env *= math.exp(-decay * t)
        idx = s0 + i
        if wrap:
            idx %= length
        elif idx >= length:
            break
        out[idx] += amp * env * v


def noise(out, start, dur, amp=0.5, decay=8.0, attack=0.003, lp_from=0.3, lp_to=0.3, hp=False, wrap=False, rng=None):
    """Filtered noise burst. lp_* are one-pole coefficients (0..1, higher = brighter)."""
    rng = rng or random
    n = int(dur * SR)
    s0 = int(start * SR)
    y = 0.0
    length = len(out)
    for i in range(n):
        t = i / SR
        a = lp_from + (lp_to - lp_from) * (t / dur)
        x = rng.uniform(-1.0, 1.0)
        y += a * (x - y)
        v = (x - y) if hp else y
        env = min(1.0, t / attack) if attack > 0 else 1.0
        env *= math.exp(-decay * t)
        idx = s0 + i
        if wrap:
            idx %= length
        elif idx >= length:
            break
        out[idx] += amp * env * v


def write_wav(path, samples, peak=0.85):
    m = max(1e-6, max(abs(s) for s in samples))
    k = peak / m
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        frames = bytearray()
        for s in samples:
            v = max(-1.0, min(1.0, s * k))
            frames += struct.pack("<h", int(v * 32767))
        w.writeframes(bytes(frames))


# ------------------------------------------------------------------------------------------
# Sound effects
# ------------------------------------------------------------------------------------------

def sfx_click():
    o = buf(0.08)
    tone(o, 0, 0.08, 1300, 0.6, decay=60, freq_end=1700)
    tone(o, 0, 0.05, 2600, 0.2, decay=90)
    return o


def sfx_hover():
    o = buf(0.06)
    tone(o, 0, 0.06, 1900, 0.3, decay=70)
    return o


def sfx_boost():
    o = buf(0.6)
    noise(o, 0, 0.6, 0.8, decay=4, attack=0.03, lp_from=0.04, lp_to=0.45)
    tone(o, 0, 0.5, 300, 0.25, decay=4, freq_end=900, wave_kind="tri")
    for k in range(6):
        tone(o, 0.05 + k * 0.06, 0.2, random.uniform(2000, 3500), 0.08, decay=18)
    return o


def sfx_jab():
    o = buf(0.2)
    tone(o, 0, 0.2, 170, 0.9, decay=28, freq_end=70)
    noise(o, 0, 0.1, 0.5, decay=55, lp_from=0.5, lp_to=0.2)
    return o


def sfx_haymaker():
    o = buf(0.7)
    tone(o, 0, 0.35, 130, 1.0, decay=12, freq_end=45)
    noise(o, 0, 0.15, 0.6, decay=30, lp_from=0.4, lp_to=0.1)
    tone(o, 0.03, 0.65, 260, 0.45, decay=5, vibrato=0.25, vib_rate=9, wave_kind="tri")
    return o


def sfx_hit():
    o = buf(0.28)
    tone(o, 0, 0.28, 560, 0.8, decay=16, freq_end=170, wave_kind="square")
    tone(o, 0, 0.2, 1120, 0.2, decay=25, freq_end=340)
    return o


def sfx_poof():
    o = buf(0.9)
    noise(o, 0, 0.6, 0.9, decay=9, attack=0.004, lp_from=0.35, lp_to=0.05)
    for k in range(7):
        tone(o, 0.04 + k * 0.055, 0.35, random.choice([1568, 1760, 2093, 2349, 2637, 3136]), 0.18, decay=10, wave_kind="bell")
    return o


def sfx_push():
    o = buf(0.55)
    noise(o, 0, 0.55, 0.9, decay=5, attack=0.01, lp_from=0.45, lp_to=0.04)
    tone(o, 0, 0.4, 220, 0.5, decay=7, freq_end=80)
    return o


def sfx_thrust():
    o = buf(0.3)
    noise(o, 0, 0.3, 0.7, decay=9, attack=0.02, lp_from=0.1, lp_to=0.5)
    tone(o, 0, 0.25, 400, 0.2, decay=10, freq_end=900, wave_kind="tri")
    return o


def sfx_clash():
    o = buf(1.0)
    base = 880
    for k, (ratio, amp) in enumerate([(1.0, 1.0), (2.76, 0.6), (5.4, 0.4), (8.93, 0.25)]):
        tone(o, 0, 1.0, base * ratio, amp * 0.5, decay=4 + 2 * k, attack=0.001)
    noise(o, 0, 0.05, 0.4, decay=60, lp_from=0.9, lp_to=0.9, hp=True)
    return o


def sfx_portal():
    o = buf(0.9)
    for k, n in enumerate(["C6", "E6", "G6", "B6", "D7"]):
        tone(o, k * 0.07, 0.5, note_hz(n), 0.3, decay=6, vibrato=0.01, wave_kind="bell")
    noise(o, 0, 0.8, 0.15, decay=3, attack=0.2, lp_from=0.6, lp_to=0.6, hp=True)
    return o


def sfx_prick():
    o = buf(0.14)
    tone(o, 0, 0.14, 1400, 0.6, decay=22, freq_end=2300, wave_kind="tri")
    return o


def sfx_boing():
    o = buf(0.7)
    n = len(o)
    phase = 0.0
    for i in range(n):
        t = i / SR
        f = 170 * (1.0 + 0.6 * math.exp(-t * 5) * math.sin(TAU * 7 * t))
        phase += TAU * f / SR
        o[i] = 0.8 * math.exp(-t * 4) * min(1.0, t / 0.005) * math.sin(phase)
    return o


def sfx_countdown():
    o = buf(0.22)
    tone(o, 0, 0.22, 660, 0.7, decay=12, wave_kind="bell")
    return o


def sfx_go():
    o = buf(0.8)
    for k, n in enumerate(["C5", "E5", "G5", "C6"]):
        tone(o, k * 0.06, 0.6, note_hz(n), 0.45, decay=5, wave_kind="tri")
    return o


def sfx_round_win():
    o = buf(1.6)
    for k, n in enumerate(["G5", "C6", "E6", "G6"]):
        tone(o, k * 0.13, 0.3, note_hz(n), 0.4, decay=7, wave_kind="tri")
    for n in ["C6", "E6", "G6", "C7"]:
        tone(o, 0.55, 1.0, note_hz(n), 0.22, decay=2.5, vibrato=0.006, wave_kind="bell")
    return o


def sfx_ready():
    o = buf(0.45)
    tone(o, 0, 0.3, note_hz("E6"), 0.4, decay=8, wave_kind="bell")
    tone(o, 0.1, 0.35, note_hz("B6"), 0.4, decay=7, wave_kind="bell")
    return o


def sfx_ignite():
    o = buf(0.7)
    noise(o, 0, 0.7, 1.0, decay=5, attack=0.04, lp_from=0.03, lp_to=0.25)   # "fwoomp"
    tone(o, 0, 0.5, 90, 0.6, decay=6, freq_end=160)
    for _ in range(6):
        noise(o, random.uniform(0.1, 0.6), 0.03, 0.35, decay=80, lp_from=0.7, lp_to=0.7, hp=True)
    return o


def sfx_sizzle():
    o = buf(0.35)
    noise(o, 0, 0.35, 0.25, decay=8, lp_from=0.6, lp_to=0.6, hp=True)
    for _ in range(5):
        noise(o, random.uniform(0, 0.25), 0.025, 0.6, decay=90, lp_from=0.8, lp_to=0.8, hp=True)
    return o


def sfx_explosion():
    o = buf(1.8)
    tone(o, 0, 0.9, 85, 1.0, decay=4, attack=0.002, freq_end=28)              # thump
    noise(o, 0, 1.8, 1.0, decay=2.6, attack=0.003, lp_from=0.35, lp_to=0.02)  # roar
    noise(o, 0, 0.15, 0.7, decay=25, lp_from=0.9, lp_to=0.9)                  # crack
    for _ in range(12):
        noise(o, random.uniform(0.1, 1.2), 0.03, 0.25, decay=70, lp_from=0.6, lp_to=0.6, hp=True)
    return o


# ------------------------------------------------------------------------------------------
# Music loops (rendered with wrap-around so the loop point is seamless)
# ------------------------------------------------------------------------------------------

def music_menu():
    rng = random.Random(7)
    bpm = 76.0
    beat = 60.0 / bpm
    bars = 8
    o = buf(bars * 4 * beat)
    chords = [["C4", "E4", "G4", "B4"], ["A3", "C4", "E4", "G4"], ["F3", "A3", "C4", "E4"], ["G3", "B3", "D4", "F4"]]
    roots = ["C2", "A1", "F1", "G1"]
    scale = ["C5", "D5", "E5", "G5", "A5", "C6", "D6", "E6"]
    for bar in range(bars):
        t0 = bar * 4 * beat
        chord = chords[bar % 4]
        for n in chord:
            tone(o, t0, 4 * beat + 0.8, note_hz(n), 0.09, decay=0.5, attack=0.6, wave_kind="tri", wrap=True)
        tone(o, t0, 2 * beat, note_hz(roots[bar % 4]), 0.35, decay=1.2, attack=0.02, wrap=True)
        tone(o, t0 + 2 * beat, 2 * beat, note_hz(roots[bar % 4]) * 1.5, 0.25, decay=1.2, attack=0.02, wrap=True)
        # music-box melody on eighths, sparse
        for e in range(8):
            if rng.random() < 0.55:
                n = rng.choice(scale)
                tone(o, t0 + e * beat / 2, 1.2, note_hz(n), 0.16, decay=3.5, attack=0.002, wave_kind="bell", wrap=True)
    return o


def music_battle(bpm=128.0, frantic=False):
    rng = random.Random(3)
    beat = 60.0 / bpm
    bars = 8
    o = buf(bars * 4 * beat)
    chords = [["A4", "C5", "E5"], ["F4", "A4", "C5"], ["C4", "E4", "G4"], ["G4", "B4", "D5"]]
    roots = ["A1", "F1", "C2", "G1"]
    for bar in range(bars):
        t0 = bar * 4 * beat
        chord = chords[bar % 4]
        root = note_hz(roots[bar % 4])
        for b in range(4):
            tb = t0 + b * beat
            tone(o, tb, 0.25, 140, 0.9, decay=14, freq_end=42, wrap=True)                   # kick
            if b in (1, 3):
                noise(o, tb, 0.2, 0.45, decay=18, lp_from=0.5, lp_to=0.5, wrap=True, rng=rng)  # snare
                tone(o, tb, 0.12, 210, 0.25, decay=25, wrap=True)
            for h in ((0.25, 0.5, 0.75) if frantic else (0.5,)):
                noise(o, tb + h * beat, 0.05, 0.18, decay=60, lp_from=0.5, lp_to=0.5, hp=True, wrap=True, rng=rng)  # hat
            for e in range(2):                                                               # bouncy bass
                tone(o, tb + e * beat / 2, beat / 2, root * (2 if e else 1), 0.35, decay=7, wave_kind="square", wrap=True)
        for s in range(16):                                                                  # arpeggio
            n = chord[(s + (s // 4)) % 3]
            f = note_hz(n) * (2 if s % 8 >= 6 else 1)
            tone(o, t0 + s * beat / 4, 0.25, f, 0.12, decay=12, wave_kind="tri", wrap=True)
        if frantic:                                                                          # urgent lead stabs on every off-beat
            for b in range(4):
                tone(o, t0 + b * beat + beat / 2, 0.18, note_hz(chord[(bar + b) % 3]) * 2, 0.13, decay=10, wave_kind="square", wrap=True)
        if bar % 2 == 1:                                                                     # little lead lick
            lick = [chord[2], chord[1], chord[0], chord[1]]
            for k, n in enumerate(lick):
                tone(o, t0 + 2 * beat + k * beat / 2, 0.4, note_hz(n) * 2, 0.12, decay=6, wave_kind="bell", wrap=True)
    return o


SOUNDS = {
    "S_Click": sfx_click, "S_Hover": sfx_hover, "S_Boost": sfx_boost, "S_Jab": sfx_jab,
    "S_Haymaker": sfx_haymaker, "S_Hit": sfx_hit, "S_Poof": sfx_poof, "S_Push": sfx_push,
    "S_Thrust": sfx_thrust, "S_Clash": sfx_clash, "S_Portal": sfx_portal, "S_Prick": sfx_prick,
    "S_Boing": sfx_boing, "S_Countdown": sfx_countdown, "S_Go": sfx_go, "S_RoundWin": sfx_round_win,
    "S_Ready": sfx_ready, "S_Ignite": sfx_ignite, "S_Sizzle": sfx_sizzle, "S_Explosion": sfx_explosion,
}
def music_quick():
    return music_battle(bpm=164.0, frantic=True)


MUSIC = {"MUS_Menu": music_menu, "MUS_Battle": music_battle, "MUS_Quick": music_quick}
ONLY = {n.strip() for n in os.environ.get("PAB_AUDIO_ONLY", "").split(",") if n.strip()}


def generate(out_dir):
    random.seed(42)
    os.makedirs(out_dir, exist_ok=True)
    paths = {}
    for name, fn in list(SOUNDS.items()) + list(MUSIC.items()):
        if ONLY and name not in ONLY:
            continue
        path = os.path.join(out_dir, name + ".wav")
        write_wav(path, fn(), peak=0.7 if name.startswith("MUS_") else 0.85)
        paths[name] = path
    return paths


def import_into_unreal(paths):
    import unreal
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for name, path in paths.items():
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", "/Game/PAB/Audio")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    tools.import_asset_tasks(tasks)
    for name in MUSIC:
        if name not in paths:
            continue
        wav = unreal.load_asset("/Game/PAB/Audio/" + name)
        if wav:
            wav.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_asset("/Game/PAB/Audio/" + name)
    unreal.log_warning("[PAB] imported %d sounds" % len(paths))


if IN_UNREAL:
    import_into_unreal(generate(tempfile.mkdtemp(prefix="pab_audio_")))
else:
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "GeneratedAudio")
    print("wrote", len(generate(out)), "files to", out)
