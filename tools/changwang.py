"""Changwang Building, the covered court and Changwang Tower.

The survey photographs face west from the road and Oufang Garden. Retain
the OSM block and street layout, opening a notch only at the east court.
The two different roof levels, tower offset and glazed link are estimates
from these views and the overhead footprint, not construction dimensions.
The tower belongs to Water Tower Park (see the NUIST history museum, 1995).
No photos or captured pixels are embedded in either the mesh or the atlas.
"""

from itertools import pairwise
from math import atan2, ceil, cos, dist, pi, sin, tau
from pathlib import Path
from random import Random

import numpy as np
from shapely.geometry import Polygon

from facade_design import uv
from geometry import ROOT, norm, tint, xz
from street_detail import Face

SITE = "1114839561"
NAME = "长望楼"
X, Z = -2030.68, 202.80
YAW = atan2(-82.07, -14.18)
# +u runs to the north wing. +d looks out across the pond.
ENTRY, SPAN = 25.70, 19.10
LEFT, RIGHT = ENTRY - SPAN / 2, ENTRY + SPAN / 2
REAR, ARCADE = -18.90, -8.42
BASE, PITCH = 0.56, 3.74
UPPER = BASE + PITCH
HEIGHT = 19.89
STAIRS, RUN, HALF = 22, 0.245, 3.04
FRONT, BACK = -13.15, -15.94
TOWER, AXIS = 92.40, -61.0
# All atlas rectangles have four pixels of extruded colour on each side.
WALL, BAND, RIM = (4, 4, 1016, 504), (1028, 4, 504, 120), (1028, 132, 504, 120)
PLINTH, MARBLE = (1028, 260, 504, 248), (1540, 4, 504, 504)
PANES = [(4 + i * 256, 516, 248, 504) for i in range(8)]
INSCRIPTION, TABLET = (4, 1028, 1272, 888), (4, 1924, 1272, 120)
COLUMN, VENT = (1284, 1028, 376, 504), (1668, 1028, 376, 504)
DIRECTORY = [(1284 + i * 192, 1540, 184, 248) for i in range(4)]
TOWER_SIGN, SKY = (1284, 1796, 376, 248), (1668, 1796, 376, 248)
FONTS = Path("C:/Windows/Fonts")
ALLOY, STEEL = 0xA7A8A0, 0x4B5256


def brush():
    return next(font for font in ("simkai.ttf", "STKAITI.TTF", "msyhbd.ttc") if (FONTS / font).exists())


