---
name: music-loop-fixer
description: Turn music snippets (e.g. AI-generated clips that fade out at the end) into seamless, sample-accurate loops of equal length at one common tempo for the adaptive music system. Use when asked to loop, fix, cut, tempo-match or crossfade music/WAV files, or when a music track fades out and must loop without an audible seam.
---

# Music loop fixer

Makes WAV snippets loop seamlessly: all tracks at one target BPM, all the same length in whole bars, each
file starting on a downbeat, loop point crossfaded and measured. Everything runs through
`scripts/musicloop.py` (numpy only; `wavio.py` = PCM 16/24-bit IO, `tsm.py` = pitch-preserving time stretch:
HPSS + phase-locked vocoder for harmonic content, OLA for percussive, stereo-coherent).

```
SK=".claude/skills/music-loop-fixer/scripts/musicloop.py"
python "$SK" analyze  <dir-or-wavs>                       # ~15 s per 30 s track
python "$SK" candidates <src.wav> --bpm B --target T --downbeat D [--bars 8 --fade-beats 1 --usable-end S]
python "$SK" seamlag  <src.wav> --bpm B --target T --downbeat D --start-bar K [--bars 8]
python "$SK" build    <config.json>                        # also runs verify
python "$SK" verify   <dir-or-wavs> --target T [--fade-beats 1]
```
Run from the repo root. Paths contain spaces: quote them. Write config files and scratch output to the
scratchpad. Never overwrite the source files; write to a new folder such as `SourceMusic/Loops/`.

## Workflow

1. **Analyze.** `analyze SourceMusic`. Read the format, the fade-out start, the tempo candidates, the
   downbeat offset, the kick/crash level per beat (beat 1 is normally the loudest) and the per-bar loudness.
   - **Don't assume the tracks share a tempo, even when the user says they do.** Measure it. If they
     differ, ask the user which target BPM to use (time-stretch to one tempo, keep the native tempos, or
     fix the sources). Stretching more than about ±10% is likely to add audible artifacts; say so.
   - Generated tracks normally start on a downbeat at t ≈ 0 and use whole-number BPMs. `analyze` snaps
     to the nearest whole BPM and takes the beat nearest t = 0 as the downbeat. If the kick/crash
     profile puts the peak on beat 4, the grid is one beat late: subtract one source beat from `downbeat`.
2. **Pick the loop length.** It must be a whole number of bars (normally 8; 4 if the steady section is
   short) and the same for every track. It has to fit before the fade-out: loop plus crossfade ≤ the
   fade start minus a safety margin (the fade usually begins gently, about 0.5–1.5 s before the reported
   point). At 44.1 kHz, choose a target BPM where one beat is a whole number of samples (140 BPM →
   18,900) so loops are exact; `grid()` warns otherwise.
3. **Pick the position per track.** Run `candidates`. Prefer, in order:
   - deviation from ideal within about ±1 dB (the crossfade neither dips nor bumps);
   - before, fade and after levels close together, and first and last bar levels close, so the seam
     doesn't sound like a section change;
   - the loop starting where a section starts (crash or level jump on beat 1);
   - the loop ending clearly before the fade, with bar levels still flat.

   Usually the loud main section in the second half is the right place. Tracks often build up, so a
   loop that spans the build-up has a 6–10 dB jump at the seam.
4. **Check seam timing.** Run `seamlag` for the chosen start bar. It compares onsets in the bars
   before the loop end with the bars before the loop start, which is the timing the seam depends on.
   - If bands with r ≳ 0.5 agree on an error of more than about ±5 ms, the source tempo isn't exactly
     the whole number. Correct it with `bpm_new = bpm * (L + err) / L` and re-run until the error sits
     around 0. Example: calm_02 measured −27 ms and was corrected from 147 to 147.29 BPM.
   - Pads and legato tracks without drums give low r and scattered bands. Spectral content there is
     smooth, so ±15 ms is acceptable; say that it's the limit you could verify.
5. **Build.** Write the config and run `build`:
   ```json
   { "target_bpm": 140, "bars": 8, "fade_beats": 1, "curve": "rhocomp", "peak_dbfs": -0.2,
     "out_dir": "SourceMusic/Loops",
     "tracks": [ {"src": "SourceMusic/music_calm_01.wav", "bpm": 130, "downbeat": -0.006, "start_bar": 6} ] }
   ```
   - `downbeat` is in source seconds; `start_bar` is counted from that downbeat on the target grid.
   - The output is `<name>_loop_<T>bpm.wav`: 16-bit, TPDF dither. One common gain is applied to all
     tracks so the loudest peak sits at −0.2 dBFS; this prevents clipping (the stretch can raise peaks)
     and keeps the tracks' relative balance. Report the gain.
6. **Verify** (`build` runs this automatically). Pass criteria:
   - every file reports `8.000 bars` and `ALL SAME LENGTH`;
   - the wrap jump is smaller than the file's p99.9 sample step, so there is no click;
   - the fade level lies between, or close to, the before and after levels;
   - the high-frequency burst and the beat-phase shift at the seam fall within the range shown for
     inner bar lines (judge against that baseline, not zero);
   - the kick/crash profile shows beat 1 strongest when the track has drums.

   Report the measurements as a table, and say clearly that the files have been measured but not
   listened to: the user should play each one on repeat.

## Crossfade: what to use and why

The loop is `y[a : a+L]`. Its last X samples blend the natural tail (fading out) with the source's
lead-in `y[a-X : a]` (fading in), so the file's end flows into its start exactly as the original flowed
into bar `a`. This needs no audio after the loop and keeps the file starting on beat 1.

- **Test, don't guess.** Compare linear and equal-power by measuring the loudness of the fade region
  against the regions right before and after it, and against the power-interpolated ideal
  (`seam_stats`). The two blended signals are different musical material, so they are usually
  uncorrelated (ρ ≈ 0). Linear then dips 1.5–3.5 dB, while equal-power stays within about ±1 dB.
- **Default curve: `rhocomp`.** This is equal-power corrected for the measured correlation, keeping
  gi² + go² + 2ρ·gi·go = 1. Linear is the special case ρ = 1 and plain equal-power is ρ = 0. The
  correction fixes the dip when ρ is clearly non-zero (ρ is clipped to ±0.5).
- **Length: 1 beat.** Longer crossfades layer two different phrases and sound smeared; try 2 beats or
  1 bar only if 1 beat dips. The crossfade sits inside the last beat, so every bar stays complete.

## Pitfalls hit before

- **Downbeat one beat late.** Taking the first positive beat phase (≈ 0.41 s at 140 BPM) instead of
  the beat nearest 0 made the loops start on beat 2: still 8 bars long, but the wrong bar phase. Always
  check the kick/crash profile.
- **Equal tempo assumed.** The "same BPM" tracks were actually 130, 147, 156 and 150.
- **Onset features with tiny frames** (64 samples) measure only noise. Use the long-window flux in
  the script.
- **Low-correlation lag peaks are spurious.** Waveform cross-correlation searches over ±40 ms find
  random peaks (ρ ≈ 0.3). Don't retime the seam from them; trust onset bands with r ≳ 0.5.
- **The fade-out starts before the heuristic says.** Leave a margin and look at the bar levels.

## Unreal

Loops are delivered as WAVs. Import them and set looping on the Sound Wave or MetaSound only when the
user asks. Starting every file on beat 1 at the same BPM and length lets the music system switch tracks
on bar boundaries.
