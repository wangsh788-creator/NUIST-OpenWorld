"""Verify all 12 sound cues against the 90 s, 30 fps native trailer.

Run from the repository root with Python, NumPy and SciPy:
    python tools/check_trailer.py .work/trailer-v100m
Pass --early-hoops for the earlier two-point cut. The normal cut uses a three.
Inputs are read-only. No UE, C++ compiler, intermediate PCM or generated files.
"""

import argparse
import math
from pathlib import Path
import re

import numpy as np
from scipy.io import wavfile
from scipy.signal import correlate, lfilter, resample_poly

RATE, FPS, SECONDS = 48000, 30, 90
FRAME = RATE // FPS
BANK = 24000
STEP = math.tau / BANK
LIMIT = 16.0  # ms, either side of a zero-based visual frame
MIN_R = 0.20


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read_pcm(path):
    rate, x = wavfile.read(path)
    require(x.dtype == np.int16 and x.ndim in (1, 2), f"{path}: expected 16-bit PCM")
    return rate, x


def mono(x):
    return (x if x.ndim == 1 else x.mean(axis=1)) / 32768.0


def sounds():
    # This script works in tools/ or a development subdirectory.
    for base in Path(__file__).resolve().parents:
        for suffix in ("Play/sound", "Unreal/Content/Campus/sound"):
            folder = base / suffix
            if (folder / "message.wav").is_file():
                return folder
    raise ValueError("Cannot locate the repository's sound bank")


def lowpass(samples, coeff):
    return lfilter([coeff], [1.0, coeff - 1.0], samples)


class Voice:
    """Recreate the relevant deterministic modes of FieldAudio and BreakAudio."""

    def __init__(self, n, seed, field):
        self.x = np.zeros(n)
        self.seed = seed
        self.field = field

    def pick(self, lo=0.0, hi=1.0):
        self.seed = (1664525 * self.seed + 1013904223) & 0xFFFFFFFF
        return lo + (hi - lo) * (self.seed >> 8) / 16777216.0

    def band(self, start, lo, hi, gain, decay, attack=None):
        # Preserve each generator's multiplication order. A one-sample difference
        # in the truncated length changes all later draws from the same seed.
        attack = attack or (0.0009 if self.field else 0.0006)
        i = int(start * BANK)
        count = int(decay * BANK * 7) if self.field else int(6 * decay * BANK)
        dst = self.x[i : i + count]
        noise = np.fromiter((self.pick(-1.0, 1.0) for _ in range(len(dst))), float, len(dst))
        upper = 1.0 - math.exp(-STEP * hi)
        filtered = lowpass(lowpass(noise, upper), upper)
        t = np.arange(len(dst)) / BANK
        dst += (
            gain
            * np.exp(-t / decay)
            * (1.0 - np.exp(-t / attack))
            * (filtered - lowpass(filtered, 1.0 - math.exp(-STEP * lo)))
        )

    def tone(self, start, hz, gain, decay, bend=0.0, attack=0.0, relax=0.010, cutoff=None):
        i = int(start * BANK)
        count = int(decay * BANK * 7) if self.field else int(6 * decay * BANK)
        if cutoff is not None:
            count = math.ceil(math.log(gain / cutoff) * decay * BANK)
        dst = self.x[i : i + count]
        k = np.arange(len(dst))
        phase = k + bend * np.expm1(-k / (relax * BANK)) / math.expm1(-1.0 / (relax * BANK))
        curve = gain * np.exp(-k / (decay * BANK))
        if attack:
            curve *= 1.0 - np.exp(-k / (attack * BANK))
        dst += np.sin(phase * STEP * hz) * curve

    def thud(self, t, hz, gain):
        self.tone(t, hz, gain, 0.072, 0.43, relax=0.014, cutoff=0.001)
        self.tone(t + 0.004, hz * 1.67, gain * 0.56, 0.041)
        self.tone(t, hz * 2.29, gain * 0.47, 0.021)
        self.band(t, 76, 760, gain * 2.1, 0.071)
        self.band(t, 140, 2510, gain * 2.1, 0.037)


