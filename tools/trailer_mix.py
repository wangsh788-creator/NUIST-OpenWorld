"""Ningliu 219. Mix a full 90-second 48 kHz game take, original score and S8 PA.
The original recording is the sync master. All gains, fades, reflections and
limiting maintain sample positions. FFmpeg is used only as a loudness meter.
"""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import numpy as np
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from scipy.signal import butter, resample_poly, sosfilt, sosfiltfilt
import soundfile as sf

SR, LEN = 48000, 90 * 48000
TARGET = -15.8
ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Play/sound/next.wav").exists())


def audio(path):
    data, rate = sf.read(path, always_2d=True, dtype="float32")
    if rate != SR:
        data = resample_poly(data, SR, rate, axis=0)
    if not np.isfinite(data).all() or np.max(np.abs(data)) > 1.001:
        raise ValueError("Invalid audio in " + str(path))
    return data


def lift_events(track):
    # Fit the game's own dry signal to the original recording at its measured
    # onset. Favour quiet impacts over the ambient track, with no added latency.
    sys.path.insert(0, str(ROOT / "tools"))
    import check_trailer as native

    gains = {"fare": 3.2, "gate": 2.2, "start": 10.6, "kick": 8.4, "net": 4.0, "dribble": 8.8}
    centre = track.mean(axis=1)
    out = track.copy()
    for expected, name, clip in native.references(native.sounds(), False):
        if name not in gains:
            continue
        lag, r = native.match(centre, expected, clip)
        if r < native.MIN_R or abs(lag) * 1000 > native.LIMIT * SR:
            raise ValueError("Unexpected game audio for " + name)
        i = expected + lag
        j = i + len(clip)
        scale = np.dot(centre[i:j], clip) / np.dot(clip, clip)
        fade = np.cos(np.linspace(0.0, np.pi / 2.0, 480)) ** 2
        addition = clip * scale * (amp(gains[name]) - 1.0)
        addition[-len(fade) :] *= fade
        out[i:j] += addition[:, None]
    return out


def amp(db):
    return 10.0 ** (db / 20.0)


def loudness(data, ff):
    run = subprocess.run(
        [
            ff,
            "-hide_banner",
            "-nostats",
            "-f",
            "f32le",
            "-ar",
            str(SR),
            "-ac",
            "2",
            "-i",
            "pipe:0",
            "-af",
            "loudnorm=print_format=json",
            "-f",
            "null",
            "-",
        ],
        input=data.astype("<f4").tobytes(),
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        check=True,
    )
    report = run.stderr.decode("utf-8", "replace")
    record, _ = json.JSONDecoder().raw_decode(report[report.rfind("{") :])
    return {k: float(record["input_" + k]) for k in ("i", "tp", "lra")}


def envelope(points):
    # Cosine ramps. Each contiguous pair shares its end point with the next.
    a = np.full(LEN, points[-1][1], np.float32)
    a[: round(points[0][0] * SR)] = points[0][1]
    for (t0, v0), (t1, v1) in zip(points, points[1:]):
        i, j = round(t0 * SR), round(t1 * SR)
        if i >= j or j > LEN:
            raise ValueError("Invalid fade")
        t = np.linspace(0, np.pi, j - i, endpoint=False, dtype=np.float32)
        a[i:j] = v0 + (0.5 - 0.5 * np.cos(t)) * (v1 - v0)
    return a


def s8():
    # Use the PA that is shipped with the station. The ding leads the train cut.
    dry = audio(ROOT / "Play/sound/next.wav").mean(axis=1)
    dry = sosfiltfilt(butter(2, [150, 6700], btype="bandpass", fs=SR, output="sos"), dry)
    dry *= amp(-6.0)
    field = np.zeros((LEN, 2), np.float32)
    at = round(3.54 * SR)
    for delay, left, right in (
        (0, 1, 1),
        (0.022, 0.10, 0.063),
        (0.049, 0.052, 0.095),
        (0.083, -0.044, -0.074),
        (0.131, 0.029, 0.038),
        (0.202, 0.03, 0.012),
    ):
        a = at + round(delay * SR)
        field[a : a + len(dry)] += dry[:, None] * np.array([[left, right]])
    return field


