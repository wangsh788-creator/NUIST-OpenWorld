"""Decode the full 39-second picture and compare the AAC stream to its mix master."""

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parents[2] / x) for x in (".work/py", "tools")]

import check_trailer as native
import numpy as np
import trailer_mix as mx
from PIL import Image, ImageDraw
from timeline import FF, HERE


def check(movie, master, out):
    out.mkdir(exist_ok=True, parents=True)
    source = [FF, "-hide_banner", "-nostats", "-nostdin", "-xerror", "-i", str(movie)]
    p = subprocess.run(
        [
            *source,
            "-map",
            "0:v:0",
            "-vf",
            "scale=320:180:flags=area",
            "-pix_fmt",
            "rgb24",
            "-f",
            "rawvideo",
            "pipe:1",
            "-map",
            "0:a:0",
            "-af",
            "loudnorm=print_format=json",
            "-f",
            "null",
            "-",
        ],
        capture_output=True,
        check=True,
    )
    log = p.stderr.decode("utf8", "replace")
    meta = log.split("Stream mapping:")[0]
    for trait in ("1920x1080", "30 fps", "00:00:39.00", "h264", "aac", "48000 Hz, stereo"):
        if trait not in meta:
            raise ValueError(f"Unexpected stream format: {trait}")
    read, _ = json.JSONDecoder().raw_decode(log[log.rfind("{") :])
    levels = {k: float(read["input_" + k]) for k in ("i", "tp", "lra")}
    if abs(levels["i"] + 16) > 0.6 or levels["tp"] > -1:
        raise ValueError(f"Inspect audio levels: {levels}")
    video = np.frombuffer(p.stdout, "uint8").reshape((-1, 180, 320, 3))
    if len(video) != 1170:
        raise ValueError("Expected 1170 frames")
    checkframes = Image.new("RGB", (1616, 603), "#1d2f3d")
    draw = ImageDraw.Draw(checkframes)
    progress = []
    for i in range(13):
        frames = video[i * 90 : i * 90 + 90]
        delta = np.abs(np.diff(frames.astype("int16"), axis=0)).mean(axis=(1, 2, 3))
        if delta.min() <= 0 or delta.mean() < 0.10:
            raise ValueError(f"Check motion on shot {i + 1}")
        progress.append(round(float(delta.mean()), 4))
        x, y = (i % 5) * 324, (i // 5) * 201
        checkframes.paste(Image.fromarray(frames[45]), (x, y))
        draw.text((x + 6, y + 180), f"{i + 1:02d}  {i * 3:02d}.0s", fill="white")
    checkframes.save(out / "verified.jpg", quality=95)
    raw = subprocess.run(
        [*source, "-vn", "-t", "39", "-ac", "2", "-ar", "48000", "-f", "f32le", "pipe:1"],
        capture_output=True,
        check=True,
    )
    x = np.frombuffer(raw.stdout, dtype="<f4").reshape((-1, 2)).mean(axis=1)
    ref = mx.audio(master).mean(axis=1)
    if len(x) != 39 * 48000 or x.shape != ref.shape:
        raise ValueError("Audio length mismatch")
    sync = []
    for i in range(13):
        j = (3 * i + 1) * 48000
        offset, score = native.match(x, j, ref[j : j + 24000])
        if abs(offset) > 2 or score < 0.98:
            raise ValueError(f"Audio mismatch in shot {i + 1}")
        sync.append({"shot": i + 1, "delay_samples": offset, "correlation": round(score, 5)})
    with movie.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    info = {
        "sha256": digest,
        "frames": len(video),
        "samples_per_channel": len(x),
        "levels": levels,
        "mean_frame_delta": progress,
        "sync": sync,
    }
    (out / "verified.json").write_text(json.dumps(info, indent=2), encoding="utf8")
    print("PASS", digest, levels, "maximum delay samples", max(abs(s["delay_samples"]) for s in sync))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--movie", type=Path, default=HERE / "WindowLight.mp4")
    ap.add_argument("--master", type=Path, default=HERE / "master.wav")
    ap.add_argument("--out", type=Path, default=HERE)
    args = ap.parse_args()
    check(args.movie, args.master, args.out)
