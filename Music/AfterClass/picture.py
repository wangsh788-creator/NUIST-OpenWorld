"""Render the Chinese titles over native frames and feed RGB directly to FFmpeg."""

import os
import subprocess as sp
import time
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 1920, 1080
ivory = "#fff9e9"
gold = "#ffd077"
sea = "#111f38"


@lru_cache(None)
def ft(name, size):
    return ImageFont.truetype(str(Path(os.environ["WINDIR"]) / "Fonts" / name), size)


def label(d, xy, msg, n, color=ivory, f="msyhbd.ttc", space=0):
    x, y = xy
    face = ft(f, n)
    for c in msg:
        d.text((round(x), y), c, font=face, fill=color, anchor="lm")
        x += face.getlength(c) + space
    return round(x)


def grade(size=(1200, 470), strength=158, fade=True):
    w, h = size
    x = np.linspace(0.0, 1, w)[None, :]
    y = np.linspace(0.0, 1, h)[:, None]
    alpha = (
        strength
        * np.clip(1.15 - 1.35 * x, 0, 1) ** 0.9
        * (np.sin(np.pi * y / 2) ** 1.3 if fade else 1)
    )
    rgba = Image.new("RGBA", size, sea)
    rgba.putalpha(Image.fromarray(np.broadcast_to(alpha, (h, w)).astype(np.uint8)))
    return rgba


@lru_cache(None)
def card(k):
    im = Image.new("RGBA", (1180, 325))
    d = ImageDraw.Draw(im)
    if k == 4:
        label(d, (0, 35), "南京信息工程大学", 34, ivory, "msyh.ttc", 9)
        x = label(d, (0, 161), "宁六路", 134, ivory, "msyhbd.ttc", 2)
        x = label(d, (x + 10, 166), "219", 169, gold, "bahnschrift.ttf", -4)
        label(d, (x + 14, 161), "号", 134)
        d.line((5, 292, 72, 292), gold, 4)
        label(d, (94, 289), "校园漫游", 41, ivory, "msyhbd.ttc", 10)
        label(d, (340, 294), "NUIST   /   OPEN WORLD", 24, gold, "bahnschrift.ttf", 3)
    elif k == 0:
        d.rounded_rectangle((1, 116, 99, 173), 13, fill=gold)
        label(d, (24, 146), "S8", 40, sea, "bahnschrift.ttf")
        label(d, (121, 144), "下一站", 36, ivory, "msyhbd.ttc", 5)
        label(d, (0, 242), "信息工程大学", 82, ivory, "msyhbd.ttc", 3)
    else:
        sub, msg = [
            None,
            ("报到那天", "还记得第一次来吗？"),
            ("中苑", "下课了，球场见！"),
            ("回宿舍前", "等一下，拍张合照吧。"),
        ][k]
        d.line((1, 140, 47, 140), gold, 5)
        label(d, (65, 138), sub, 33, gold, "msyhbd.ttc", 5)
        label(d, (0, 235), msg, 89, ivory, "STXINGKA.TTF", 2)
    a = im.getchannel("A")
    bg = Image.new("RGBA", im.size, "#07162e")
    bg.putalpha(a.filter(ImageFilter.GaussianBlur(6)).point(lambda v: v * 0.85))
    return Image.alpha_composite(bg, im)


@lru_cache(None)
def credits():
    im = Image.new("RGBA", (1100, 58))
    d = ImageDraw.Draw(im)
    d.text(
        (0, 25),
        "© OpenStreetMap contributors   ·   openstreetmap.org/copyright",
        fill="#dbdfed",
        font=ft("segoeui.ttf", 22),
        anchor="lm",
    )
    return im


def apply(im, layer, px, py, opacity):
    if opacity <= 0:
        return
    a = layer.getchannel("A")
    if opacity < 0.998:
        a = a.point(lambda v: v * opacity)
    im.paste(layer, (px, py), a)


def smooth(u):
    u = max(0, min(1, u))
    return u * u * (3 - 2 * u)


shade = grade((1320, 555), 198)
endshade = grade((1460, 1080), 128, False)


def compositor(im, i):
    for k, (a, z) in enumerate([(5, 116), (184, 288), (510, 600), (1019, 1112), (1200, 1320)]):
        if not a <= i < z:
            continue
        ease = smooth((i - a) / 12)
        opacity = ease * (smooth((z - i) / 9) if k != 4 else 1)
        if k == 4:
            apply(im, endshade, 0, 0, opacity)
            apply(im, card(k), 119, 340 + round(32 * (1 - ease)), opacity)
            apply(im, credits(), 122, 970, smooth((i - 1211) / 10))
        else:
            apply(im, shade, 0, H - shade.height, opacity)
            apply(im, card(k), 112, 673 + round(24 * (1 - ease)), opacity)
    if 1189 <= i < 1199:
        im = Image.blend(
            im, Image.new("RGB", im.size, "#fff7e4"), 0.46 * (1 - (i - 1189) / 10) ** 3
        )
    return im


def getframe(item):
    i, p = item
    with Image.open(p) as raw:
        if raw.size != (W, H):
            raise ValueError(f"Bad frame size: {p}")
        im = raw.convert("RGB")
    return compositor(im, i)


def render(dest, FF, items, outfile):
    start = time.time()

    cmd = [
        str(FF),
        "-v",
        "error",
        "-n",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-s",
        "1920x1080",
        "-r",
        "30",
        "-i",
        "pipe:0",
        "-i",
        str(dest / "master.wav"),
        "-filter_threads",
        "3",
        "-vf",
        "scale=1920:1080:in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,eq=saturation=1.065:contrast=1.018:brightness=0.006,fade=in:start_frame=0:nb_frames=6,fade=out:start_frame=1300:nb_frames=19",
        "-c:v",
        "libx264",
        "-preset",
        "veryfast",
        "-threads",
        "10",
        "-profile:v",
        "high",
        "-level:v",
        "4.1",
        "-pix_fmt",
        "yuv420p",
        "-color_range",
        "tv",
        "-colorspace",
        "bt709",
        "-color_primaries",
        "bt709",
        "-color_trc",
        "bt709",
        "-crf",
        "16",
        "-maxrate",
        "31M",
        "-bufsize",
        "58M",
        "-g",
        "60",
        "-c:a",
        "aac",
        "-b:a",
        "256k",
        "-ar",
        "48000",
        "-movflags",
        "+faststart",
        "-metadata",
        "title=宁六路219号 · 校园漫游",
        "-metadata",
        "comment=原创配乐《下课以后》 · 游戏实机剪辑 · © OpenStreetMap contributors https://www.openstreetmap.org/copyright · https://github.com/wangsh788-creator/NUIST-OpenWorld",
        str(outfile),
    ]

    with sp.Popen(cmd, stdin=sp.PIPE) as proc:
        try:
            with ThreadPoolExecutor(6) as pool:
                for k in range(0, len(items), 30):
                    for frame in pool.map(getframe, items[k : k + 30]):
                        proc.stdin.write(frame.tobytes())
                    if k % 180 == 0:
                        print(f"Picture {k + 30}/{len(items)}", flush=True)
        finally:
            proc.stdin.close()
        if proc.wait() != 0:
            raise RuntimeError("Encoding failed")
    print(f"Encoded in {time.time() - start:.1f} seconds")
