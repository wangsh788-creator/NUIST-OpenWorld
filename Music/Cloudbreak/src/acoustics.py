"""Acoustic colour, room impulse generation and linear stereo mix tools."""

from instruments import *


def bell(x, center, level, q):
    a = 10 ** (level / 40.0)
    w = TAU * center / SR
    alpha = sin(w) / (2 * q)
    b = [1 + alpha * a, -2 * cos(w), 1 - alpha * a]
    c = [1 + alpha / a, -2 * cos(w), 1 - alpha / a]
    return signal.lfilter(b, c, x, axis=0).astype("f4")


def acoustics(x, mode):
    if mode == "piano":
        x = colour(x, 45, 11670, 2)
        x = bell(x, 209, 0.89, 0.74)
        x = bell(x, 775, -2.42, 0.97)
        x = bell(x, 2290, 1.52, 0.68)
        x = body(x, mode)
    elif mode == "guitar":
        x = colour(x, 86, 8230, 2)
        x = bell(x, 207, 1.81, 0.97)
        x = bell(x, 449, -1.88, 0.82)
        x = bell(x, 3010, 0.57, 0.51)
        x = body(x, mode)
    elif mode == "strings":
        x = colour(x, 117, 8170, 2)
        x = bell(x, 475, -1.54, 0.64)
        x = bell(x, 2110, -1.71, 0.8)
        x = bell(x, 4620, 1.24, 0.49)
    elif mode == "air":
        x = colour(x, 210, 10420, 2)
    elif mode == "bass":
        x = colour(x, 34, 3150, 2)
        x = bell(x, 142, -1.6, 0.78)
    elif mode == "drums":
        x = colour(x, 35, 15800, 2)
        x = bell(x, 1810, -0.73, 0.91)
    else:
        raise ValueError(mode)
    return x


def body(x, mode):
    """Short, normalized plate/box response. No recorded impulse."""
    guitar = mode == "guitar"
    rng = np.random.default_rng(810 if guitar else 218)
    t = times(0.179 if guitar else 0.249)
    ir = np.zeros_like(t)
    resonances = (
        [102, 182, 205, 232, 307, 391, 528, 641, 837, 1200, 1587, 2680]
        if guitar
        else [
            93,
            136,
            157,
            188,
            211,
            226,
            256,
            281,
            310,
            347,
            382,
            436,
            512,
            567,
            606,
            643,
            711,
            768,
            832,
            899,
            1059,
            1240,
            1580,
            2210,
            2970,
        ]
    )
    for f in resonances:
        ring = (0.029 if guitar else 0.041) * rng.uniform(0.63, 1.17) * (213 / f) ** 0.47
        ir += np.sin(TAU * f * t + rng.uniform(-pi, pi)) * np.exp(-t / ring) * rng.uniform(0.36, 1.2)
    ir = fade(ir * smooth(t, 0, 0.0008))
    ir = ir / np.sqrt((ir * ir).sum())
    voice = signal.oaconvolve(x, ir[:, None], axes=0)[: len(x)]
    voice = colour(voice, 73, 7195)
    gain = 0.32 if guitar else 0.17
    return x + np.float32(gain * rms(x) / max(1e-9, rms(voice))) * voice


def response(seed, size):
    """Early reflections in a stereo chamber and three diffuse tail bands."""
    rng = np.random.default_rng(seed)
    t = times(size * 2.54)
    ir = np.zeros_like(t)
    for lo, hi, life, volume in [
        (135, 654, 0.391, 0.54),
        (625, 3477, 0.275, 1.0),
        (3120, 9340, 0.168, 0.49),
    ]:
        band = bandnoise(rng, t, lo, hi, 2)
        ir += band * np.exp(-t / (life * size)) * smooth(t, 0.023, 0.058 * size) * volume
    ir = fade(ir, 0.04)
    ir = ir / np.sqrt((ir * ir).sum())
    for d, g in [
        (12.8, 0.36),
        (18.1, -0.28),
        (21.9, 0.26),
        (29.7, 0.18),
        (36.6, -0.17),
        (42.1, 0.15),
        (55.4, 0.12),
        (71.2, -0.093),
    ]:
        ir[count(0.001 * (d + rng.uniform(-1.83, 1.83)) * size)] += g
    return ir.astype("f4")


def stage(x, mode):
    # Preserve the direct stereo image. Early wall reflections favour the
    # opposite channel, the two diffuse tails use independent phases.
    dry = acoustics(x, mode)
    volume, size, seed = {
        "piano": (0.34, 1.04, 1200),
        "guitar": (0.263, 0.91, 2200),
        "strings": (0.491, 1.21, 3200),
        "air": (0.64, 1.25, 4200),
        "bass": (0.045, 0.74, 5200),
        "drums": (0.273, 0.69, 6200),
    }[mode]
    wet = np.empty_like(dry)
    for ch in range(2):
        send = dry[:, ch] * 0.356 + dry[:, 1 - ch] * 0.644
        send = colour(send, 167 if mode != "drums" else 332, 7660)
        wet[:, ch] = signal.oaconvolve(send, response(seed + ch, size))[: len(x)]
    wet = colour(wet, 118, 9250)
    vol = volume * rms(dry) / max(1.0e-8, rms(wet))
    wet *= np.float32(vol)
    return dry + wet


def add(buf, when, x, level=1.0, pan=0.0):
    s = round(SR * when)
    if s >= len(buf) or s + len(x) <= 0:
        return
    if s < 0:
        x = x[-s:]
        s = 0
    n = min(len(x), len(buf) - s)
    p = (min(1.0, max(-1.0, pan)) + 1.0) * pi * 0.25
    buf[s : s + n, 0] += x[:n] * np.float32(cos(p) * level)
    buf[s : s + n, 1] += x[:n] * np.float32(sin(p) * level)
