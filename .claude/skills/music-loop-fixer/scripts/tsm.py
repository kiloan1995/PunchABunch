"""Pitch-preserving time-scale modification: HPSS + phase-locked vocoder (harmonic) + OLA (percussive).
Stereo-coherent: phases are propagated on the mid signal, per-channel phase offsets kept from analysis."""
import numpy as np
from numpy.lib.stride_tricks import sliding_window_view as swv


def stft(x, N, H):
    w = np.hanning(N + 1)[:N]
    x = np.pad(x, (N, N))
    nf = (len(x) - N) // H + 1
    idx = np.arange(N)[None, :] + H * np.arange(nf)[:, None]
    return np.fft.rfft(x[idx] * w, axis=1)


def istft(X, N, H, length):
    w = np.hanning(N + 1)[:N]
    fr = np.fft.irfft(X, n=N, axis=1) * w
    out = np.zeros(H * (len(X) - 1) + N)
    nrm = np.zeros_like(out)
    for k in range(len(X)):
        out[k * H:k * H + N] += fr[k]
        nrm[k * H:k * H + N] += w * w
    out /= np.maximum(nrm, 1e-8)
    return out[N:N + length]


def medfilt_axis(M, L, axis):
    pad = [(0, 0), (0, 0)]
    pad[axis] = (L // 2, L // 2)
    Mp = np.pad(M, pad, mode='reflect')
    return np.median(swv(Mp, L, axis=axis), axis=-1)


def hpss(x, N=2048, H=512, L=17):
    """x: (n, ch). Returns harmonic, percussive (n, ch). Soft masks from mid magnitude."""
    n = len(x)
    Xs = [stft(x[:, c], N, H) for c in range(x.shape[1])]
    mag = np.abs(sum(Xs)) / x.shape[1]
    Hm = medfilt_axis(mag, L, 0)
    Pm = medfilt_axis(mag, L, 1)
    mh = Hm ** 2 / (Hm ** 2 + Pm ** 2 + 1e-12)
    h = np.stack([istft(X * mh, N, H, n) for X in Xs], 1)
    return h, x - h


def pv_stretch(x, alpha, N=4096, Hs=1024):
    """Phase vocoder with identity phase locking. x: (n, ch); output length round(n*alpha)."""
    n, ch = x.shape
    outlen = int(round(n * alpha))
    w = np.hanning(N + 1)[:N]
    xp = np.pad(x, ((2 * N, N + 4 * N), (0, 0)))
    nfo = outlen // Hs + 3
    ta = np.round((np.arange(nfo) * Hs - N / 2) / alpha + 2 * N - N / 2).astype(int)
    omega = 2 * np.pi * np.arange(N // 2 + 1) / N
    out = np.zeros((nfo * Hs + N, ch))
    nrm = np.zeros(nfo * Hs + N)
    mid = x.mean(1)
    midp = np.pad(mid, (2 * N, N + 4 * N))
    prev_ph = None
    prev_out = None
    for k in range(nfo):
        a = ta[k]
        Xm = np.fft.rfft(midp[a:a + N] * w)
        Xc = [np.fft.rfft(xp[a:a + N, c] * w) for c in range(ch)]
        mag = np.abs(Xm)
        ph = np.angle(Xm)
        if k == 0:
            yph = ph.copy()
        else:
            Ha = a - ta[k - 1]
            # peaks
            m = mag
            pk = np.where((m[2:-2] > m[1:-3]) & (m[2:-2] >= m[3:-1]) & (m[2:-2] > m[:-4]) & (m[2:-2] >= m[4:]))[0] + 2
            if len(pk) == 0:
                pk = np.array([int(np.argmax(m))])
            if Ha > 0:
                dphi = ph[pk] - prev_ph[pk] - omega[pk] * Ha
                dphi = (dphi + np.pi) % (2 * np.pi) - np.pi
                inst = omega[pk] + dphi / Ha
            else:
                inst = omega[pk]
            pk_out = prev_out[pk] + inst * Hs
            # region of influence: boundaries at midpoints between peaks
            bounds = (pk[:-1] + pk[1:]) / 2.0
            owner = np.searchsorted(bounds, np.arange(len(m)))
            yph = pk_out[owner] + ph - ph[pk][owner]
        # per-channel: keep analysis inter-channel phase relation to mid
        for c in range(ch):
            Y = np.abs(Xc[c]) * np.exp(1j * (yph + np.angle(Xc[c]) - ph))
            out[k * Hs:k * Hs + N, c] += np.fft.irfft(Y, n=N) * w
        nrm[k * Hs:k * Hs + N] += w * w
        prev_ph, prev_out = ph, yph
    out /= np.maximum(nrm, 1e-8)[:, None]
    return out[N:N + outlen]


def ola_stretch(x, alpha, N=512, Hs=256):
    n, ch = x.shape
    outlen = int(round(n * alpha))
    w = np.hanning(N + 1)[:N]
    xp = np.pad(x, ((2 * N, N + 4 * N), (0, 0)))
    nfo = outlen // Hs + 3
    ta = np.round((np.arange(nfo) * Hs - N / 2) / alpha + 2 * N - N / 2).astype(int)
    out = np.zeros((nfo * Hs + N, ch))
    nrm = np.zeros(nfo * Hs + N)
    for k in range(nfo):
        out[k * Hs:k * Hs + N] += xp[ta[k]:ta[k] + N] * w[:, None]
        nrm[k * Hs:k * Hs + N] += w
    out /= np.maximum(nrm, 1e-8)[:, None]
    return out[N:N + outlen]


def stretch(x, alpha):
    h, p = hpss(x)
    return pv_stretch(h, alpha) + ola_stretch(p, alpha)