def soundbed(recording, music):
    if recording.shape != (LEN, 2) or music.shape != (LEN, 2):
        raise ValueError("Expected exactly 90 seconds of stereo sound")
    # Original game event positions, measured in the same fixed 30 Hz recording.
    events = (
        (305, 0.48, 3.5),
        (712, 0.43, 3.7),
        (1451, 0.3, 2.5),
        (1537, 0.70, 3.1),
        (1598, 0.21, 2.8),
        (1678, 0.68, 3.6),
        (2025, 1.14, 4.7),
        (2092, 0.89, 4.2),
    )
    level = envelope(
        [
            (0.0, 1.0),
            (1.2, 2.6),
            (3.15, 2.6),
            (3.62, -4.8),
            (9.55, -4.8),
            (10.0, 2.3),
            (14.0, 3.2),
            (39.0, 3.2),
            (42.0, 4.1),
            (47.7, 2.4),
            (57.0, 2.1),
            (65.0, 2.1),
            (71.9, 1.9),
            (73.0, 3.5),
            (74.8, 3.5),
            (75.15, 1.9),
            (76.75, 1.9),
            (77.4, 3.6),
            (90.0, 3.6),
        ]
    )
    live = envelope(
        [
            (0, 8.5),
            (2.85, 8.5),
            (3.7, 6.0),
            (9.45, 6.0),
            (10.0, 10.7),
            (12.0, 8.0),
            (19.0, 7.3),
            (23.0, 9.4),
            (24.0, 9.4),
            (25.0, 8.1),
            (47.0, 8.1),
            (48.0, 9.5),
            (57.0, 9.5),
            (58.0, 8.0),
            (66.0, 8.0),
            (67.35, 6.0),
            (71.7, 6.0),
            (72.5, 9.7),
            (76.9, 9.7),
            (78.0, 7.0),
            (87.0, 6.0),
            (89.4, -75.0),
        ]
    )
    for frame, span, dip in events:
        when = frame / 30
        mask = envelope(
            [(when - 0.16, 0.0), (when - 0.012, 1.0), (when + span, 1.0), (when + span + 0.28, 0.0)]
        )
        level -= mask * dip
    env = amp(live)[:, None]
    # No time stretching or pitch correction. Only the train announcement is overdubbed.
    return lift_events(recording) * env + music * amp(level)[:, None] + s8()


def limit(data):
    # Stereo linked lookahead. Use a symmetric maximum to preserve transient time.
    peak = np.max(np.abs(data), axis=1)
    local = maximum_filter1d(peak, 2001)
    need = np.minimum(1.0, amp(-2.25) / np.maximum(local, 1.0e-6))
    attack = uniform_filter1d(uniform_filter1d(need, 649), 521)
    lag = sosfilt(butter(1, 5.0, fs=SR, output="sos"), 1 - attack)
    return data * np.minimum(attack, 1 - lag)[:, None]


def mix(recording, score, ff, path):
    base = soundbed(audio(recording), audio(score))
    measured = loudness(base, ff)
    print("Unmastered", measured)
    out = limit(base * amp(TARGET - measured["i"]))
    final = loudness(out, ff)
    print("Master", final)
    if not (abs(final["i"] - TARGET) < 0.7 and final["tp"] < -1.4):
        raise ValueError("Inspect loudness or true peak")
    if len(out) != LEN or not np.isfinite(out).all():
        raise ValueError("Check length and samples")
    sf.write(path, out, SR, "PCM_24", format="WAV")
    return final


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("recording", type=Path)
    ap.add_argument("score", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--ffmpeg", default=shutil.which("ffmpeg"))
    opt = ap.parse_args()
    if not opt.ffmpeg or opt.output.exists():
        ap.error("Use an available FFmpeg executable and a new output WAV")
    mix(opt.recording, opt.score, opt.ffmpeg, opt.output)
