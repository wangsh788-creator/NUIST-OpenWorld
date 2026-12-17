"""Four buildings. The input is thirteen 105-frame in-engine camera passes."""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = ROOT / ".work/window-light"
sys.path[:0] = [str(ROOT / ".work/py"), str(ROOT / "tools"), str(ROOT / "Music/Cloudbreak/src")]

import imageio_ffmpeg
import numpy as np
from PIL import Image

FF = imageio_ffmpeg.get_ffmpeg_exe()
FRAMES = ROOT / ".work/trailer-arch11A"
names = ["图书馆", "尚贤楼", "明德楼", "体育馆"]


def frame_path(s, n, root=FRAMES):
    return root / f"frame_{s * 105 + n:05d}.png"


def read(s, n, root=FRAMES):
    with Image.open(frame_path(s, n, root)) as im:
        if im.size != (1920, 1080):
            raise ValueError(f"Bad source size {im.size}")
        return im.convert("RGB")


def smooth(x):
    t = np.clip(x, 0, 1)
    return t * t * (3 - 2 * t)


def ease(x):
    return 0.54 * x + 0.46 * smooth(x)
