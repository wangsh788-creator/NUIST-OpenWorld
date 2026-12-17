"""Original acoustic and electronic instruments. No read path for sample audio."""

from math import pi, sin, cos, log2
from pathlib import Path
import wave
import numpy as np
from scipy import signal

SR = 48000
BPM = 120
BEAT = 60 / BPM
BARS = 45
LEN = SR * 90
TAU = 2 * pi
HOME = Path(__file__).resolve().parents[1]


def amp(db):
    return 10.0 ** (np.asarray(db) / 20.0)


def db(x):
    return 20 * np.log10(np.maximum(1e-10, x))


def count(seconds):
    return max(1, round(seconds * SR))


def times(duration):
    return np.arange(count(duration), dtype="f4") / SR


def hz(m):
    return 440 * 2.0 ** ((m - 69) / 12.0)


def smooth(t, a, b):
    val = np.clip((t - a) / (b - a), 0.0, 1.0)
    return val * val * (3 - 2 * val)


def rms(x):
    return np.sqrt(np.mean(x.astype("f8") ** 2))


def normal(x):
    return x / np.float32(max(1.0e-8, rms(x)))


def fade(x, seconds=0.008):
    n = min(len(x) // 2, count(seconds))
    x[-n:] *= 0.5 + 0.5 * np.cos(np.linspace(0, pi, n))
    return x


def colour(x, lo=0, hi=0, n=2):
    if lo:
        x = signal.sosfilt(signal.butter(n, lo, "highpass", fs=SR, output="sos"), x, axis=0)
    if hi:
        x = signal.sosfilt(signal.butter(n, hi, "lowpass", fs=SR, output="sos"), x, axis=0)
    return x.astype("f4")


def bandnoise(rng, t, lo, hi, order=2):
    return normal(colour(rng.standard_normal(t.shape, dtype="f4"), lo, hi, order))


def curve(rng, t, rate=7):
    """Unit-scale smooth, aperiodic motion at an approximate event rate."""
    pts = 2 + int(rate * t[-1])
    v = rng.uniform(-1, 1, pts)
    return np.interp(t, np.linspace(0, t[-1], pts), v).astype("f4")


def lobe(f, center, octaves):
    return np.exp(-0.5 * (np.log2(f / center) / octaves) ** 2)


def transient(x, rng, gain, lo, hi, d, t0=0.0, attack=0.0009):
    offset = max(0, round(t0 * SR))
    t = times(6 * d + attack)[: len(x) - offset]
    if len(t) < 12:
        return
    env = np.exp(-t / d) * smooth(t, 0.0, attack)
    x[offset : offset + len(t)] += gain * env * bandnoise(rng, t, lo, hi)


def piano(m, v, sustain, rng):
    """Felt hammer, energy transfer to two or three lightly mistuned strings.

    Each partial beats at its own rate, initially dissipates rapidly and then
    rings more quietly through the bridge. A per-key damper follows the pedal.
    """
    f = hz(m + np.sign(m - 60) * 0.000034 * (m - 60) ** 2 + rng.uniform(-0.012, 0.012))
    t = times(sustain + 0.47)
    y = np.zeros_like(t)
    n = min(37, max(6, int(10500 / f)))
    b = 0.000132 * 2 ** ((m - 57) / 17) + 0.00003 * 2 ** ((44 - m) / 8)
    bend = 0.00032 * (1.0 - np.exp(-t / 0.041))
    key = np.random.default_rng(421 + int(m))
    gain = (0.0, 1.23, 0.98, 0.68, 0.49, 0.54, 0.42, 0.27, 0.21, 0.47, 0.74, 0.75, 0.73, 0.6)
    pos = 0.124 + rng.uniform(-0.012, 0.009) + 0.012 * (m - 60) / 24
    detune = rng.uniform(0.00027, 0.00067) * (1 + 0.26 * lobe(f, 225.0, 0.88))
    lam = 0.83 * (311 / f) ** 0.398
    bass = np.clip((54 - m) / 18, 0.0, 1.0)
    for k in range(1, n + 1):
        fk = f * k * ((1 + b * k * k) / (1 + b)) ** 0.5
        if fk > 13700:
            break
        # Hammer contact width, strike position, board radiation resistance.
        contact = 0.4 + 0.6 * abs(sin(pi * k * pos)) ** 0.74
        roll = np.exp(-fk / (2210 + 4230 * v))
        bridge = (
            1
            + 0.23 * lobe(fk, 188, 0.18)
            + 0.19 * lobe(fk, 384, 0.12)
            + 0.21 * lobe(fk, 762, 0.22)
            + 0.15 * lobe(fk, 1560, 0.30)
        )
        peak = gain[min(k, len(gain) - 1)] * key.uniform(0.94, 1.06)
        if k == 1:
            peak *= 1.0 - 0.58 * bass
        elif k < 5:
            peak *= 1 + 0.27 * bass
        elif k > 8:
            peak *= 1.17
        w = peak * contact * roll * bridge * rng.uniform(0.94, 1.06) / (k ** (1.21 - 0.25 * v))
        # Slightly different speaking lengths and polarizations.
        a = TAU * fk * t + TAU * fk * 0.11 * bend + key.uniform(-pi, pi) + rng.uniform(-0.07, 0.08)
        beat = TAU * (fk * detune + 0.016) * t
        if k <= 11:
            wavelet = (
                np.sin(a) * 0.559
                + np.sin(a + beat + 0.031 * k) * 0.241
                + np.sin(a - 0.86 * beat - 0.027 * k) * 0.2
            )
        else:
            wavelet = np.sin(a) * (0.57 + 0.43 * np.cos(beat))
        early = lam / (1 + 0.24 * k + 0.00049 * fk)
        late = 1.81 * lam / (1 + 0.17 * k + 0.000081 * fk)
        env = (
            0.56 * np.exp(-t / early)
            + 0.32 * np.exp(-t / late)
            + (0.119 + 0.526 * min(1.0, k / 7)) * np.exp(-t / 0.056)
        )
        y += np.float32(w) * wavelet * env
    # Short, pitch-independent bridge modes and very quiet non-speaking
    # string lengths. They colour only the attack and decay rapidly.
    q = t[: count(0.351)]
    r = t[: count(0.243)]
    for i, mode in enumerate((104, 171, 220, 313, 344, 438, 579, 692, 775, 989, 1420, 2448)):
        ring = (0.038 + 0.026 * rng.random()) * (427 / mode) ** 0.189
        shape = np.exp(-q / ring) * smooth(q, 0.0001, 0.0021 + 0.0008 * i)
        y[: len(q)] += (
            np.float32(0.0293 * (1.2 - 0.44 * v))
            * np.sin(TAU * mode * q + key.uniform(-2.9, 2.9))
            * shape
        )
    for j in (2.29, 3.079, 4.63, 6.324, 7.652, 9.411):
        freq = f * j
        if freq < 10450:
            y[: len(r)] += (
                (0.022 + 0.009 * v) * np.sin(TAU * freq * r + key.uniform(-pi, pi)) * np.exp(-r / 0.059)
            )
    y *= smooth(t, 0.00061, 0.0031 + 0.0027 * (1 - v))
    release = np.maximum(0, t - sustain)
    y *= np.exp(-release * (14 + 5 * lobe(f, 500, 0.65)))
    transient(y, rng, 0.086 + 0.027 * v, 107, 592, 0.037, 0.0002, 0.0028)
    transient(y, rng, 0.024 + 0.023 * v, 597, 1820, 0.019, 0.0007, 0.0024)
    transient(y, rng, 0.027 + 0.054 * v, 1450, 3230 + 3800 * v, 0.009)
    transient(y, rng, 0.016, 82, 740, 0.035, sustain, 0.006)
    return fade(y) * np.float32(v**1.16 * 0.824 * (325 / f) ** 0.069)


def guitar(m, v, sustain, rng, muted=False, harmonic=False):
    """Finger displacement on nylon strings with a moving pick point."""
    f = hz(m + rng.uniform(-0.028, 0.024))
    t = times(sustain + (0.19 if muted else 0.35))
    pos = rng.uniform(0.154, 0.241)
    y = np.zeros_like(t)
    bend = 0.000199 * (1.0 - np.exp(-t / 0.037)) * rng.uniform(0.57, 1.2)
    wave = (t + bend) * TAU * f
    if f >= 287 and not muted:
        wave += 0.078 * smooth(t, 0.12, 0.34) * np.sin(t * TAU * 4.6)
    for k in range(1, min(34, int(12500 / f)) + 1):
        fk = k * f
        if harmonic:
            col = (1.0, 0.32, 0.12, 0.046)[min(k - 1, 3)] * (1 / k**0.53)
        else:
            col = sin(pi * k * pos) / (sin(pi * pos) * k**1.41)
        board = (
            0.72
            + 0.28 * lobe(fk, 107, 0.22)
            + 0.46 * lobe(fk, 205, 0.22)
            + 0.31 * lobe(fk, 383, 0.24)
            + 0.15 * lobe(fk, 668, 0.33)
        )
        w = col * board * rng.uniform(0.92, 1.08) * np.exp(-fk / (3900 + 2670 * v))
        life = (0.069 if muted else 0.58 if not harmonic else 1.22) * (236 / f) ** 0.19
        phase = wave * k * (1 + 0.000012 * k * k) + rng.uniform(-0.5, 0.5) + 0.61 * k
        envelope = np.exp(-t * (1 + 0.24 * (k - 1)) / life)
        env2 = np.exp(-t / (0.015 + 0.51 / max(1, k)))
        y += np.float32(w) * (0.83 * envelope + 0.17 * env2) * np.sin(phase)
    y *= smooth(t, 0.00034, 0.0029)
    y *= np.exp(-np.maximum(0, t - sustain) * (29 if muted else 19))
    # A noisy pluck reflected from bridge to nut. The high partials die first.
    one = times(1.0 / f)
    string = bandnoise(rng, one, 830, 7440)
    light = np.resize(string, count(0.179))
    a = t[: len(light)]
    y[: len(a)] += 0.061 * light[: len(a)] * np.exp(-a / 0.026) * smooth(a, 0, 0.001)
    transient(y, rng, 0.073, 1730, 6740, 0.0084)
    transient(y, rng, 0.085, 629, 1410, 0.014)

    transient(y, rng, 0.098 if muted else 0.072, 161, 527, 0.029)
    if not harmonic and rng.random() < 0.31:
        transient(y, rng, 0.005, 680, 3450, 0.018, sustain, 0.011)
    return fade(y) * np.float32(0.93 * v**1.15)


def bow(m, v, dur, rng, chair, carry=None, slur=False):
    """One player, played under a single bow. Chair 0 .. 3 goes high to low."""
    f = hz(m)
    t = times(dur + (0.14 if slur else 0.31))
    deep = chair >= 2
    vibrato = 5.12 + rng.uniform(-0.34, 1.16) - 0.47 * deep
    vibrato_depth = rng.uniform(0.093, 0.173) * (0.61 if deep else 1.0) * smooth(t, 0.091, 0.434)
    cents = curve(rng, t, 4.6) * 0.045 + curve(rng, t, 31) * 0.019 + rng.uniform(-0.043, 0.043)
    drift = 0.411 * curve(rng, t, 1.21)
    cents += vibrato_depth * np.sin(TAU * t * vibrato + drift + rng.uniform(-2, 2))
    if carry is not None and abs(m - carry) <= 5:
        cents += 0.26 * (carry - m) * np.exp(-t / 0.032)
    else:
        cents -= rng.uniform(0.05, 0.24) * np.exp(-t / 0.036)
    phase = np.remainder(np.cumsum((f * TAU / SR) * np.exp2(cents / 12), dtype=np.float64), TAU)
    phase = phase.astype("f4") + np.float32(rng.uniform(0, TAU))
    y = np.zeros_like(t)
    body = [1.0, 0.93, 0.8, 0.563][chair] * rng.uniform(0.976, 1.025)
    contact = rng.uniform(0.049, 0.119)
    pressure = curve(rng, t, 3.2) * 0.18 + curve(rng, t, 29) * 0.057
    brilliance = 0.91 + 0.359 * np.exp(-t / 0.165) + pressure
    # Different body resonances per player and register. Tops round off
    # around 7 kHz. Gentle bow friction sits underneath the pitched sound.
    for k in range(1, min(42, int(11600 / f)) + 1):
        h = f * k
        col = (
            0.56
            + 0.46 * lobe(h, 302 * body, 0.173)
            + 0.62 * lobe(h, 476 * body, 0.173)
            + 0.27 * lobe(h, 975 * body, 0.317)
            + 0.84 * lobe(h, 2670 * body, 0.335)
            + 0.23 * lobe(h, 3690 * body, 0.236)
        )
        w = col * (0.57 + 0.53 * abs(sin(pi * contact * k))) * rng.uniform(0.79, 1.1)
        w = w * np.exp(-h / (4340 + v * 1440)) / (k ** (1.229 - 0.165 * v))
        friction = np.float32(0.006 * k) * pressure
        partial = np.float32(w) * np.sin(k * phase + rng.uniform(-1.24, 1.72) + friction)
        y += partial if h < 1050 else partial * brilliance
    y += (0.021 + 0.008 * v) * bandnoise(rng, t, 1050, 6150)
    y += 0.009 * bandnoise(rng, t, 180, 1230)
    transient(y, rng, 0.054, 890, 4370, 0.047, 0.001, 0.023)
    onset = rng.uniform(0.106, 0.187) * (0.64 if carry is not None else 1.0)
    end = 0.16 if slur else 0.243
    env = smooth(t, 0.001, min(onset, dur * 0.63)) * (1 - smooth(t, dur - 0.019, dur + end))
    env *= 0.776 + 0.189 * np.sin(pi * t / dur) + 0.091 * curve(rng, t, 3.1)
    env *= 0.724 + 0.321 * smooth(t, 0.0, dur * 0.61) + 0.171 * np.exp(-t / 0.22)
    if dur < 0.53:
        env *= 0.71 + 0.58 * np.exp(-t / 0.137)
    return fade(y * env) * np.float32(v**1.14 * 0.67)


def bass(m, v, sustain, rng, plucked=True):
    f = hz(m + rng.uniform(-0.007, 0.007))
    t = times(sustain + 0.139)
    phase = TAU * f * (t + 0.0011 * (1.0 - np.exp(-t / 0.019)))
    body = np.sin(phase) + 0.33 * np.sin(phase * 2.00007) + 0.139 * np.sin(phase * 3.0004 + 0.3)
    upper = 0.093 * np.sin(phase * 4.002) + 0.048 * np.sin(phase * 5.007)
    y = np.tanh(0.91 * (body + np.exp(-t / 0.192) * upper))
    y *= 0.68 * np.exp(-t / 0.786) + 0.32 * np.exp(-t / 1.93)
    y *= smooth(t, 0.0005, 0.007 if plucked else 0.029) * np.exp(-np.maximum(0, t - sustain) * 30)
    transient(y, rng, 0.047 if plucked else 0.009, 314, 1840, 0.014)
    return fade(y) * np.float32(v**1.06)


def halo(m, v, dur, rng):
    # A single high flageolet and its faint afterimage, like diffuse skylight.
    t = times(dur + 0.65)
    f = hz(m)
    p = TAU * f * t
    y = (0.67 * np.sin(p) + 0.33 * np.sin(p * 1.0019 + 0.58)) * 0.68
    y += (0.15 * np.sin(p * 2.001) + 0.068 * np.sin(p * 3.009) + 0.057 * np.sin(p * 4.21)) * np.exp(
        -t / 0.56
    )
    y *= smooth(t, 0.001, 0.024) * np.exp(-t / 0.907)
    y *= 1 - smooth(t, dur, dur + 0.63)
    return y * np.float32(v * 0.62)


def membrane(kind, v, t, rng):
    """Coupled skin, air volume and shell modes. No sample triggering."""
    kick = kind == "k"
    rim = kind == "r"
    fundamental = {"k": 65.2, "s": 194.0, "r": 408.0, "t1": 129.0, "t2": 98.0}[kind]
    fundamental *= rng.uniform(0.981, 1.023)
    contact = rng.uniform(0.0029, 0.0041)
    # The contact and decay change with stick speed. Randomize the
    # frequencies lightly to avoid identical attacks on successive hits.
    ratios = (1, 1.49, 1.59, 2.11, 2.315, 2.654, 2.914, 3.15, 3.60, 3.96, 4.32, 5.057)
    if kick:
        weights = (0.82, 0.11, 0.27, 0.19, 0.105, 0.089, 0.076, 0.05, 0.043, 0.016, 0.012, 0.009)
        life = 0.129
    elif rim:
        weights = (0.21, 0.14, 0.173, 0.113, 0.096, 0.102, 0.14, 0.08, 0.053, 0.049, 0.03, 0.028)
        life = 0.031
    else:
        weights = (0.46, 0.22, 0.217, 0.116, 0.109, 0.09, 0.076, 0.056, 0.042, 0.038, 0.028, 0.024)
        life = 0.092
    y = np.zeros_like(t)
    for i, (r, w) in enumerate(zip(ratios, weights)):
        reson = fundamental * r * rng.uniform(0.974, 1.019)
        decay = life * rng.uniform(0.81, 1.08) / r**0.73
        a = rng.uniform(-0.91, 1.19) if i > 0 else 0.087
        sweep = (0.44 if kick else 0.18) * 0.021 * reson * (1.0 - np.exp(-t / 0.021))
        y += np.float32(w) * np.sin(TAU * (reson * t + sweep) + a) * np.exp(-t / decay)
    if kick:
        # Front head blooms just behind the foot strike. The felt click
        # is audible at small speaker sizes without a huge sub drop.
        y += 0.36 * np.sin(TAU * t * 53.3 - 0.55) * np.exp(-t / 0.117) * smooth(t, 0, 0.014)
        y += 0.16 * bandnoise(rng, t, 103, 372, 3) * np.exp(-t / 0.048)
        transient(y, rng, 0.169, 541, 2310, 0.012)
        transient(y, rng, 0.067, 1760, 4090, 0.008)
        y = np.tanh(y * 1.22)
    elif kind == "s":
        # Wires respond in bursts, with a quieter delayed response on the
        # bottom head. The stick and the body decay at different rates.
        wire = 0.26 * bandnoise(rng, t, 1720, 8270) + 0.172 * bandnoise(rng, t, 840, 3670)
        grain = 1.0 + 0.41 * curve(rng, t, 422) + 0.23 * curve(rng, t, 87)
        y += wire * grain * np.exp(-t / 0.077) * smooth(t, 0, 0.0061)
        transient(y, rng, 0.316, 430, 2140, 0.016)
        transient(y, rng, 0.163, 1560, 4620, 0.027, 0.016, 0.0093)
        transient(y, rng, 0.092, 5540, 8810, 0.102, 0.016, 0.014)
        y = np.tanh(y * 1.31)
    elif rim:
        transient(y, rng, 0.296, 693, 2680, 0.009)
        transient(y, rng, 0.112, 2080, 7420, 0.013)
        transient(y, rng, 0.154, 331, 861, 0.014, 0.006, 0.005)
    else:
        transient(y, rng, 0.105, 460, 3700, 0.027)
    return y * smooth(t, 0.00003, contact * 0.46)


def grains(t, rng, count0, kind):
    # Stereo shakers are made from short grains, each with a different
    # decay and contact angle. The envelope follows the hand reversal.
    g = np.zeros_like(t)
    mean = 0.026 if kind == "sh" else 0.0073
    for _ in range(count0):
        start = count(abs(rng.normal(mean, mean * 0.82)))
        if start > len(t) - 8:
            continue
        q = t[: count(rng.uniform(0.0014, 0.0057))][: len(t) - start]
        f = rng.uniform(1800, 9530)
        g[start : start + len(q)] += (
            np.exp(-q * 1132) * np.sin(TAU * q * f + rng.uniform(-1, 1)) * rng.uniform(0.29, 1.0)
        )
    g = colour(g, 3270, 12580)
    return normal(g)


def drums(kind, v, rng):
    if kind in ("k", "s", "r", "t1", "t2"):
        t = times(0.61 if kind != "r" else 0.27)
        x = membrane(kind, v, t, rng)
    elif kind == "cl":
        t = times(0.348)
        x = np.zeros_like(t)
        for i in range(3):
            transient(x, rng, 0.198, 641, 3420, 0.014, 0.008 * i + rng.uniform(0, 0.004))
        transient(x, rng, 0.101, 663, 5660, 0.056, 0.019, 0.021)
    elif kind in ("h", "o", "sh"):
        dur = {"h": 0.197, "o": 0.583, "sh": 0.128}[kind]
        t = times(dur)
        if kind == "sh":
            x = 0.103 * grains(t, rng, 316, kind)
            x += (
                0.143
                * bandnoise(rng, t, 3100, 8960)
                * smooth(t, 0, 0.034)
                * (1 - smooth(t, 0.049, 0.124))
            )
        else:
            x = 0.055 * grains(t, rng, 182, kind)
            z = np.zeros_like(t)
            for j in range(16):
                f = rng.uniform(2520, 11700)
                z += (
                    0.054
                    * np.sin(TAU * f * t + rng.uniform(0, TAU))
                    * np.exp(-t / rng.uniform(0.025, 0.137))
                )
            x += (z + 0.31 * bandnoise(rng, t, 3900, 13020)) * np.exp(
                -t / (0.100 if kind == "o" else 0.027)
            )
            transient(x, rng, 0.152, 1120, 3410, 0.013)
        x *= smooth(t, 0.00001, 0.0014)
    elif kind == "c":
        t = times(1.89)
        x = bandnoise(rng, t, 2880, 9330) * 0.183 + bandnoise(rng, t, 1430, 4990) * 0.094 * np.exp(
            -t / 0.183
        )
        x *= smooth(t, 0, 0.014) * np.exp(-t / 0.377)
    else:
        raise ValueError(kind)
    return fade(x) * np.float32(v)


def wind(dur, rng):
    # Softly bowed noise in two lengths of resonating air column.
    t = times(dur)
    y = bandnoise(rng, t, 275, 1040) * 0.42 + bandnoise(rng, t, 1220, 5740) * smooth(t, 0, dur) * 0.36
    y += bandnoise(rng, t, 3620, 9410) * 0.083
    return fade(y * smooth(t, 0, dur) ** 1.7 * (1 - smooth(t, 0.893 * dur, dur)))


def pcm(path, a, dither=True, bits=24):
    """Header and interleaved little-endian signed integer PCM."""
    path = Path(path)
    path.parent.mkdir(exist_ok=True, parents=True)
    assert bits in (16, 24) and a.ndim == 2 and a.shape[1] == 2
    assert np.isfinite(a).all() and abs(a).max() < 0.99999
    source = np.random.default_rng(219)
    with wave.open(str(path), "wb") as f:
        f.setparams((2, bits // 8, SR, len(a), "NONE", "NONE"))
        for offset in range(0, len(a), SR):
            block = a[offset : offset + SR].astype("f8").reshape(-1)
            q = block * float(1 << (bits - 1))
            if dither:
                q += (source.random(q.shape) - source.random(q.shape)) * (abs(block) > 2.0e-7)
            if bits == 16:
                data = np.clip(np.rint(q), -32768, 32767).astype("<i2").tobytes()
            else:
                q = np.clip(np.rint(q), -8388608, 8388607).astype("<i4")
                data = q.view("u1").reshape(-1, 4)[:, :3].tobytes()
            f.writeframesraw(data)