def field_clip(key):
    # FieldAudio.inl. First shot at the main venue uses take = 1 + 1.
    cue, take, ms, target = {
        "start": (7, 0, 187, 0.099),
        "kick": (0, 2, 204, 0.094),
        "net": (4, 2, 330, 0.086),
    }[key]
    v = Voice(ms * BANK // 1000, 0x48ED131 + cue * 0x57AD49 + take * 0x18B95D53, True)
    pitch = v.pick(0.966, 1.035)
    if key == "start":
        v.tone(0.0, 881.0, 0.78, 0.063, -0.22, 0.003)
        v.tone(0.001, 1762.0, 0.105, 0.042, -0.22, 0.002)
        v.band(0.0, 480, 2130, 0.24, 0.009)
    elif key == "kick":
        v.band(0.0, 420, 2480, 0.54, 0.013, 0.003)
        for at, hz, level, tail, bend in [
            (0.005, 98, 1.04, 0.043, 0.92),
            (0.004, 216, 0.61, 0.037, 0.34),
            (0.005, 333, 0.33, 0.024, 0.24),
            (0.005, 547, 0.19, 0.014, 0.11),
        ]:
            v.tone(at, hz * pitch, level, tail, bend, 0.0013)
        v.band(0.004, 240, 3770, 1.43, 0.010)
        v.band(0.013, 960, 3150, 0.34, 0.027)
    else:
        v.tone(0.003, 183 * pitch, 0.35, 0.039, 0.64, 0.0013)
        v.band(0.0, 150, 1920, 1.56, 0.071, 0.007)
        v.band(0.008, 680, 3900, 0.83, 0.041, 0.004)
        for k in range(13):
            t, weight = 0.009 + 0.014 * k + v.pick(-0.004, 0.004), 1.0 - 0.058 * k
            # MSVC's Windows build evaluates the gain argument before frequency.
            level, hz = v.pick(0.08, 0.18), v.pick(288, 690)
            v.tone(t, hz, level * weight, 0.019, 0.15, 0.0013)
            v.band(t, 770, 3410, 0.91 * weight, 0.011)
        v.band(0.082, 270, 1510, 0.76, 0.048, 0.016)
    x = lowpass(v.x, 0.68)
    i = np.arange(len(x))
    x = (x - lowpass(x, 0.006)) * np.minimum(1.0, np.minimum(i / 32.0, i[::-1] / 522.0))
    return x * min(0.56 / np.max(abs(x)), target / np.sqrt(np.mean(x * x)))


def impact_clip(glass):
    # BreakAudio.inl: 20.66 and 21.46 m/s both select the full heavy layer.
    index = 1050 if glass else 6833
    take = (4 if glass else 0) + (index ^ (index >> 16)) % 4
    v = Voice(BANK * (17 if glass else 20) // 10, 0x1A9F21 + take * 0xB5297A4D, False)
    if glass:
        v.thud(0.0, 91.0, 0.76)
        v.tone(0.004, 593.0, 0.29, 0.059)
        v.band(0.008, 890, 9600, 1.4, 0.066)
        for j in range(112):
            u, hz = v.pick(), v.pick(1580, 4880)
            t = 0.004 + 0.129 * u if j < 31 else 0.134 + 1.047 * u * u
            gap, g = v.pick(0.065, 0.219), v.pick(0.05, 0.154) * (1.0 - 0.52 * t)
            for _ in range(1 if j < 31 else 3):
                v.tone(t, hz, g, 0.024)
                v.tone(t, hz * 1.64, 0.53 * g, 0.014)
                v.band(t, 1430, 8090, g * 2.7, 0.008)
                t, gap, g = t + gap, gap * 0.57, g * 0.48
    else:
        v.thud(0.0, 107.0, 0.89)
        v.tone(0.009, 313, 0.56, 0.04)
        v.tone(0.013, 715, 0.37, 0.023)
        for _ in range(58):
            u = v.pick()
            t, g = 0.01 + 0.67 * u * u, 0.44 - 0.26 * u
            v.band(t, 330, 5500, g * 2.6, 0.007)
            v.tone(t, v.pick(225.0, 1690.0), g * 0.65, 0.004)
        v.band(0.126, 61, 450, 1.32, 0.16, 0.02)
        v.band(0.28, 130, 1740, 1.95, 0.35, 0.32)
        v.thud(0.79, 64.0, 0.84)
        v.thud(0.856, 93.0, 0.37)
        for j in range(89):
            u = v.pick()
            t = 0.75 + 0.93 * u * u
            v.band(t, 690, 5640, 0.27 * (1.0 - 0.78 * u), 0.028, 0.005)
            if j % 6 == 0:
                v.tone(t, v.pick(223, 866), 0.13 * (1.0 - u), 0.01)
    x = v.x * (0.103 / np.sqrt(np.mean(v.x**2)))
    out = np.zeros(len(x))
    dc = echo = 0.0
    for i, dry in enumerate(x):
        delayed = (0.23 * out[i - 487] if i >= 487 else 0.0) + (
            0.13 * out[i - 1219] if i >= 1219 else 0.0
        )
        echo += 0.42 * (delayed - echo)
        dc += 0.0052 * (dry + echo - dc)
        y = (dry + echo - dc) * min(1.0, i / 26.0, (len(x) - 1 - i) / 940.0)
        out[i] = int(32767.0 * y / math.sqrt(1.0 + 2.56 * y * y)) / 32768.0
    return out


def audit_log(path):
    """Check live contact ticks independently of the silent setup collision."""
    log = path.read_text(encoding="utf-8", errors="replace")
    require("N219 TRAILER COMPLETE 2700 frames 32 shots" in log, "Incomplete trailer log")
    require("NonRealtime" in log, "Log does not show the offline UE mixer")
    if "issuesurvey frames" in log:  # v1.0.1 and later carry this specific main-story reading.
        wind = re.findall(
            r"N219 TRAILER (recorded|newspaper) wind station=5 minute=(\d+) dir=(\d+) speed10=(\d+)",
            log,
        )
        require(
            len(wind) == 2
            and wind[0][0] == "recorded"
            and wind[1][0] == "newspaper"
            and wind[0][1:] == wind[1][1:]
            and int(wind[0][2]) in range(8)
            and 1 <= int(wind[0][3]) <= 120,
            f"Field and printed wind differ: {wind}",
        )
        print(f"Stadium survey and paper agree: {wind[0][1:]}")
    impacts, cut = {}, None
    for line in log.splitlines():
        entry = re.search(r"\[\s*(\d+)\]LogTemp: Display: N219 (.*)", line)
        if not entry:
            continue
        tick, message = int(entry[1]), entry[2]
        slate = re.match(r"TRAILER cut \d+ (\w+) frames (\d+)-(\d+)", message)
        if slate:
            cut = (tick, int(slate[2]), int(slate[3]))
        hit = re.match(r"DAMAGE \d+ kind=\d+ obstacle=(\d+)", message)
        if cut and hit:
            start_tick, first, last = cut
            frame = first + (tick - start_tick) % 1000
            # Setup impacts happen just before the next cut's log line.
            if frame <= last:
                impacts[int(hit[1])] = frame
    require(
        impacts.get(6833) == 2025 and impacts.get(1050) == 2092,
        f"Unexpected in-game damage frames: {impacts}",
    )
    print(f"Log: {path.name}, confirmed tree 2025 and glass 2092")


def references(folder, early):
    # TrailerFilm local numbers are zero-based. The gate validates the fare
    # for .39 s including the first tick. Still 713 is saved after shutter 712.
    for frame, key, asset, pitch in (
        (305, "fare", "message", 1.32),
        (316, "gate", "latch", 1.39),
        (712, "shutter", "shutter", 1.0),
        (1598, "dribble", "bounce", 1.04),
        (1678 - int(early), "swish", "swish", 1.0),
        (1691 - int(early), "rebound", "bounce", 0.96),
    ):
        hz, raw = read_pcm(folder / (asset + ".wav"))
        clip = resample_poly(mono(raw), RATE, round(hz * pitch))
        yield frame * FRAME, key, clip[: RATE // 4]
    # Real match timings from fixed 30 Hz input and physics in TrailerSports.
    for frame, key in ((1451, "start"), (1537, "kick"), (1552, "net")):
        yield frame * FRAME, key, resample_poly(field_clip(key), RATE, BANK)
    tree = resample_poly(impact_clip(False), RATE, BANK)
    glass = resample_poly(impact_clip(True), RATE, BANK)
    yield 2025 * FRAME, "timber", tree[: round(0.42 * RATE)]
    # The second timber mode begins 790 ms after impact within frame 2048.
    offset = round(0.790 * RATE)
    yield 2025 * FRAME + offset, "crown", tree[offset : offset + round(0.17 * RATE)]
    yield 2092 * FRAME, "glass", glass[: round(0.42 * RATE)]


def match(mix, expected, cue):
    # Search a wider region than the allowed error, so a shifted but otherwise
    # identical signal is reported as a timing failure with the measured offset.
    radius = round(0.18 * RATE)
    region = mix[expected - radius : expected + radius + len(cue)]
    scores = correlate(region, cue, mode="valid", method="fft")
    peak = int(np.argmax(scores))
    part = region[peak : peak + len(cue)]
    rms = math.sqrt(float(np.sum(part**2) * np.sum(cue**2)))
    return peak - radius, float(scores[peak]) / max(rms, 1.0e-16)


def verify(mix, cues):
    failures = []
    shifts, similarity = [], []
    print("Frame     Cue       Offset (samples)   Delay (ms)   Similarity")
    for expected, key, cue in sorted(cues, key=lambda row: row[0]):
        shift, score = match(mix, expected, cue)
        ms = 1000.0 * shift / RATE
        passed = abs(ms) <= LIMIT and score >= MIN_R
        mark = "" if passed else "  FAIL"
        print(
            f"{expected / FRAME:6.1f}    {key:9}     {shift:+7}       {ms:+8.3f}      {score:.3f}{mark}"
        )
        if not passed:
            failures.append(key)
        shifts.append(abs(shift))
        similarity.append(score)
    require(len(shifts) == 12, "Expected 12 independent timing checks")
    require(
        not failures,
        f"Expected |delay| <= {LIMIT:g} ms and similarity >= {MIN_R:g} for: " + ", ".join(failures),
    )
    print(
        f"PASS 12/12. Largest absolute delay {max(shifts) / FRAME:.3f} frame. "
        f"Minimum similarity {min(similarity):.3f}."
    )


def check(work, log=None, early=False):
    work = Path(work)
    if log is None:
        candidate = work.parent / "ue-logs" / (work.name + ".log")
        log = candidate if candidate.is_file() else None
    if log is not None:
        audit_log(Path(log))
    rate, raw = read_pcm(work / "mix.wav")
    require(rate == RATE and len(raw) == SECONDS * RATE, "Expected a 90 s, 48 kHz mix.wav")
    peak = max(-float(raw.min()), float(raw.max())) / 32768.0
    require(0.0 < peak < 0.995, f"Silent or clipped recording (peak {peak:.4f})")
    print(f"Audio: {len(raw)} samples per channel at {rate} Hz. Peak {20 * math.log10(peak):.2f} dBFS.")
    verify(mono(raw), references(sounds(), early))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("work", type=Path, help="Directory containing the original UE mix.wav")
    parser.add_argument("--log", type=Path, help="UE log instead of adjacent ue-logs/NAME.log")
    parser.add_argument("--early-hoops", action="store_true", help="Earlier two-point edit only")
    args = parser.parse_args()
    try:
        check(args.work, args.log, args.early_hoops)
    except (ValueError, OSError, EOFError) as error:
        parser.exit(1, f"FAIL: {error}\n")
