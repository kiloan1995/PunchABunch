"""musicloop - turn faded music snippets into tempo-matched, sample-accurate, seamless loops.

Subcommands (run with -h for options):
  analyze     format, length, fade-out start, tempo candidates, downbeat, kick/crash per beat
  candidates  score every bar-aligned loop position of one track at the target tempo
  seamlag     onset cross-correlation tail vs lead-in -> timing error at the seam, corrected source bpm
  build       stretch + cut + crossfade all tracks from a JSON config, common gain, 16-bit dithered WAVs
  verify      check finished loop WAVs: lengths, seam loudness, click, HF burst, beat phase vs inner bars

Needs only numpy (no scipy/librosa). WAV in: 16/24-bit PCM. Pass paths as arguments.
"""
import argparse, glob, json, os, sys
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wavio import read, write  # noqa: E402
from tsm import stretch  # noqa: E402


# ---------------------------------------------------------------- helpers
def db(z):
    return 10 * np.log10(np.mean(z ** 2) + 1e-15)


def flux(m, sr, h=256, N=2048):
    """spectral-flux onset envelope (mean-removed); returns (env, frames per second)"""
    w = np.hanning(N)
    nf = (len(m) - N) // h
    S = np.empty((nf, N // 2 + 1))
    for s in range(0, nf, 4000):
        idx = np.arange(N)[None, :] + h * np.arange(s, min(nf, s + 4000))[:, None]
        S[s:s + len(idx)] = np.log1p(100 * np.abs(np.fft.rfft(m[idx] * w, axis=1)))
    f = np.maximum(np.diff(S, axis=0), 0).sum(1)
    f -= np.convolve(f, np.ones(16) / 16, 'same')
    return np.maximum(f, 0), sr / h


def tempogram_peaks(m, sr, lo=60, hi=200, step=0.01, top=4):
    f, fps = flux(m, sr, h=128)
    t = np.arange(len(f)) / fps
    bp = np.arange(lo, hi, step)
    c = np.array([np.abs(np.sum(f * np.exp(-2j * np.pi * q / 60 * t))) for q in bp])
    out = []
    for i in np.argsort(c)[::-1]:
        if all(abs(bp[i] - o) > 2 for o, _ in out):
            out.append((bp[i], c[i]))
        if len(out) == top:
            break
    return out, (f, t)


def downbeat_offset(f, t, bpm):
    """beat phase -> the beat closest to t=0 (generated tracks start on a downbeat at ~0).
    Taking the first *positive* beat instead is the classic off-by-one-beat bug."""
    ph = np.angle(np.sum(f * np.exp(-2j * np.pi * bpm / 60 * t)))
    beat = 60 / bpm
    off = (-ph / (2 * np.pi)) % 1 * beat
    return off - beat if off > beat / 2 else off


def fade_start(x, sr):
    d = np.array([db(x[i:i + sr // 10]) for i in range(0, len(x) - sr // 10, sr // 10)])
    sm = np.convolve(d, np.ones(10) / 10, 'same')
    ref = np.median(sm[-110:-60])
    i = len(sm) - 1
    while i > 0 and sm[i] < ref - 3:
        i -= 1
    return i * 0.1


def bandpass(m, sr, lo, hi):
    F = np.fft.rfft(m)
    fr = np.fft.rfftfreq(len(m), 1 / sr)
    F[(fr < lo) | (fr > hi)] = 0
    return np.fft.irfft(F, len(m))


def beat_profile(m, sr, off, beat, nbars, start_bar=0):
    """attack level (first ~68 ms) per beat-in-bar for kick and crash/hats -> sanity check of the downbeat"""
    res = {}
    for name, (lo, hi) in (('kick', (30, 120)), ('crash', (6000, 16000))):
        z = bandpass(m, sr, lo, hi)
        lv = []
        for p in range(4):
            v = [np.mean(z[int(off + (b * 4 + p) * beat):int(off + (b * 4 + p) * beat) + 3000] ** 2)
                 for b in range(start_bar, start_bar + nbars) if off + (b * 4 + p) * beat >= 0
                 and off + (b * 4 + p + 1) * beat < len(z)]
            lv.append(10 * np.log10(np.mean(v) + 1e-15) if v else float('nan'))
        res[name] = lv
    return res


def gains(X, rho, curve='power'):
    t = (np.arange(X) + 0.5) / X
    if curve == 'linear':
        return t, 1 - t
    gi, go = np.sin(t * np.pi / 2), np.cos(t * np.pi / 2)
    if curve == 'rhocomp':  # keeps gi^2 + go^2 + 2*rho*gi*go == 1 (linear: rho=1, equal-power: rho=0)
        k = 1 / np.sqrt(1 + 2 * np.clip(rho, -0.5, 0.5) * gi * go)
        gi, go = gi * k, go * k
    return gi, go


def crossfade(y, a, L, X, curve):
    """loop = y[a:a+L]; its last X samples blend the natural tail (fading out) with the lead-in y[a-X:a]
    (fading in), so the file end flows into the file start. Needs no audio after a+L."""
    tail, pre = y[a + L - X:a + L], y[a - X:a]
    rho = float(np.sum(tail * pre) / np.sqrt(np.sum(tail ** 2) * np.sum(pre ** 2) + 1e-20))
    gi, go = gains(X, rho, curve)
    out = y[a:a + L].copy()
    out[L - X:] = tail * go[:, None] + pre * gi[:, None]
    return out, rho


def seam_stats(y, a, L, X, curve, w=8820):
    out, rho = crossfade(y, a, L, X, curve)
    tail, pre = y[a + L - X:a + L], y[a - X:a]
    fade = out[L - X:]
    dev = []
    for i in range(0, X - w + 1, w // 2):
        tt = (i + w / 2) / X
        dev.append(db(fade[i:i + w]) - 10 * np.log10((1 - tt) * np.mean(tail[i:i + w] ** 2)
                                                     + tt * np.mean(pre[i:i + w] ** 2) + 1e-15))
    if not dev:
        dev = [0.0]
    return dict(rho=rho, before=db(out[L - 2 * X:L - X]), fade=db(fade), after=db(out[:X]),
                dev_min=min(dev), dev_max=max(dev))


def onset_bands(m, h=32):
    N = 512
    w = np.hanning(N)
    nf = (len(m) - N) // h
    D = np.zeros((nf, 3))
    prev = None
    for s in range(0, nf, 8000):
        idx = np.arange(N)[None, :] + h * np.arange(s, min(nf, s + 8000))[:, None]
        S = np.log1p(100 * np.abs(np.fft.rfft(m[idx] * w, axis=1)))
        full = S if prev is None else np.vstack([prev[-1:], S])
        d = np.maximum(np.diff(full, axis=0), 0)
        if prev is None:
            d = np.vstack([np.zeros((1, S.shape[1])), d])
        for j, (lo, hi) in enumerate(((1, 4), (4, 40), (40, 257))):
            D[s:s + len(S), j] = d[:, lo:hi].sum(1)
        prev = S
    g = np.exp(-0.5 * (np.arange(-12, 13) / 4) ** 2)
    g /= g.sum()
    E = [np.convolve(D[:, j], g, 'same') for j in range(3)]
    return E + [sum(E)]


def seam_lag(y, a, L, ctx, sr, search_ms=40, h=32):
    """lag (ms, relative to L) at which the tail context best matches the lead-in context, per band"""
    E = onset_bands(y.mean(1), h)
    res = []
    for env in E:
        i0, n = (a - ctx) // h, ctx // h
        ref = env[i0:i0 + n] - env[i0:i0 + n].mean()
        D = int(search_ms * sr / 1000 / h)
        cs = []
        for d in range(-D, D + 1):
            j0 = (a + L - ctx) // h + d
            seg = env[j0:j0 + n] - env[j0:j0 + n].mean()
            cs.append(np.dot(ref, seg) / np.sqrt(np.dot(ref, ref) * np.dot(seg, seg) + 1e-20))
        cs = np.array(cs)
        i = int(np.argmax(cs))
        frac = 0.5 * (cs[i - 1] - cs[i + 1]) / (cs[i - 1] - 2 * cs[i] + cs[i + 1]) if 0 < i < len(cs) - 1 else 0
        res.append(((i + frac - D) * h / sr * 1000, cs[i]))
    return res  # [low, mid, high, all]


def grid(target_bpm, sr):
    beat = 60 * sr / target_bpm
    if abs(beat - round(beat)) > 1e-9:
        print(f'WARNING: one beat at {target_bpm} bpm / {sr} Hz is {beat:.3f} samples (not integer); '
              'loop lengths get rounded', file=sys.stderr)
    return beat, 4 * beat


def load_stretched(src, bpm, target):
    x, sr, sw = read(src)
    alpha = bpm / target
    return x, stretch(x, alpha), sr, sw, alpha


# ---------------------------------------------------------------- commands
def cmd_analyze(a):
    files = []
    for p in a.paths:
        files += sorted(glob.glob(os.path.join(p, '*.wav'))) if os.path.isdir(p) else [p]
    for p in files:
        x, sr, sw = read(p)
        m = x.mean(1)
        fs = fade_start(x, sr)
        peaks, (f, t) = tempogram_peaks(m[:int(max(fs - 0.5, 5) * sr)], sr)
        bpm = peaks[0][0]
        snapped = round(bpm)
        off = downbeat_offset(f, t, snapped)
        print(f'{os.path.basename(p)}: {sr} Hz, {x.shape[1]} ch, {sw * 8} bit, {len(x)} frames ({len(x) / sr:.3f} s)')
        print(f'  fade-out starts ~{fs:.1f} s (heuristic, be conservative)')
        print('  tempo candidates: ' + ', '.join(f'{b:.2f}' for b, _ in peaks) + f'  -> assume {snapped} bpm')
        print(f'  downbeat offset at {snapped} bpm: {off:+.4f} s')
        beat = 60 * sr / snapped
        prof = beat_profile(m, sr, off * sr, beat, int((fs * sr - off * sr) // (4 * beat)))
        for k, v in prof.items():
            print(f'  {k:5s} attack by beat 1-4: ' + ' '.join(f'{q:.0f}' for q in v) + ' dB')
        lv = []
        b = 0
        while off * sr + (b + 1) * 4 * beat <= len(x):
            s0 = int(max(0, off * sr + b * 4 * beat))
            lv.append(db(x[s0:int(off * sr + (b + 1) * 4 * beat)]))
            b += 1
        print('  bar levels (dB): ' + ' '.join(f'{i}:{v:.0f}' for i, v in enumerate(lv)))


def cmd_candidates(a):
    x, y, sr, sw, alpha = load_stretched(a.src, a.bpm, a.target)
    beat, bar = grid(a.target, sr)
    L, X = int(round(a.bars * bar)), int(round(a.fade_beats * beat))
    off = a.downbeat * alpha * sr
    usable = (a.usable_end if a.usable_end else fade_start(x, sr) - 0.5) * alpha * sr
    print(f'{os.path.basename(a.src)} @ {a.target} bpm (alpha {alpha:.6f}), loop {a.bars} bars = {L} samples, '
          f'fade {a.fade_beats} beat(s) = {X}, usable end {usable / sr:.2f} s (stretched)')
    print(' bars   start-end(s)   rho  | before  fade(eq-pow)  after | dev vs ideal | first/last bar dB')
    for k in range(0, 64):
        s0 = int(round(off + k * bar))
        if s0 - X < 0:
            continue
        if s0 + L > usable:
            break
        st = seam_stats(y, s0, L, X, 'rhocomp')
        print(f'{k:2d}-{k + a.bars - 1:2d} {s0 / sr:6.2f}-{(s0 + L) / sr:6.2f} {st["rho"]:+.2f} | '
              f'{st["before"]:6.2f} {st["fade"]:6.2f} {st["after"]:6.2f} | {st["dev_min"]:+.2f}/{st["dev_max"]:+.2f} | '
              f'{db(y[s0:s0 + int(bar)]):.1f} / {db(y[s0 + L - int(bar):s0 + L]):.1f}')


def cmd_seamlag(a):
    x, y, sr, sw, alpha = load_stretched(a.src, a.bpm, a.target)
    beat, bar = grid(a.target, sr)
    L = int(round(a.bars * bar))
    s0 = int(round(a.downbeat * alpha * sr + a.start_bar * bar))
    for nb in (2, 4):
        r = seam_lag(y, s0, L, int(nb * bar), sr)
        print(f'context {nb} bars: ' + '  '.join(f'{n} {ms:+.1f}ms (r={c:.2f})'
                                                 for n, (ms, c) in zip(['low', 'mid', 'high', 'all'], r)))
    print(f'If a band with r >= ~0.5 shows err_ms, the 8-bar period is L+err: corrected source bpm = '
          f'{a.bpm} * (L + err) / L, i.e. for err=-10ms: {a.bpm * (L - 0.010 * sr) / L:.3f}')


def cmd_build(a):
    cfg = json.load(open(a.config))
    T = cfg['target_bpm']
    os.makedirs(cfg['out_dir'], exist_ok=True)
    loops = {}
    for tr in cfg['tracks']:
        x, y, sr, sw, alpha = load_stretched(tr['src'], tr['bpm'], T)
        beat, bar = grid(T, sr)
        L, X = int(round(cfg['bars'] * bar)), int(round(cfg.get('fade_beats', 1) * beat))
        s0 = int(round(tr['downbeat'] * alpha * sr + tr['start_bar'] * bar))
        out, rho = crossfade(y, s0, L, X, cfg.get('curve', 'rhocomp'))
        name = os.path.splitext(os.path.basename(tr['src']))[0] + cfg.get('suffix', f'_loop_{T:g}bpm')
        loops[name] = (out, sr)
        print(f'{name}: start {s0 / sr:.4f} s (stretched), {L} samples, rho {rho:+.2f}, peak {np.abs(out).max():.3f}')
    pk = max(np.abs(o).max() for o, _ in loops.values())
    g = min(1.0, 10 ** (cfg.get('peak_dbfs', -0.2) / 20) / pk)
    print(f'common gain {20 * np.log10(g):.2f} dB (same for all tracks: keeps their balance)')
    rng = np.random.default_rng(1)
    for name, (o, sr) in loops.items():
        z = o * g + (rng.random(o.shape) - rng.random(o.shape)) / 32768  # TPDF dither
        write(os.path.join(cfg['out_dir'], name + '.wav'), z, sr, 2)
    a.paths = [os.path.join(cfg['out_dir'], n + '.wav') for n in loops]
    a.target, a.fade_beats = T, cfg.get('fade_beats', 1)
    cmd_verify(a)


def cmd_verify(a):
    files = []
    for p in a.paths:
        files += sorted(glob.glob(os.path.join(p, '*.wav'))) if os.path.isdir(p) else [p]
    lens = set()
    for p in files:
        x, sr, _ = read(p)
        n = len(x)
        lens.add(n)
        beat, bar = grid(a.target, sr)
        X = int(round(a.fade_beats * beat))
        T = np.concatenate([x, x, x])
        print(f'{os.path.basename(p)}: {n} frames = {n / bar:.3f} bars')
        print(f'  seam loudness  before {db(T[n - 2 * X:n - X]):.2f}  fade {db(T[n - X:n]):.2f}  '
              f'after {db(T[n:n + X]):.2f} dB')
        d = np.abs(np.diff(x, axis=0)).max(1)
        print(f'  wrap jump {np.abs(x[0] - x[-1]).max():.5f} vs file p99.9 step {np.percentile(d, 99.9):.5f}'
              ' (jump must be smaller)')
        m = T.mean(1)
        hf = bandpass(m, sr, 10000, sr / 2)
        w = 132
        e = lambda i: np.mean(hf[i:i + w] ** 2)  # noqa: E731
        med = np.median([e(i) for i in range(n, 2 * n, w * 7)])
        burst = lambda s: 10 * np.log10(max(e(s - w + j) for j in range(0, 2 * w, w // 2)) / med)  # noqa: E731
        nb = int(round(n / bar))
        print(f'  HF burst seam {burst(n):+.1f} dB | inner bar lines: ' +
              ' '.join(f'{burst(n + int(k * bar)):+.1f}' for k in range(1, nb)))
        f, fps = flux(m, sr, h=128)
        t = np.arange(len(f)) / fps

        def ph(t0, t1):
            sel = (t >= t0) & (t < t1)
            return np.angle(np.sum(f[sel] * np.exp(-2j * np.pi * a.target / 60 * t[sel])))
        sh = [np.angle(np.exp(1j * (ph(c, c + 6) - ph(c - 6, c)))) / (2 * np.pi) * 60 / a.target * 1000
              for c in [(n + k * bar) / sr for k in range(nb)]]
        print(f'  beat-phase shift seam {sh[0]:+.1f} ms | inner bar lines: ' + ' '.join(f'{s:+.1f}' for s in sh[1:]))
        prof = beat_profile(m[:n], sr, 0, beat, nb)
        print('  attack by beat 1-4  kick ' + ' '.join(f'{q:.0f}' for q in prof['kick']) +
              ' | crash ' + ' '.join(f'{q:.0f}' for q in prof['crash']))
    print('ALL SAME LENGTH' if len(lens) == 1 else f'LENGTH MISMATCH: {sorted(lens)}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('analyze')
    p.add_argument('paths', nargs='+')
    for nm in ('candidates', 'seamlag'):
        p = sp.add_parser(nm)
        p.add_argument('src')
        p.add_argument('--bpm', type=float, required=True, help='source tempo')
        p.add_argument('--target', type=float, required=True, help='target tempo')
        p.add_argument('--downbeat', type=float, required=True, help='first downbeat in source seconds (~0)')
        p.add_argument('--bars', type=int, default=8)
        if nm == 'candidates':
            p.add_argument('--fade-beats', type=float, default=1)
            p.add_argument('--usable-end', type=float, help='source seconds; default fade start - 0.5 s')
        else:
            p.add_argument('--start-bar', type=int, required=True)
    p = sp.add_parser('build')
    p.add_argument('config')
    p = sp.add_parser('verify')
    p.add_argument('paths', nargs='+')
    p.add_argument('--target', type=float, required=True)
    p.add_argument('--fade-beats', type=float, default=1)
    a = ap.parse_args()
    {'analyze': cmd_analyze, 'candidates': cmd_candidates, 'seamlag': cmd_seamlag,
     'build': cmd_build, 'verify': cmd_verify}[a.cmd](a)


if __name__ == '__main__':
    main()
