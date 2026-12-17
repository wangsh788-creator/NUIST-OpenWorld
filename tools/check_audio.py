"""Compare UE5.9 offline mixer samples with the actual 30 Hz gameplay events."""

import argparse
from pathlib import Path
import re
import numpy as np
from scipy.io import wavfile
from scipy.signal import correlate, resample_poly

root = Path(__file__).resolve().parents[1]


def read(path):
    hz, pcm = wavfile.read(path)
    pcm = pcm.astype(np.float64) / 32768.0
    return hz, pcm.mean(axis=1) if pcm.ndim > 1 else pcm


def check(tag):
    path = root / ".work" / ("audio-" + tag) / "mix.wav"
    rate, mix = read(path)
    log = (root / ".work/ue-logs" / ("audio-" + tag + ".log")).read_text(
        encoding="utf-8", errors="replace"
    )
    assert "AUDIO PROBE DONE" in log and "'NonRealtime'" in log
    assert rate == 48000 and abs(len(mix) / rate - 848 / 30) < 0.016
    events = re.findall(r"AUDIO SYNC (\d+) (\w+)(?: pitch ([.0-9]+))?", log)
    assert {"shutter", "next", "arrive", "door", "close", "swish", "bounce"}.issubset(
        {x[1] for x in events}
    )
    assert sum(name in ("step", "step_alt", "grass") for _, name, _ in events) >= 7
    delays = []

    def match(frame, name, pitch="1", index=0.0, length=0.36):
        if name.startswith("break_"):
            sr = 24000
            clip = (
                np.fromfile(path.with_name(name[6:] + ".pcm"), dtype="<i2").astype(np.float64) / 32768.0
            )
        else:
            sr, clip = read(root / "Play/sound" / (name + ".wav"))
        pitch = float(pitch or 1.0)
        clip = resample_poly(clip, rate, round(sr * pitch))
        i = round(index * rate)
        cue = clip[i : i + round(length * rate)]
        expected = round((frame - 1) * rate / 30) + i
        window = round(0.095 * rate)
        segment = mix[expected - window : expected + window + len(cue)]
        values = correlate(segment, cue, mode="valid", method="fft")
        k = int(np.argmax(values))
        observed = segment[k : k + len(cue)]
        similarity = values[k] / np.sqrt((observed @ observed) * (cue @ cue) + 1.0e-16)
        delay = 1000.0 * (k - window) / rate
        print(f"{frame:4}  {name:9} {delay:+6.2f} ms  similarity {similarity:.3f}")
        assert similarity > 0.10, (name, similarity)
        assert -0.5 <= delay <= 16.0, (name, delay)
        delays.append(delay)

    for frame, name, pitch in events:
        match(
            int(frame),
            name,
            pitch,
            length=0.74 if name in ("next", "arrive", "close", "door") else 0.27,
        )
    # The first announcement is paused for exactly 30 game frames. Verify a
    # later segment at the resumed offset, long before the replacement cue.
    match(36 + 30, "next", index=1.56, length=0.68)
    impacts = re.findall(r"AUDIO SHATTER (\d+) (\w+)", log)
    assert [kind for _, kind in impacts] == ["timber", "glass", "masonry", "metal"], impacts
    for frame, kind in impacts:
        match(int(frame), "break_" + kind, length=0.46)
    # Crown-to-ground contact has a second sound at 0.8 s. Compare the
    # visual frame with the waveform measured after passing through UE.
    land = re.findall(r"AUDIO LAND (\d+)", log)
    assert land and int(land[0]) == int(impacts[0][0]) + 24, land
    match(int(impacts[0][0]), "break_timber", index=0.80, length=0.17)
    print(
        f"{len(delays)} mixer matches. Range {min(delays):.2f}..{max(delays):.2f} ms. Peak {max(abs(mix)):.3f}."
    )
    assert max(abs(mix)) < 0.995


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("tag")
    check(parser.parse_args().tag)