def paint():
    """Procedural lime render, weathered concrete, panes and site lettering."""
    from PIL import Image, ImageDraw, ImageFont
    from facade_textures import glass

    atlas = Image.new("RGB", (2048, 2048))
    rng = np.random.default_rng(1217352)

    def put(cell, artwork):
        x, y, w, h = cell
        assert artwork.size == (w, h)
        out = np.pad(np.asarray(artwork), ((4, 4), (4, 4), (0, 0)), mode="edge")
        atlas.paste(Image.fromarray(out), (x - 4, y - 4))

    def word(im, text, area, colour, font="msyhbd.ttc"):
        l, t, w, h = area
        face = ImageFont.truetype(str(FONTS / font), 94)
        mask = Image.new("L", (int(face.getlength(text)) + 48, 174))
        ImageDraw.Draw(mask).text((10, 0), text, 255, face)
        mask = mask.crop(mask.getbbox()).resize((w, h), Image.Resampling.LANCZOS)
        im.paste(colour, (l, t, l + w, t + h), mask)

    def stone(cell, colour, sx, sy, grime=1.0, stagger=False):
        w, h = cell[2:]
        y, x = np.indices((h, w))
        a = x + (sx // 2) * (y // sy % 2) * int(stagger)
        dx, dy = a % sx, y % sy
        grain = rng.normal(0.0, 3.6, (h, w))
        grain += rng.normal(0.0, 3.2, (h // sy + 1, w // sx + 2))[y // sy, a // sx]
        grain += rng.normal(0.0, 2.7, (h // 4 + 1, w // 4 + 1))[y // 4, x // 4]
        grain -= (46 + grime * 4) * ((dx == 0) | (dy == 0))
        grain += 16 * ((dx == 1) | (dy == 1))
        grain -= 21 * (rng.random((h, w)) < 0.023)
        spots = rng.random((max(2, h // 34), max(2, w // 6)))
        damp = np.array(Image.fromarray(spots.astype("f4")).resize((w, h), Image.Resampling.BICUBIC))
        grain -= grime * (damp**2 * 18 + 12) * (np.exp(-y / 55.0) + 0.7 * np.exp((y - h) / 27.0))
        if cell == MARBLE:
            a = 0.051 * x + 0.13 * y + 3.2 * np.sin(0.021 * x + 0.008 * y) + damp
            grain -= 17 * (np.abs(np.sin(a)) ** 24)
        return Image.fromarray(np.clip(np.array(colour) + grain[:, :, None], 0, 255).astype("uint8"))

    for spec in (
        (WALL, (236, 234, 234), 1016, 504, 0.47),
        (BAND, (152, 154, 166), 9, 40, 0.55),
        (RIM, (192, 190, 185), 504, 120, 2.17),
        (PLINTH, (165, 162, 154), 126, 62, 1.72, True),
        (MARBLE, (225, 221, 214), 252, 126, 0.32, True),
        (COLUMN, (209, 192, 162), 376, 84, 0.61),
        (SKY, (236, 227, 210), 376, 248, 1.62),
    ):
        put(spec[0], stone(*spec))

    for j, cell in enumerate(PANES):
        im = Image.new("RGB", cell[2:])
        glass(im, 0, 0, *im.size, 312 + j * 92, curtain=j in (1, 2, 4))
        a = np.asarray(im, dtype=float)
        if j in (0, 5, 6):
            a *= np.array((0.62, 0.91, 0.74))
        if j in (3, 7):
            a *= 0.62
        a += rng.normal(0.0, 1.7, (*a.shape[:2], 1))
        im = Image.fromarray(np.clip(a, 0, 255).astype("uint8"))
        pen = ImageDraw.Draw(im)
        if j in (3, 4, 7):
            for k in range(4, 248, 19):
                pen.rectangle((k, 0, k + 5, 504), fill="#373733")
                pen.line((k + 1, 0, k + 1, 504), "#948e80", 2)
            for k in range(20, 504, 96):
                pen.line((0, k, 248, k), "#868277", 4)
        put(cell, im)

    # The visible commemorative stone carries the opening of Han Yu's
    # Shi Shuo. Read columns from the right. Keep the period school name.
    im = stone(INSCRIPTION, (34, 36, 36), 212, 148, 0.42)
    pen = ImageDraw.Draw(im)
    for edge in (12, 20):
        pen.rectangle((edge, edge, 1271 - edge, 887 - edge), outline="#665943", width=2)
    ink, kai = "#d4b779", brush()
    passage = (
        "古之学者必有师师者以传道受业解惑也人非生而知之者孰能无惑"
        "惑而不从师其为惑也终不解矣生乎吾前其闻道也固先乎吾吾从而师之"
        "生乎吾后其闻道也亦先乎吾吾从而师之吾师道也夫庸知其年之先后生于吾乎"
        "是故无贵无贱无长无少道之所存师之所存也"
    )
    for j, ch in enumerate(passage):
        k = j + 3
        word(im, ch, (1028 - 93 * (k // 12), 51 + 67 * (k % 12), 58, 48), ink, kai)
    for x, y, text in (
        (1160, 45, "贺南京气象学院成立四十周年"),
        (128, 145, "甘肃省气象局敬贺"),
        (81, 464, "二〇〇〇年五月"),
    ):
        for j, ch in enumerate(text):
            word(im, ch, (x, y + 42 * j, 27, 38), "#b89e71", kai)
    put(INSCRIPTION, im)

    im = stone(TABLET, (172, 144, 98), 1272, 120, 0.23)
    word(im, "南京信息工程大学", (86, 16, 423, 85), "#201f1f", kai)
    word(im, "信息中心", (705, 17, 406, 85), "#1c1b19")
    put(TABLET, im)
    for j, text in enumerate(
        ("现代教育技术中心", "网络信息中心", "计算机基础实验教学中心", "高性能计算平台")
    ):
        im = stone(DIRECTORY[j], (196, 171, 129), 184, 248, 0.56)
        pen = ImageDraw.Draw(im)
        pen.rectangle((0, 86, 184, 188), fill="#132d4e")
        word(im, "南京信息工程大学", (24, 32, 139, 28), "#292826", kai)
        word(im, text, (8, 122, 168, 31), "#fff2d5")
        put(DIRECTORY[j], im)
    im = stone(TOWER_SIGN, (35, 39, 37), 376, 248, 0.43)
    word(im, "长望塔", (26, 63, 324, 111), "#dbb96f", kai)
    put(TOWER_SIGN, im)
    im = stone(VENT, (211, 211, 202), 376, 504, 0.9)
    pen = ImageDraw.Draw(im)
    for cy in (130, 374):
        for r in range(113, 0, -5):
            pen.ellipse((136 - r, cy - r, 136 + r, cy + r), "#32383a", "#8a8d8a", 1)
        for t in range(8):
            pen.line((136, cy, 136 + 110 * cos(t * pi / 4), cy + 110 * sin(t * pi / 4)), "#727676", 3)
        pen.ellipse((119, cy - 17, 153, cy + 17), "#5e676b")
    for y in range(114, 462, 9):
        pen.line((281, y, 355, y), "#626661", 4)
    pen.rectangle((282, 33, 356, 71), fill="#3274aa")
    put(VENT, im)
    return atlas


def plan(u, d):
    return xz(X, Z, YAW, u, d)


def local(x, z):
    return xz(0.0, 0.0, -YAW, x - X, z - Z)


def polygon(*corners):
    return Polygon([plan(*q) for q in corners])


def rect(l, r, a, b):
    return polygon((l, a), (r, a), (r, b), (l, b))


def outline(poly):
    return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]


def panel(f, l, r, d, lo, hi, cell, colour=0xFFFFFF):
    f.mesh("changwang").quad(
        f.p(l, d, lo), f.p(r, d, lo), f.p(r, d, hi), f.p(l, d, hi), colour, uv(cell)
    )


def repeat(f, l, r, d, lo, hi, cell, width, colour=0xFFFFFF):
    count = max(1, round((r - l) / width))
    for j in range(count):
        panel(f, l + (r - l) * j / count, l + (r - l) * (j + 1) / count, d, lo, hi, cell, colour)


def rod(f, a, b, radius=0.03, col=ALLOY, sides=6):
    f.mesh("metal").rod(f.p(*a), f.p(*b), radius, col, sides=sides, cap=False)


def railing(f, x1, x2, d, low, high, height=1.02):
    """Tubular guard with sloping handrail, midrails and close-spaced pickets."""
    n = max(1, ceil(abs(x1 - x2) / 1.11))
    for dh, r in ((0.17, 0.019), (height - 0.18, 0.018), (height, 0.042)):
        rod(f, (x1, d, low + dh), (x2, d, high + dh), r, 0xC0C3C4)
    for j in range(5 * n + 1):
        t = j / (5 * n)
        u, y = x1 + t * (x2 - x1), low + t * (high - low)
        major = j % 5 == 0
        rod(
            f,
            (u, d, y + (-0.085 if major else 0.16)),
            (u, d, y + height - (0 if major else 0.18)),
            0.028 if major else 0.013,
            0x929BA0,
            5 if major else 4,
        )


def sash(f, u, y, w, h, key, barred=False, depth=0.016, opening=False):
    """Folding frames, ventilator and sill cast real shadows on the lower bays."""
    l, r, top = u - w / 2, u + w / 2, y + h
    f.panel(u, depth, y - 0.05, w + 0.11, h + 0.10, 0x353736)
    if not barred and key % 5 == 0:
        f.panel(u, depth + 0.012, y, w, h, 0x45505A, "window", upper=0x98A7AD)
    else:
        k = (3, 4, 7)[key % 3] if barred else (1, 2, 2, 1)[key % 4]
        panel(f, l, r, depth + 0.012, y, top, PANES[k], tint(0xF0F3FF, 0.78 + 0.055 * (key % 5)))
    for x in (l - 0.036, r + 0.036):
        f.box(x, depth + 0.073, y - 0.06, 0.085, 0.16, h + 0.12, 0xE0DFDA)
    f.box(u, depth + 0.104, y - 0.079, w + 0.24, 0.29, 0.073, 0xA3A39F)
    if not barred:
        f.panel(u, depth + 0.021, y, 0.046, h, STEEL, "metal")
        f.panel(u, depth + 0.023, top - h * 0.248, w, 0.056, STEEL, "metal")
        if opening:
            f.quad(
                (l, depth + 0.258, top - h * 0.248),
                (r, depth + 0.258, top - h * 0.248),
                (r, depth + 0.042, top),
                (l, depth + 0.042, top),
                0x899BA2,
                "window",
            )
            f.box(u, depth + 0.258, top - h * 0.248, w, 0.054, 0.042, STEEL, "metal")
        return
    for dy in (0.13, h * 0.56, h - 0.08):
        f.box(u, depth + 0.13, y + dy, w + 0.05, 0.042, 0.033, STEEL, "metal")


def condenser(f, x, h, w=0.98, tall=False):
    height = w * (1.36 if tall else 0.72)
    f.box(x, 0.34, h, w, 0.44, height, 0xB4B3AF)
    cell = VENT if tall else (*VENT[:3], 249)
    panel(f, x - w / 2, x + w / 2, 0.568, h, h + height, cell)
    for side in (-1, 1):
        u = x + side * w * 0.36
        rod(f, (u, 0.0, h - 0.05), (u, 0.61, h - 0.05), 0.03, STEEL, 4)
        rod(f, (u, 0.0, h - 0.39), (u, 0.53, h - 0.05), 0.028, STEEL, 4)
    hose = [
        (x + w * 0.42, 0.36, h + 0.06),
        (x + w * 0.58, 0.28, h - 0.12),
        (x + w * 0.59, 0.15, h - 0.31),
        (x + w * 0.39, 0.01, h - 0.52),
    ]
    for a, b in pairwise(hose):
        rod(f, a, b, 0.039, 0x898984)


def belt(f, l, r, d, lo, hi, trim=False):
    repeat(f, l, r, d, lo, hi, WALL, 6.6)
    if trim:
        repeat(f, l, r, d + 0.011, hi - 0.39, hi - 0.015, BAND, 3.91)
        f.panel((l + r) / 2, d + 0.013, hi - 0.424, r - l, 0.029, 0x969293)


def elevation(f, width, storeys, seed, *, show=True, doors=False):
    """Use the same bays on the ends and the chamfered rear of the two wings."""
    repeat(f, 0.0, width, 0.016, 0.0, 1.19, PLINTH, 3.46)
    for j in range(storeys):
        y = BASE + j * PITCH
        belt(f, 0.0, width, 0.0, (y if j else 1.176), y + PITCH, j + 1 < storeys)
    if not show:
        return
    n = max(1, round(width / 3.49))
    pitch = width / n
    for k in range(n):
        x = (k + 0.5) * pitch
        for j in range(storeys):
            key = 31 * seed + 13 * k + 41 * j
            if j == 0 and doors and k == n - 1:
                f.box(x, 0.046, 0.04, 2.44, 0.26, 3.09, 0x424344)
                for side in (-1, 1):
                    f.panel(x + side * 0.57, 0.186, 0.21, 1.06, 2.79, 0x496469, "window", 0x889A98)
                    f.box(x + side * 0.12, 0.228, 1.08, 0.035, 0.053, 0.79, ALLOY, "metal")
                f.box(x, 0.55, 3.13, 3.07, 1.36, 0.21, 0x83847D)
                continue
            w = min(pitch - 0.94, 1.48 if j < storeys - 1 else 2.12)
            y = BASE + PITCH * j
            sash(
                f,
                x,
                y + 0.84,
                w,
                2.03 if j < storeys - 1 else 2.27,
                key,
                barred=(j == 0 or (j == 1 and seed % 2 == 1)),
                opening=(key % 9 == 0 and j > 1),
            )
            if j > 0 and key % 7 == 1 and k > 0:
                condenser(f, x - pitch * 0.5, y + 0.12, min(0.89, pitch - 0.87 - w / 2))
        if k % 4 == 0 and width > 6.5:
            u = (k + 1) * pitch - 0.26
            rod(f, (u, 0.13, 0.17), (u, 0.13, BASE + PITCH * storeys - 0.038), 0.086, 0xDCD7CC)
            for j in range(storeys):
                y = BASE + PITCH * j + 0.33
                rod(f, (u, 0.13, y), (u, 0.13, y + 0.077), 0.102, 0x98958D)


def coping(f, width, levels):
    """Rounded cast concrete eaves, undercut to expose the underside."""
    lo = BASE + PITCH * levels
    pts = [(0.58 + 0.56 * sin(t * pi / 12), lo + 0.58 - 0.58 * cos(t * pi / 12)) for t in range(7)]
    f.tiletop(width * 0.5, 0.274, lo, width, 0.691, 0xA5A39C, down=True)
    for (d, h), (b, t) in pairwise(pts):
        f.quad((0.0, d, h), (width, d, h), (width, b, t), (0.0, b, t), 0xC4C2BC)
    repeat(f, -0.024, width + 0.024, 1.145, lo + 0.31, lo + 0.74, RIM, 5.5)
    f.tiletop(width * 0.5, 0.548, lo + 0.74, width, 1.198, 0xC7C3BB)
    for x in (0.0, width):
        for (d, h), (b, t) in pairwise(pts):
            f.mesh("solid").tri(f.p(x, 0.0, lo + 0.74), f.p(x, d, h), f.p(x, b, t), 0xA7A69F)


def wings(f, add):
    # Main hall, blue-roofed two-storey link, then the smaller north wing.
    main = [
        (0.0, 0.0),
        (LEFT, 0.0),
        (LEFT, REAR),
        (RIGHT, REAR),
        (RIGHT, 0.0),
        (51.38, 0.0),
        (51.38, -38.55),
        (46.13, -42.76),
        (0.07, -42.76),
    ]
    link = [(51.38, 0.0), (62.83, 0.0), (62.83, -20.27), (51.38, -20.27)]
    north = [
        (62.83, 0.0),
        (83.30, 0.0),
        (83.34, -24.02),
        (82.47, -27.90),
        (79.07, -30.55),
        (62.83, -30.55),
    ]
    for pts, levels, skip, key in ((main, 5, (1, 2, 3), 0), (link, 2, (1, 3), 10), (north, 4, (), 20)):
        hi = BASE + PITCH * levels
        f.mesh("cement").floor(polygon(*pts), hi + 0.092, 0xB5AEA7, 8.21)
        for j, (a, b) in enumerate(pairwise(pts + [pts[0]])):
            if j in skip:
                continue
            if levels == 5 and j == 5:
                # Shared wall of the link. It is visible only above the blue roof.
                belt(f.at(*a, pi / 2), 0.0, 20.27, 0.0, BASE + PITCH * 2, hi)
                a = 51.38, -20.27
            if levels == 4 and j == 5:
                belt(f.at(62.83, -20.27, -pi / 2), 0.0, 20.27, 0.0, BASE + PITCH * 2, hi)
                b = 62.83, -20.27
            g = f.at(*a, -atan2(b[1] - a[1], b[0] - a[0]))
            w = dist(a, b)
            blank = levels == 5 and j in (0, 4)
            elevation(g, w, levels, key + j, show=not blank, doors=(levels == 4 and j == 1))
            coping(g, w, levels)
            if blank:
                off = 0.93 if j == 0 else 8.56
                for k in range(2):
                    x = off + 1.49 + k * 3.19
                    for n in range(5):
                        y = BASE + PITCH * n
                        sash(g, x, y + 0.77, 1.28 if n < 4 else 2.63, 2.17, k + 7 * n, n < 2)
    f.box(57.11, -8.5, 8.08, 11.41, 13.14, 0.71, 0x376689, "metal")
    f.box(57.11, -8.5, 8.77, 11.46, 13.22, 0.102, 0x5689A9, "metal")
    for j in range(32):
        f.box(51.62 + j * 0.35, -8.5, 8.86, 0.066, 13.15, 0.081, 0x8DA7B2, "metal")
    for side, edge in ((-1, LEFT), (1, RIGHT)):
        centre = edge + side * 3.98
        f.box(centre, -3.64, 0.012, 7.96, 8.49, 21.74, 0xE6E4E3)
        add(rect(centre - 3.98, centre + 3.98, -0.18, 0.618), 21.76)
        # Thin mullioned curtain wall on the outer corner of each stair tower.
        edge_glass = edge + side * 7.04
        for j in range(5):
            lo = BASE + j * PITCH
            belt(
                f,
                centre - 3.98,
                centre + 3.98,
                0.611,
                lo if j else 1.19,
                lo + PITCH if j < 4 else 21.72,
                j < 4,
            )
            for k in range(5):
                h = lo + PITCH * k / 5
                panel(
                    f,
                    edge_glass - 0.811,
                    edge_glass + 0.811,
                    0.659,
                    h,
                    h + PITCH / 5,
                    PANES[(0, 5, 6)[(k + j) % 3]],
                )
                f.box(edge_glass, 0.665, h, 1.73, 0.13, 0.045, 0x63716E, "metal")
        repeat(f, centre - 3.98, centre + 3.98, 0.617, 0.0, 1.19, PLINTH, 3.61)
        for x in (edge_glass - 0.858, edge_glass + 0.858):
            f.box(x, 0.672, 0.57, 0.089, 0.113, PITCH * 5, ALLOY, "metal")
        f.box(edge_glass - side * 0.26, 1.27, 19.29, 4.11, 1.54, 0.124, 0xB1ADA6)
        f.box(edge_glass - side * 0.26, 2.05, 19.29, 4.13, 0.053, 0.139, 0x7B746A)
        f.box(centre, -3.63, 21.71, 8.12, 8.61, 0.166, 0xCCC6BE)
        f.box(edge + side * 1.84, -0.21, 21.85, 0.52, 0.59, 0.98, 0xD2CCC0)
        f.box(edge + side * 1.84, -0.21, 22.8, 0.59, 0.66, 0.11, 0x9B9184)
        rod(f, (edge + side * 1.84, 0.69, 18.51), (edge + side * 1.84, 0.69, 21.64), 0.044, 0x857A68)
        f.box(edge + side * 1.84, 0.83, 18.47, 0.35, 0.37, 0.49, STEEL, "metal")
    for x, d, w, length, h in (
        (16.0, -32.0, 11.0, 8.0, 4.72),
        (37.0, -32.0, 5.0, 6.0, 2.14),
        (72.31, -19.0, 8.0, 5.0, 2.44),
    ):
        y = BASE + PITCH * (5 if x < 51 else 4)
        f.box(x, d, y, w, length, h, 0xD9D6CB)
        f.box(x, d, y + h, w + 0.78, length + 0.72, 0.193, 0xC4BFB3)
        for k in range(4):
            f.panel(
                x + (k - 1.5) * w * 0.229,
                d + length / 2 + 0.021,
                y + h * 0.35,
                w * 0.17,
                0.78,
                0x657374,
                "window",
            )
    for u in (69.73, 75.8, 81.01):
        condenser(f, u, 0.48)
    condenser(f.at(RIGHT + 5.9, 0.62), 0.0, 0.189, 1.13, True)
    add(rect(RIGHT + 5.24, RIGHT + 6.58, 0.52, 1.27), 1.79)
    for j, cell in enumerate(DIRECTORY):
        x, h = LEFT - 2.11 + 0.84 * (j % 2), 2.418 - 0.736 * (j // 2)
        f.box(x, 0.67, h, 0.837, 0.126, 0.726, 0x34312E)
        panel(f, x - 0.394, x + 0.394, 0.741, h + 0.011, h + 0.709, cell)


def skylight(f):
    """Curved glass shell on a double-chord steel bowstring roof."""
    steel, start = 0x474441, -0.22
    panels = Random(172041)

    def arc(k, d, drop=0.0):
        t = k / 9.0 - 1.0
        return ENTRY + t * SPAN * 0.5, d, 20.41 - 2.08 * t * t - drop

    for j in range(13):
        d = start + (REAR - start) * j / 12.0
        for k in range(18):
            if j < 12:
                back = start + (REAR - start) * (j + 1) / 12.0
                corners = (arc(k, d), arc(k + 1, d), arc(k + 1, back), arc(k, back))
                # Aged translucent roofing diffuses sunlight across the arch.
                # Give the seams a slightly darker edge at the spring line.
                base = tint(0xFFE7BF, panels.uniform(0.957, 1.0))

                def frost(index):
                    return tint(
                        base, (1.0 - 0.135 * abs(index / 9.0 - 1.0) ** 3) * panels.uniform(0.958, 1.0)
                    )

                f.quad(*corners, base, "skylight", tuple(frost(i) for i in (k, k + 1, k + 1, k)))
                rod(f, arc(k, d, 0.091), arc(k, back, 0.091), 0.043, steel)
                if k % 3 == 0:
                    rod(f, arc(k, d, 0.12), arc(k + 1, back, 0.12), 0.017, STEEL, 4)
            rod(f, arc(k, d, 0.078), arc(k + 1, d, 0.078), 0.074, steel)
            rod(f, arc(k, d, 0.676), arc(k + 1, d, 0.676), 0.047, steel)
            for step in (0, 1):
                rod(f, arc(k + step, d, 0.676), arc(k + 0.5, d, 0.078), 0.026, STEEL, 5)
        if j < 12:
            rod(f, arc(18, d, 0.091), arc(18, back, 0.091), 0.043, steel)
        for k in (0, 18):
            u, _, y = arc(k, d, 0.71)
            f.box(u, d, y - 0.04, 0.28, 0.35, 0.139, STEEL, "metal")


def court(f, add):
    """Five-storey inner galleries return behind the two tall white piers."""
    g = f.at(ENTRY, REAR)
    for j in range(5):
        y = BASE + PITCH * j
        belt(g, -SPAN / 2, SPAN / 2, 0.0, y - 0.03, y + PITCH, j < 4)
        for side in (-1, 1):
            if j:
                sash(g, side * 7.39, y + 0.778, 1.57, 2.03, j, j == 4)
        if j < 2:
            continue
        for k in (-1, 0, 1):
            x = k * 2.031
            panel(
                g,
                x - 0.481,
                x + 0.481,
                0.016,
                y + 0.11,
                y + PITCH - 0.46,
                PANES[(0, 5, 6)[j - 2]],
                0x9D9D92,
            )
            for i in range(6):
                g.panel(x, 0.045, y + 0.13 + i * 0.53, 0.96, 0.037, 0x8C908D, "metal")
    # Framed doors at the actual top landing. The two through views are
    # dark glass, with full physical closure at the back wall.
    g.box(0.0, 0.072, UPPER, 3.48, 0.23, 2.866, 0x363433)
    for k in range(4):
        x = (k - 1.5) * 0.809
        g.panel(x, 0.198, UPPER + 0.131, 0.774, 2.556, 0x303B3F, "window", 0x67777B)
        g.box(x - 0.397, 0.214, UPPER + 0.052, 0.045, 0.077, 2.752, ALLOY, "metal")
        g.box(x, 0.223, UPPER + 2.189, 0.805, 0.058, 0.046, ALLOY, "metal")
        if k in (1, 2):
            g.box((k - 1.5) * 0.33, 0.284, UPPER + 0.77, 0.038, 0.076, 0.74, 0xBFB8A5, "metal")
    panel(g, -1.73, 1.73, 0.19, UPPER + 2.89, UPPER + 3.2, TABLET)
    add(rect(ENTRY - 1.75, ENTRY + 1.75, REAR - 0.08, REAR + 0.27), UPPER + 2.91, UPPER - 0.076)

    for side, edge in ((1, LEFT), (-1, RIGHT)):
        wall = f.at(edge, 0.0, side * pi / 2)
        a, b = sorted((side * -0.612, -side * ARCADE))
        l, r = sorted((-side * ARCADE, -side * REAR))
        for j in range(5):
            y = BASE + PITCH * j
            belt(wall, a, b, 0.019, y - 0.02 if j else 0.095, y + PITCH if j < 4 else 21.748, j < 4)
            belt(wall, l, r, 0.018, y - 0.025, y + PITCH, j < 4)
            for k in range(4):
                x = l + (r - l) * (k + 0.5) / 4
                sash(wall, x, y + 0.372, 1.25, 2.327, 2 * k + j, j < 2, depth=0.037)
            # Leave full standing clearance at the outboard end of the
            # stairs. No ground-level balusters intrude into the turns.
            if j < 1:
                continue
            lo, hi = (l, r) if j > 1 else sorted((-side * ARCADE, side * 12.06))
            wall.box((lo + hi) * 0.5, 0.891, y - 0.267, hi - lo, 1.96, 0.315, 0xB1ACA2)
            wall.box((lo + hi) * 0.5, 1.77, y - 0.292, hi - lo, 0.26, 0.564, 0xD7D4CA)
            count = 1 if j == 1 else 3
            for k in range(count + 1):
                x = lo + (hi - lo) * k / count
                clear = PITCH - 0.038 if j < 4 else 17.68 - y
                wall.box(x, 1.63, y + 0.017, 0.45, 0.52, clear, 0xD2CFC7)
                if k < count:
                    railing(wall, x + 0.204, x + (hi - lo) / count - 0.204, 1.807, y + 0.185, y + 0.185)
        wall.box((l + r) * 0.5, 0.971, 17.649, r - l + 0.463, 2.11, 0.409, 0xD6D2C9)
        for d in (ARCADE, -12.06):
            wall.box(-side * d, 1.63, BASE - 0.061, 0.45, 0.51, PITCH, 0xD6D0C7)
            u = edge + 1.63 * side
            add(rect(u - 0.264, u + 0.264, d - 0.225, d + 0.225), HEIGHT)
        for d0, d1, y in ((ARCADE, REAR, UPPER + PITCH - 0.281), (ARCADE, -12.27, UPPER - 0.281)):
            u = edge + side * 0.984
            add(rect(u - 0.982, u + 0.982, d1, d0 + 0.22), HEIGHT, y)
    skylight(f)
    add(rect(LEFT, RIGHT, REAR, -0.186), 20.47, 17.64, 0)


def entrance(f, add):
    """A semi-cylindrical stainless soffit, four stone columns and raised signs."""
    from east_arch import glyph, relief
    from fontTools.ttLib import TTFont

    a, b = LEFT - 0.04, RIGHT + 0.04
    steel = f.mesh("metal")
    for j in range(33):
        t = j * pi / 32
        d, y = -2.98 + 2.016 * cos(t), 6.13 - 2.13 * sin(t)
        normal = norm((2.13 * f.s * cos(t), -2.016 * sin(t), 2.13 * f.c * cos(t)))
        c = int(139 + 37 * cos(t) - 12 * sin(t))
        for k, x in enumerate((a, b)):
            steel.vert(f.p(x, d, y), normal, (k, j / 32), (c, c + 1, c + 6))
        if j:
            n = len(steel.p) // 3 - 4
            steel.i.extend((n + 2, n + 3, n + 1, n + 2, n + 1, n))
    f.tiletop(ENTRY, -2.98, 6.13, b - a, 4.03, 0x9C9C9E, "metal")
    add(rect(a, b, -4.97, -0.95), 6.135, 4.0, 1)
    for j, (u, d) in enumerate(
        ((ENTRY - 6.28, -0.77), (ENTRY + 6.28, -0.77), (ENTRY - 6.28, -5.07), (ENTRY + 6.28, -5.07))
    ):
        f.box(u, d, BASE - 0.038, 0.581, 0.59, 6.14, 0xB9A889)
        for angle in (0.0, pi / 2, pi, -pi / 2):
            panel(f.at(u, d, angle), -0.294, 0.294, 0.302, BASE, 6.65, COLUMN)
        f.box(u, d, 6.651, 0.597, 0.612, 0.047, 0xA4937A)
        add(rect(u - 0.30, u + 0.30, d - 0.303, d + 0.303), 6.71, -0.018, j + 2)

    with TTFont(FONTS / brush(), fontNumber=0, lazy=True) as font:

        def letter(ch, u, d, y, width, height, stand=False):
            shape = glyph(font, ch, width, height, 0.006)

            def point(x, h, off):
                return f.p(u + x, d + off, y + h)

            relief(f.mesh("metal"), shape, point, -0.021, 0.104, 0xF6CC72, 0x755124, stand)

        for j, ch in enumerate(NAME):
            letter(ch, LEFT - 2.508, 0.659, 12.37 - j * 2.65, 1.29, 1.55)
        for k, ch in enumerate("信息中心"):
            x = ENTRY + (k - 1.5) * 2.287
            for side in (-1, 1):
                rod(
                    f,
                    (x + side * 0.722, -1.66, 6.106),
                    (x + side * 0.722, -1.66, 7.816),
                    0.021,
                    0x373638,
                    4,
                )
            for y in (6.26, 7.807):
                rod(f, (x - 0.725, -1.66, y), (x + 0.725, -1.66, y), 0.022, 0x343437, 4)
            letter(ch, x, -1.60, 7.024, 1.303, 1.446 if k < 3 else 1.151, True)


def lathe(f, rows, colour, sides=12, flutes=0):
    """Loft offset elliptic sections. Allow a centre point only at a cap."""
    mesh = f.mesh("solid")

    def point(row, j):
        x, d, y, w, depth = row
        angle = tau * j / sides
        radius = 1.0 + 0.048 * cos(angle * flutes) if flutes else 1.0
        return f.p(x + sin(angle) * w * radius, d + cos(angle) * depth * radius, y)

    for a, b in pairwise(rows):
        for k in range(sides):
            p, q, r, s = point(a, k), point(a, k + 1), point(b, k + 1), point(b, k)
            if a[3] < 0.0001:
                mesh.tri(p, r, s, colour)
            elif b[3] < 0.0001:
                mesh.tri(p, q, s, colour)
            else:
                mesh.quad(p, q, r, s, colour)


def oval(f, u, d, y, w, depth, h, colour, sides=9):
    levels = max(4, sides // 2)
    rows = []
    for j in range(levels + 1):
        t = j * pi / levels
        rows.append((u, d, y - h * cos(t), w * sin(t), depth * sin(t)))
    lathe(f, rows, colour, sides)


def keeper(f, side):
    """A paired stone lion. Each front paw rests on a carved ball or plinth."""
    stone, edge, dark = 0x514D48, 0x625B50, 0x363635
    for base, w, h, col in (
        (0.0, 1.04, 0.093, dark),
        (0.092, 0.915, 0.479, stone),
        (0.57, 1.02, 0.097, edge),
        (0.666, 1.09, 0.092, stone),
    ):
        f.box(0.0, 0.0, BASE + base, w, w + 0.129, h, col)
    oval(f, 0.0, -0.076, BASE + 1.112, 0.426, 0.458, 0.421, stone)
    oval(f, 0.0, 0.046, BASE + 1.393, 0.327, 0.322, 0.527, edge)
    for k in (-1, 1):
        oval(f, k * 0.23, -0.051, BASE + 1.01, 0.188, 0.291, 0.344, edge)
        paw = 0.126 if side == k else 0.0
        rod(f, (k * 0.205, 0.231, BASE + 1.39), (k * 0.211, 0.432, BASE + 0.826 + paw), 0.124, stone)
        oval(f, k * 0.208, 0.406, BASE + 0.852 + paw, 0.159, 0.185, 0.101, edge)
        if paw:
            oval(f, k * 0.211, 0.425, BASE + 0.831, 0.135, 0.134, 0.129, dark)
        for n in (-1, 0, 1):
            oval(f, k * 0.211 + n * 0.081, 0.535, BASE + 0.826 + paw, 0.049, 0.078, 0.055, stone, 6)
        oval(f, k * 0.30, 0.05, BASE + 1.932, 0.106, 0.068, 0.141, edge)
    oval(f, 0.0, 0.143, BASE + 1.779, 0.389, 0.342, 0.369, stone)
    for n in range(13):
        t = tau * n / 13
        oval(f, 0.334 * sin(t), 0.282, BASE + 1.799 + 0.335 * cos(t), 0.092, 0.118, 0.099, edge, 7)
    for k in (-1, 1):
        oval(f, k * 0.146, 0.439, BASE + 1.853, 0.113, 0.051, 0.089, edge)
        oval(f, k * 0.146, 0.486, BASE + 1.852, 0.043, 0.027, 0.045, dark, 7)
        oval(f, k * 0.082, 0.454, BASE + 1.711, 0.123, 0.081, 0.082, edge)
    oval(f, 0.0, 0.504, BASE + 1.767, 0.089, 0.053, 0.062, dark)
    oval(f, 0.0, 0.447, BASE + 1.614, 0.162, 0.059, 0.059, dark)
    oval(f, 0.0, 0.456, BASE + 1.565, 0.162, 0.078, 0.049, edge)


def monument(f, add):
    """A dark marble inscription within a striped stone frame and a robed bronze."""
    g = f.at(ENTRY, FRONT)
    g.box(0.0, -0.096, BASE - 0.036, HALF * 2.0, 0.285, PITCH, 0xB6ABA3)
    panel(g, -HALF, HALF, 0.058, BASE, UPPER, MARBLE, 0xE5E1DC)
    g.box(0.0, 0.082, BASE + 0.348, 4.813, 0.103, 3.01, 0x443E36)
    panel(g, -2.336, 2.336, 0.141, BASE + 0.422, BASE + 3.28, INSCRIPTION)
    for side in (-1, 1):
        panel(g, side * 2.629 - 0.32, side * 2.629 + 0.32, 0.106, BASE, UPPER - 0.06, MARBLE)
    add(rect(ENTRY - HALF, ENTRY + HALF, FRONT - 0.13, FRONT + 0.142), UPPER - 0.078, -0.08, 8)
    g = g.at(-1.017, 0.823)
    g.box(0.0, 0.0, BASE, 0.983, 0.897, 0.14, 0x494642)
    g.box(0.0, 0.0, BASE + 0.138, 0.827, 0.741, 0.411, 0x5B5751)
    g.box(0.0, 0.0, BASE + 0.548, 0.944, 0.82, 0.091, 0x4F4944)
    g.box(0.0, 0.39, BASE + 0.241, 0.294, 0.041, 0.204, 0xAA8B4C, "metal")
    add(rect(ENTRY - 1.51, ENTRY - 0.52, FRONT + 0.37, FRONT + 1.28), BASE + 2.886)
    dark, brass, gold = 0x463C32, 0x6B5948, 0x85715A
    y = BASE + 0.628
    lathe(
        g,
        [
            (0.0, 0.0, y, 0.362, 0.286),
            (0.0, -0.014, y + 0.156, 0.345, 0.267),
            (0.0, -0.008, y + 0.914, 0.272, 0.193),
            (0.0, 0.013, y + 1.27, 0.268, 0.206),
            (0.0, 0.024, y + 1.514, 0.33, 0.225),
            (0.0, 0.026, y + 1.64, 0.155, 0.145),
        ],
        brass,
        32,
        13,
    )
    for side in (-1, 1):
        oval(g, side * 0.154, 0.198, y + 0.069, 0.114, 0.131, 0.069, dark)
        lathe(
            g,
            [
                (side * 0.224, 0.126, y + 0.808, 0.162, 0.125),
                (side * 0.282, 0.152, y + 1.127, 0.159, 0.161),
                (side * 0.312, 0.089, y + 1.46, 0.151, 0.182),
                (side * 0.226, 0.044, y + 1.58, 0.085, 0.096),
            ],
            brass,
            16,
            6,
        )
        g.mesh("solid").rod(
            g.p(side * 0.334, 0.168, y + 1.24),
            g.p(side * 0.059, 0.308, y + 1.45),
            0.146,
            gold,
            0.098,
            10,
        )
        oval(g, side * 0.057, 0.324, y + 1.455, 0.082, 0.1, 0.069, brass)
    oval(g, 0.0, 0.078, y + 1.728, 0.155, 0.144, 0.191, gold, 14)
    oval(g, 0.0, 0.036, y + 1.846, 0.166, 0.147, 0.091, dark)
    oval(g, 0.0, -0.013, y + 1.946, 0.076, 0.064, 0.053, brass)
    for side in (-1, 1):
        oval(g, side * 0.079, 0.223, y + 1.763, 0.05, 0.017, 0.011, dark, 7)
    oval(g, 0.0, 0.212, y + 1.699, 0.032, 0.041, 0.057, brass)
    lathe(
        g,
        [
            (0.0, 0.234, y + 1.28, 0.014, 0.018),
            (0.0, 0.259, y + 1.49, 0.092, 0.041),
            (0.0, 0.191, y + 1.659, 0.135, 0.058),
        ],
        dark,
        16,
        6,
    )
    for k, side in enumerate((-1, 1)):
        u = ENTRY + side * 7.585
        keeper(f.at(u, -0.568, -side * 0.123), side)
        add(rect(u - 0.554, u + 0.554, -1.202, 0.064), BASE + 2.14, -0.08, 6 + k)


def tread(f, u, d, width, depth, y, rise, base, light=False):
    """Granite tread, two recessed anti-slip strips and a darker riser."""
    f.box(u, d, base, width, depth, y - base - 0.012, 0x998C80)
    f.box(u, d, y - 0.028, width + 0.022, depth + 0.017, 0.028, 0xE0DACF if light else 0xC7BFAF)
    f.panel(u, d + depth / 2 + 0.011, y - rise, width, rise - 0.018, 0x9B948B, upper=0xCAC2B7)
    for off in (0.037, 0.073):
        f.tiletop(u, d + depth / 2 - off, y + 0.002, width - 0.054, 0.012, 0x716D66)


def approach(f, step, add):
    for j in range(3):
        front = 1.57 - j * 0.42
        top = 0.05 + 0.17 * (j + 1)
        tread(f, ENTRY, front - 0.21, SPAN, 0.42, top, 0.17, 0.029, True)
        step(rect(LEFT, RIGHT, front - 0.42, front), top)
    f.mesh("slabs").floor(rect(LEFT, RIGHT, REAR, 0.307), BASE, 0xE1DBD0, 4.23)
    step(rect(LEFT, RIGHT, REAR, 0.31), BASE)
    for u in (LEFT, RIGHT):
        f.box(u, 0.91, 0.012, 0.19, 1.37, 0.59, 0xADA398)
        add(rect(u - 0.101, u + 0.101, 0.21, 1.612), 0.61)
    for v in (0.004, -0.261, -6.42, -6.68):
        f.tiletop(ENTRY, v, BASE + 0.004, SPAN - 0.086, 0.107, 0x7B6E63)
    for s in (-1, 1):
        f.tiletop(ENTRY + s * 4.11, -7.13, BASE + 0.003, 0.143, 13.48, 0xA49685)

    f.box(ENTRY, (FRONT + REAR) * 0.5, BASE - 0.014, HALF * 2, FRONT - REAR, PITCH, 0xC2B8A9)
    f.mesh("slabs").floor(rect(ENTRY - HALF, ENTRY + HALF, REAR, FRONT), UPPER, 0xE6DACF, 3.28)
    step(rect(ENTRY - HALF, ENTRY + HALF, REAR, FRONT), UPPER)
    railing(f, ENTRY - HALF, ENTRY + HALF, FRONT, UPPER, UPPER)
    add(rect(ENTRY - HALF, ENTRY + HALF, FRONT - 0.057, FRONT + 0.057), UPPER + 1.04)
    # Mirrored flights, both from the outer walls towards the common landing.
    # Each step and nosing share the same local transform as the contact map.
    for side in (-1, 1):
        top = ENTRY + side * HALF
        foot = top + side * STAIRS * RUN
        g = f.at(top, (FRONT + BACK) / 2, side * pi / 2)
        for j in range(STAIRS):
            u = foot - side * RUN * (j + 0.5)
            h = BASE + PITCH * (j + 1) / STAIRS
            tread(
                g, 0.0, RUN * (STAIRS - j - 0.5), FRONT - BACK, RUN, h, PITCH / STAIRS, h - 0.245, True
            )
            step(rect(u - RUN / 2, u + RUN / 2, BACK, FRONT), h)
        for d in (BACK, FRONT):
            railing(f, foot, top, d, BASE + 0.123, UPPER + 0.046)
            add(rect(min(foot, top) - 0.05, max(foot, top) + 0.05, d - 0.057, d + 0.057), UPPER + 1.12)
            for delta in (-0.047, 0.047):
                f.quad(
                    (foot, d + delta, BASE - 0.112),
                    (top, d + delta, UPPER - 0.38),
                    (top, d + delta, UPPER - 0.08),
                    (foot, d + delta, BASE + 0.109),
                    0xCFC6B9,
                )
        f.quad(
            (foot, FRONT, BASE - 0.082),
            (top, FRONT, UPPER - 0.358),
            (top, BACK, UPPER - 0.358),
            (foot, BACK, BASE - 0.082),
            0xB8AEA2,
        )
        # Rail continues around the rear edge of the upper landing.
        railing(f.at(top, 0.0, pi / 2), -BACK, -REAR, 0.0, UPPER, UPPER)
        add(rect(top - 0.062, top + 0.062, REAR, BACK + 0.052), UPPER + 1.08)
    monument(f, add)


def sphere(f, h, r):
    """Smooth geodesic silhouette, narrow recessed joint bands, top lightning pin."""
    body = f.mesh("solid")
    texture = f.mesh("metal")
    crown = (0.0, 0.0, h + r)

    def p(i, j):
        t, a = pi * (i / 28.0 - 0.5), tau * j / 56.0
        return (r * cos(t) * sin(a), r * cos(t) * cos(a), h + r * sin(t))

    for i in range(29):
        for j in range(57):
            u, d, y = p(i, j)
            body.vert(
                f.p(u, d, y),
                norm((u * f.c + d * f.s, y - h, -u * f.s + d * f.c)),
                (j / 56, i / 28),
                tint(0xF5F5F3, 0.925 + 0.068 * i / 28.0),
            )
            idx = len(body.p) // 3 - 1
            if i and j:
                if i != 1:
                    body.i.extend((idx - 58, idx - 57, idx))
                if i != 28:
                    body.i.extend((idx - 58, idx, idx - 1))
            if j % 4 == 0 and 2 < i < 27:
                texture.rod(f.p(*p(i - 1, j)), f.p(*p(i, j)), 0.013, 0xA5A4A0, sides=4, cap=False)
            if i in (6, 10, 14, 18, 22) and j:
                texture.rod(f.p(*p(i, j - 1)), f.p(*p(i, j)), 0.012, 0xA5A4A0, sides=4, cap=False)
    rod(f, crown, (0.0, 0.0, h + r + 0.64), 0.036, STEEL)


def tower(f, step, add):
    """The freestanding mast behind the bend, not an additional roof radar."""
    g = f.at(TOWER, AXIS)

    def block(l, r, back, front, top, low=-0.08):
        add(rect(TOWER + l, TOWER + r, AXIS + back, AXIS + front), top, low)

    # The front flight reaches a lower terrace. A short flight on its right
    # returns to the railed upper plinth. Keep both landings wide enough to turn.
    first, upper = 2.61, 4.05
    for k in range(16):
        front = 11.0 - k * 0.263
        y = 0.05 + 0.16 * (k + 1)
        tread(g, 0.0, front - 0.1315, 6.89, 0.263, y, 0.16, 0.012)
        step(rect(TOWER - 3.445, TOWER + 3.445, AXIS + front - 0.263, AXIS + front), y)
    g.box(1.2575, 5.957, 0.02, 9.405, 1.668, first - 0.02, 0x988F80)
    g.box(5.299, 4.046, 0.02, 1.322, 2.154, first - 0.02, 0x988F80)
    step(rect(TOWER - 3.445, TOWER + 5.96, AXIS + 5.123, AXIS + 6.792), first)
    step(rect(TOWER + 4.638, TOWER + 5.96, AXIS + 2.969, AXIS + 5.123), first)
    railing(g, 3.43, 5.923, 6.778, first, first)
    railing(g, 4.638, 5.923, 2.985, first, first)
    railing(g.at(5.923, 0.0, pi / 2), -6.778, -2.985, 0.0, first, first)
    block(3.433, 5.968, 6.729, 6.832, first + 1.045)
    block(4.594, 5.968, 2.929, 3.035, first + 1.045)
    block(5.873, 5.972, 2.94, 6.823, first + 1.045)
    for side in (-1, 1):
        u = side * 3.565
        rod(g, (u, 11.0, 0.185), (u, 6.792, first + 0.13), 0.164, 0xCAC3B3, 4)
        block(u - 0.17, u + 0.17, 6.834, 11.09, first + 0.26)
        for k in range(16):
            g.box(u, 10.8685 - k * 0.263, 0.0, 0.264, 0.264, 0.174 + 0.16 * k, 0xB5AB99)
    turn = g.at(4.638, 4.046, pi / 2)
    for j in range(9):
        u = 4.638 - j * 0.268
        y = first + 0.16 * (j + 1)
        tread(turn, 0.0, u - 4.638 - 0.134, 2.154, 0.268, y, 0.16, 0.019)
        step(rect(TOWER + u - 0.268, TOWER + u, AXIS + 2.969, AXIS + 5.123), y)
    # A square foundation and open terrace wrap the reinforced concrete pier.
    platform = polygon(
        *[
            (TOWER + u, AXIS + d)
            for u, d in (
                (-4.72, 5.123),
                (2.226, 5.123),
                (2.226, 2.969),
                (4.72, 2.969),
                (4.72, -4.82),
                (-4.72, -4.82),
            )
        ]
    )
    g.mesh("solid").walls(platform, 0.0, upper, 0xAAA393)
    g.mesh("paving").floor(platform, upper, 0xBAB3A2, 3.6)
    step(platform, upper)
    repeat(g, -4.72, 2.23, 5.131, first, upper, PLINTH, 3.41)
    railing(g, -4.684, 2.226, 5.115, upper, upper, 0.797)
    block(-4.769, 2.252, 5.048, 5.165, upper + 0.84)
    railing(g, 2.226, 4.638, 2.993, upper, first, 0.87)
    block(2.19, 4.69, 2.891, 3.034, upper + 0.91)
    railing(g, 2.226, 4.638, 5.111, upper, first, 0.847)
    block(2.19, 4.691, 5.054, 5.167, upper + 0.91)
    railing(g.at(-3.42, 0.0, pi / 2), -6.794, -5.117, 0.0, first, first)
    block(-3.49, -3.37, 5.084, 6.828, first + 1.037)
    for x, d, w, ang in (
        (-4.68, 0.15, 9.90, -pi / 2),
        (0.0, -4.77, 9.33, pi),
        (4.68, -0.902, 7.68, pi / 2),
    ):
        railing(g.at(x, d, ang), -w / 2, w / 2, 0.0, upper, upper, 0.806)
        if d < -4.0:
            block(-4.75, 4.75, d - 0.05, d + 0.05, upper + 0.86)
        else:
            block(x - 0.055, x + 0.055, d - w / 2, d + w / 2, upper + 0.86)

    block(-3.19, 3.19, -2.79, 2.79, 36.71)
    g.box(0.0, 0.0, upper, 6.37, 5.56, 25.7, 0xE5E1D8)
    for j in range(4):
        wall = g.at(0.0, 0.0, j * pi / 2)
        d, width = (3.19, 5.55) if j % 2 else (2.79, 6.37)
        for k in range(7):
            y = upper + 3.67 * k
            repeat(wall, -width / 2, width / 2, d, y, y + 3.67, WALL, 6.4, 0xEDEADE)
            if k > 0:
                panel(wall, -0.463, 0.463, d + 0.032, y, y + 3.67, PANES[1 if k % 3 else 0], 0x747475)
                for n in range(4):
                    wall.panel(0.0, d + 0.054, y + 0.9175 * n, 0.984, 0.06, ALLOY)
                for side in (-1, 1):
                    wall.box(side * 0.521, d + 0.085, y, 0.12, 0.166, 3.67, 0xB5AC94)
        wall.box(0.0, d + 0.015, upper + 3.6, width + 0.126, 0.16, 0.094, 0xA89F90)
    for x in (-1.995, 1.995):
        panel(g, x - 0.405, x + 0.405, 2.881, upper + 0.59, upper + 3.103, MARBLE)
    g.box(0.0, 2.82, upper - 0.014, 1.52, 0.268, 2.69, 0x343331, "metal")
    for side in (-1, 1):
        g.box(side * 0.36, 2.957, upper + 0.109, 0.661, 0.034, 2.4, 0x4B4A43)
        g.box(side * 0.159, 3.019, upper + 0.972, 0.047, 0.068, 0.441, 0x908569)
    panel(g, -1.019, 1.019, 3.029, upper + 2.692, upper + 3.554, TOWER_SIGN)
    g.box(0.0, 3.038, upper + 3.568, 2.375, 0.786, 0.133, 0x8E8778)
    block(-0.809, 0.809, 2.77, 3.052, upper + 2.71)
    # Two projecting observation decks with an inset dark ribbon window.
    for y, width, h, col in (
        (29.635, 8.23, 0.311, 0x9D9992),
        (29.943, 8.01, 2.782, 0xDFDFD7),
        (32.704, 10.18, 0.375, 0xB1AC9E),
        (33.061, 8.41, 2.798, 0x454C4F),
        (35.812, 9.21, 0.312, 0xA79F92),
        (36.119, 6.83, 0.43, 0xC0BCB1),
    ):
        g.box(0.0, 0.0, y, width, width, h, col)
    for j in range(4):
        wall = g.at(0.0, 0.0, j * pi / 2)
        for k in range(7):
            x = (k - 3) * 1.182
            wall.panel(x, 4.23, 33.161, 1.135, 2.442, 0x39474B, "window", 0x75808A)
            wall.panel(x - 0.589, 4.26, 33.11, 0.052, 2.511, 0x787C78, "metal")
        railing(wall, -5.038, 5.038, 5.046, 33.034, 33.034)
    sphere(g, 40.61, 5.39)
    block(-5.15, 5.15, -5.15, 5.15, 46.52, 29.634)


def fan_palm(f, u, d, h, rng):
    """Folded fan leaves and the dried skirt of a windmill palm."""
    if h > 1.8:
        trunk = f.mesh("bark")
        trunk.rod(f.p(u, d, 0.051), f.p(u, d, h), 0.149, 0x775638, 0.201, 9)
        trunk.rod(f.p(u, d, h * 0.501), f.p(u, d, h - 0.096), 0.152, 0x5A402C, 0.34, 9)
    leaves = f.mesh("solid")
    for k in range(27):
        a = k * 2.39996
        g = f.at(u, d, a)
        droop = k < 5
        level = 0.72 if droop else rng.uniform(-0.27, 0.65)
        size = rng.uniform(0.81, 1.26) * min(1.0, h * 0.316)
        col = rng.choice((0x51462E, 0x3E3A26)) if droop else rng.choice((0x264C33, 0x345035, 0x384924))
        p = g.p(0.0, 0.1, h)
        b = g.p(0.0, size * 0.49, h - size * 0.281 if droop else h + size * level)
        top = h - size * 0.52 if droop else h + size * (level + 0.14)
        leaves.tri(p, g.p(-0.049, size * 0.53, top), g.p(0.049, size * 0.53, top), col)
        for j in range(11):
            v = (j - 5) * 0.122
            end = size * (0.65 if droop else 1.34 - v * v)
            tip = (
                top
                - size * ((0.86 + 0.08 * cos(5 * k)) if droop else 0.35 + v * v)
                + 0.175 * rng.random()
            )
            left, right = g.p(size * (v - 0.059), end, tip), g.p(size * (v + 0.059), end, tip)
            mid = g.p(size * v, end - 0.076, tip + 0.087)
            leaves.tri(b, left, mid, col)
            leaves.tri(b, mid, right, tint(col, 1.38))


def frontage(f, data, drive, add):
    from oufang_facade import winter_plane

    # Replace the existing row with the winter prefab. Keep every tree ID.
    # Move the original centreline tree, bench and bin away from the stairs.
    species = "planeOufang"
    if species not in f.pack.defs:
        species = winter_plane(f.pack)
    row = [
        (6.25, 6.25),
        (15.14, 10.92),
        (24.0, 45.62),
        (32.69, 37.229),
        (41.54, 41.54),
        (50.43, 50.43),
        (59.30, 59.30),
        (68.36, 68.36),
        (77.23, 77.23),
        (86.11, 86.11),
    ]
    for j, (old, new) in enumerate(row):
        (tree,) = (
            p
            for p in data["trees"]
            if abs(local(*p[:2])[0] - old) < 0.069 and 5.0 < local(*p[:2])[1] < 8.0
        )
        group, item = next(
            (key, r)
            for key in ("plane0", "plane1")
            for r in f.pack.instances[key]
            if dist(tree[:2], (r[0], r[2])) < 0.017
        )
        f.pack.instances[group].remove(item)
        _, d = local(*tree[:2])
        x, z = plan(new, d)
        s = 0.77 + (j * 19 % 13) * 0.021
        f.pack.place(species, x, 0.021, z, 0.126 + j * 1.13, s, s * 1.168, s)
        tree[:] = [round(x, 2), round(z, 2), round(0.356 * s, 2)]
    for key in ("bench", "bin"):
        for item in f.pack.instances[key]:
            u, d = local(item[0], item[2])
            if LEFT < u < RIGHT and 8.36 < d < 11.0:
                x, z = plan(u + 19.0, d - 0.54)
                item[0], item[2] = round(x, 3), round(z, 3)

    pavement = polygon(
        (LEFT, 0.0),
        (RIGHT, 0.0),
        (RIGHT, 5.93),
        (RIGHT + 2.56, 11.8),
        (LEFT - 2.58, 11.8),
        (LEFT, 5.93),
    )
    tower_walk = rect(TOWER - 4.39, TOWER + 4.73, AXIS + 10.94, -21.33)
    f.mesh("tarmac").floor(
        pavement.union(tower_walk).difference(drive.buffer(0.012)), 0.046, 0xE2DFD7, 6.28
    )
    rng = Random(153352)
    for x in (5.33, 11.18, 39.68, 44.18, 49.68, 56.36, 62.38, 68.59, 76.15, 81.14):
        d = 4.07 + rng.uniform(-0.31, 0.25)
        fan_palm(f, x, d, rng.uniform(4.06, 5.93), rng)
        add(rect(x - 0.17, x + 0.17, d - 0.17, d + 0.17), 4.01)
    for lo, hi in ((1.02, LEFT - 0.16), (RIGHT + 0.28, 82.89)):
        f.mesh("grass").floor(rect(lo, hi, 0.17, 5.76), 0.044, 0x648243, 2.78)
        for j in range(round((hi - lo) * 2.16)):
            x, z = plan(rng.uniform(lo, hi), rng.uniform(4.18, 5.29))
            f.pack.place("shrub", x, 0.032, z, rng.random() * tau, 0.684, 0.51, 0.496)
    for s in (-1, 1):
        u = ENTRY + s * 10.68
        g = f.at(u, 2.259)
        lathe(
            g,
            [
                (0.0, 0.0, 0.046, 0.532, 0.532),
                (0.0, 0.0, 0.19, 0.498, 0.498),
                (0.0, 0.0, 0.602, 0.281, 0.281),
                (0.0, 0.0, 0.789, 0.36, 0.36),
                (0.0, 0.0, 0.927, 0.78, 0.78),
                (0.0, 0.0, 1.312, 0.94, 0.94),
                (0.0, 0.0, 1.34, 0.876, 0.876),
                (0.0, 0.0, 1.225, 0.0, 0.0),
            ],
            0xC5B793,
            24,
        )
        add(rect(u - 0.752, u + 0.752, 1.54, 3.004), 1.377)
        for k in range(9):
            angle = tau * k / 9
            x, z = plan(u + 0.61 * cos(angle), 2.259 + 0.61 * sin(angle))
            f.pack.place("shrub", x, 1.288, z, angle, 0.316, 0.216, 0.299)
        fan_palm(f, ENTRY + 2.661 * s, FRONT + 0.713, BASE + 0.84, rng)
        fan_palm(f, TOWER + 5.473 * s, AXIS + 8.547, 3.93, rng)
        add(rect(TOWER + 5.473 * s - 0.162, TOWER + 5.473 * s + 0.162, AXIS + 8.39, AXIS + 8.71), 3.92)


def bake(m, data, drive, slots):
    """Preserve footprint, point-of-interest, facade and fixture indices."""
    (site,) = (b for b in data["buildings"] if b[3] == SITE)
    assert site[0] == NAME and abs(site[1] - HEIGHT) < 0.01
    assert len(slots) == len(set(slots)) == 9
    ring = site[2]
    assert len(ring) == 11 and dist(local(*ring[0]), (0.0, 0.0)) < 0.04
    assert dist(local(*ring[1]), (83.29, 0.0)) < 0.04
    courtyard = [(LEFT, 0.0), (LEFT, REAR), (RIGHT, REAR), (RIGHT, 0.0)]
    ring[1:1] = [[round(q, 5) for q in plan(*uv)] for uv in courtyard]
    assert Polygon(ring).is_valid
    (poi,) = (p for p in data["pois"] if p[0] == NAME)
    x, z = plan(ENTRY, -5.2)
    sx, sz = plan(ENTRY, FRONT)
    poi[1:3] = [round(x, 2), round(z, 2)]
    poi[4] = round(atan2(sx - x, z - sz), 4)
    f = Face(m, X, Z, -YAW)
    solids = data.setdefault("siteSolids", [])
    steps = data.setdefault("steps", [])
    road = drive.intersection(rect(-6.0, 106.0, -76.0, 29.0))
    used = set()

    def add(poly, top, bottom=-0.08, index=None):
        assert poly.is_valid and poly.area > 0.002 and top > bottom
        assert road.distance(poly) > 0.014, ("Changwang street", poly.bounds)
        entry = [outline(poly), round(top, 4), round(bottom, 4)]
        if index is None:
            solids.append(entry)
        else:
            assert index not in used
            data["facadeSolids"][slots[index]] = entry
            used.add(index)

    def step(poly, height):
        assert poly.is_valid and road.distance(poly) > 0.014
        steps.append([outline(poly.buffer(0.003, join_style="mitre")), round(height + 0.005, 4)])

    wings(f, add)
    court(f, add)
    entrance(f, add)
    approach(f, step, add)
    tower(f, step, add)
    frontage(f, data, road, add)
    assert used == set(range(9))
    print("Changwang Building, twin stairs, covered courtyard and observation tower")


if __name__ == "__main__":
    target = ROOT / "Play/art/changwang.jpg"
    paint().save(target, quality=96, optimize=True, subsampling=0)
    print("Changwang, 2048 x 2048", target)
