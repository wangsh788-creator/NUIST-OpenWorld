"""Raster lettering with a thin moving leader to the architectural feature."""

import os
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
from timeline import ease, names, smooth

IVORY = (255, 252, 241)
GOLD = (255, 221, 148)
BACKGROUND = (9, 24, 42)
# Positions are 1920 x 1080 source coordinates for the start, midpoint and end of a camera move.
# The photographed edge, never the lettering itself, carries the motion.
TRACKS = [
    ((636, 817), (574, 847), (471, 892)),
    ((652, 704), (650, 720), (639, 760)),
    ((605, 667), (624, 701), (635, 748)),
    ((638, 730), (644, 759), (643, 804)),
]
SCALE = 3


@lru_cache(None)
def font(face, size):
    return ImageFont.truetype(str(Path(os.environ["WINDIR"]) / "Fonts" / face), size)


def words(d, x, y, message, face, size, gap, color):
    f = font(face, size * SCALE)
    for c in message:
        d.text((round(x * SCALE), round(y * SCALE)), c, font=f, anchor="lm", fill=color)
        x += f.getlength(c) / SCALE + gap
    return x


def finish(layer, width, height, shade=4):
    layer = layer.resize((width, height), Image.Resampling.LANCZOS)
    m = layer.getchannel("A")
    sh = Image.new("RGBA", layer.size, BACKGROUND)
    sh.putalpha(m.filter(ImageFilter.GaussianBlur(shade)).point(lambda a: a * 0.86))
    return Image.alpha_composite(sh, layer)


@lru_cache(None)
def mark(k):
    w, h = 336, 106
    plate = Image.new("RGBA", (w * SCALE, h * SCALE))
    d = ImageDraw.Draw(plate)
    words(d, 12, 56, f"{k + 1:02d}", "GARAIT.TTF", 42, 0, GOLD)
    d.line((71 * SCALE, 34 * SCALE, 71 * SCALE, 72 * SCALE), (*GOLD, 182), width=4)
    words(d, 94, 53, names[k], "STZHONGS.TTF", 59, 12, IVORY)
    return finish(plate, w, h)


@lru_cache(None)
def signature():
    w, h = 946, 208
    plate = Image.new("RGBA", (w * SCALE, h * SCALE))
    d = ImageDraw.Draw(plate)
    x = words(d, 13, 103, "宁六路", "STZHONGS.TTF", 134, 8, IVORY)
    x = words(d, x + 4, 102, "219", "GARA.TTF", 186, 1, GOLD)
    words(d, x + 14, 103, "号", "STZHONGS.TTF", 134, 0, IVORY)
    return finish(plate, w, h, 6)


@lru_cache(None)
def school():
    w, h = 660, 78
    plate = Image.new("RGBA", (w * SCALE, h * SCALE))
    words(ImageDraw.Draw(plate), 14, 37, "南京信息工程大学", "msyh.ttc", 33, 12, IVORY)
    return finish(plate, w, h)


@lru_cache(None)
def credits():
    layer = Image.new("RGBA", (725, 46))
    d = ImageDraw.Draw(layer)
    d.text(
        (4, 22),
        "© OpenStreetMap contributors    ·    openstreetmap.org/copyright",
        anchor="lm",
        fill=(224, 227, 232, 226),
        font=font("segoeui.ttf", 19),
    )
    return layer


def paste(im, plate, x, y, alpha):
    if alpha <= 0.002:
        return
    mask = plate.getchannel("A")
    if alpha < 0.998:
        mask = mask.point(lambda a: a * alpha)
    im.paste(plate, (round(x), round(y)), mask)


@lru_cache(None)
def wash(end):
    w, h = (1400, 1080) if end else (930, 572)
    x = np.arange(w)[None, :]
    y = np.arange(h)[:, None]
    if end:
        alpha = 114 * (1 - smooth(x / w)) * (np.ones((h, 1)))
    else:
        alpha = 188 * (1 - smooth(x / w)) * smooth((y - 23) / 426)
    a = Image.new("RGBA", (w, h), BACKGROUND)
    a.putalpha(Image.fromarray(alpha.astype(np.uint8)))
    return a


def anchor(s, source_no):
    a, b, c = np.asarray(TRACKS[s], dtype=float)
    q = 2 * ease(source_no / 104) - 1.0
    return b + q * (c - a) * 0.5 + q * q * ((a + c) * 0.5 - b)


def leader(im, start, endpoint, reveal, opacity):
    x0, y0 = start
    x, y = endpoint
    x = max(x, x0 + 48)
    elbow = max(x0 + 38, x - min(y0 - y, (x - x0) * 0.73))
    a, b, c = np.array([x0, y0]), np.array([elbow, y0]), np.array([x, y])
    first = np.linalg.norm(b - a)
    second = np.linalg.norm(c - b)
    dist = (first + second) * reveal
    pts = [a]
    if dist <= first:
        pts.append(a + dist * (b - a) / first)
    else:
        pts.extend([b, b + ((dist - first) / max(1, second)) * (c - b)])
    l = int(x0 - 12)
    top = int(min(y, y0) - 14)
    w = int(x - l + 16)
    h = int(max(y0, y) - top + 15)
    if w <= 0 or h <= 0:
        return
    layer = Image.new("RGBA", (w * SCALE, h * SCALE))
    d = ImageDraw.Draw(layer)
    coords = [(round((dx - l) * SCALE), round((dy - top) * SCALE)) for dx, dy in pts]
    d.line(coords, (*IVORY, 225), width=5, joint="curve")
    px, py = coords[-1]
    r = round(SCALE * (2 + 3.2 * smooth((reveal - 0.7) / 0.3)))
    d.ellipse((px - r, py - r, px + r, py + r), fill=GOLD)
    if reveal > 0.9:
        r = round(SCALE * 10)
        d.ellipse((px - r, py - r, px + r, py + r), outline=(*IVORY, 160), width=3)
    paste(im, finish(layer, w, h, 2), l, top, opacity)


def title(im, local):
    a = smooth((local - 1) / 17)
    rise = 15 * (1 - a)
    paste(im, wash(True), 0, 0, a)
    paste(im, signature(), 126, 344 + rise, a)
    a2 = smooth((local - 8) / 17)
    if a2 > 0:
        line = Image.new("RGBA", (276, 8))
        d = ImageDraw.Draw(line)
        w = round(242 * a2)
        d.line((3, 4, w + 3, 4), fill=GOLD, width=2)
        d.ellipse((w, 1, w + 6, 7), fill=GOLD)
        paste(im, line, 149, 591, a2)
        paste(im, school(), 418 - 10 * (1 - a2), 560, a2)
    paste(im, credits(), 147, 979, 0.84 * smooth((local - 15) / 13))
    return im


def title_frame(im, shot, local, source):
    if shot == 12:
        return title(im, local)
    if shot % 3 != 0:
        return im
    k = shot // 3
    entered = smooth((local - 2) / 13)
    exited = smooth((89 - local) / 11)
    a = entered * exited
    if a < 0.001:
        return im
    paste(im, wash(False), 0, 508, a)
    x0, y0 = 98, 918
    dy = 9 * (1 - entered)
    paste(im, mark(k), x0, y0 - 53 + dy, a)
    point = anchor(k, source)
    trace = smooth((local - 7) / 18) * smooth((88 - local) / 12)
    if trace > 0.002:
        leader(im, (x0 + 313, y0), point, trace, a)
    return im
