"""Ou Fang Building, west entrance and three wings (OpenStreetMap 1114839562).

The two ground-level views look east from Oufang Garden. Relative positions
of the five terraced roofs and the court follow the university's overhead
views (jjc.nuist.edu.cn/2023/0726/c1604a226880/pagem.psp and
wdy.nuist.edu.cn/2024/0509/c3400a243691/page.htm). Dimensions, inaccessible
elevations and the vestibule beyond the glass are visual estimates. All
artwork here is generated locally. No photographs are used as textures.
"""

from itertools import pairwise
from math import atan2, ceil, cos, dist, pi, sin, tau
from pathlib import Path
from random import Random

import numpy as np
from shapely import set_precision
from shapely.affinity import rotate, scale
from shapely.geometry import Point, Polygon
from shapely.ops import unary_union

import facade_design as style
from geometry import cross, mul, norm, pair, plus, sub, tint, xz
from street_detail import Face

SITE = "1114839562"
NAME = "藕舫楼"
HEIGHT = 32.40
# Southwest corner of the north wing. +u runs to the right in the
# photographs (towards Mingde). +d looks out, towards the pond.
X, Z = -1953.93, 127.13
YAW = atan2(18.94, 3.29)
NORTH, SOUTH, COURT = -19.20, 28.64, 17.20
BACK, RETURN = -56.04, -35.90
DOOR = 8.52
BASE, SILL, COPING = 5.73, 4.97, 6.36
PITCH = (HEIGHT - 0.84 - BASE) / 7.0
GROUND, LANDING = 0.052, 1.412
STAIR_L, STAIR_R, EDGE = 4.30, 12.74, 2.34
COUNT, RUN = 8, 0.355
RAMP_L, RAMP_R, RAMP_OUT = 14.68, 28.31, 4.25
BRONZE, STEEL, INK = 0xAB5C2B, 0x9DA7A5, 0x29343B
SAND, SNOW = 0xC7AA88, 0xEEEAE1
LAMP = (11.18, 7.51)
ATLAS = (0, 512, 2048, 512)
# Rectangles in this module's 512-pixel band, including the internal gutters.
SIGN = (4, 4, 1792, 164)
BANNER = (4, 176, 1136, 86)
FROST = (1148, 176, 648, 86)
DIRECTORY = (1804, 4, 240, 258)
PANES = [(4 + 136 * i, 270, 128, 238) for i in range(6)]
NOTICE = [(820 + 136 * i, 270, 128, 238) for i in range(3)]
BULLETIN = (1228, 270, 432, 238)
TILE = (1668, 270, 376, 238)


def paint(image, x, y, width, height):
    """Draw signs, sashes, notice stands and a reusable stone swatch."""
    from PIL import Image, ImageDraw, ImageFont
    from facade_textures import glass

    if (x, y, width, height) != ATLAS:
        raise ValueError("Ou Fang UV band moved")
    fonts = Path("C:/Windows/Fonts")
    kai = next((p for p in ("simkai.ttf", "STKAITI.TTF") if (fonts / p).exists()), "msyhbd.ttc")
    rnd = np.random.default_rng(1391)
    small, bold = "msyh.ttc", "msyhbd.ttc"

    def put(cell, artwork):
        a, b, w, h = cell
        assert artwork.size == (w, h)
        # Extrude edge texels into each gutter for trilinear filtering.
        pixels = np.pad(np.asarray(artwork), ((4, 4), (4, 4), (0, 0)), mode="edge")
        image.paste(Image.fromarray(pixels), (x + a - 4, y + b - 4))

    def stone(cell, pitch, rows, colour):
        w, h = cell[2:]
        yy, xx = np.indices((h, w))
        dx, dy = xx % pitch, yy % rows
        v = rnd.normal(0.0, 4.9, (h, w))
        # Fine aggregate, darker pores and the hairline shadow under each slab.
        v += rnd.normal(0.0, 2.8, (h // rows + 1, w // pitch + 1))[yy // rows, xx // pitch]
        v += rnd.normal(0.0, 3.0, (h // 3 + 1, w // 3 + 1))[yy // 3, xx // 3]
        v -= 24 * (rnd.random((h, w)) < 0.019)
        v -= 66 * ((dx == 0) | (dy == 0))
        v += 14 * ((dx == 1) | (dy == 1))
        v -= 14 * np.exp(-yy / 13.0)
        return Image.fromarray(np.clip(np.array(colour) + v[:, :, None], 0, 255).astype("uint8"))

    def word(im, rect, text, font, col, spacing=0, raised=False):
        l, t, r, b = rect
        # Rasterise letterforms at double size. The bounding box includes
        # upright Latin descenders and the left bearing of the italic brush.
        face = ImageFont.truetype(str(fonts / font), 164)
        letters = list(text) if spacing else [text]
        advance = [int(face.getlength(ch)) + spacing for ch in letters]
        mask = Image.new("L", (sum(advance) + 130, 270))
        pen = ImageDraw.Draw(mask)
        at = 54
        for ch, step in zip(letters, advance):
            pen.text((at, 8), ch, font=face, fill=255, stroke_width=2 if raised else 0)
            at += step
        mask = mask.crop(mask.getbbox()).resize((r - l, b - t), Image.Resampling.LANCZOS)
        if raised:
            for du, dv, colour in (
                (5, 6, "#8f8778"),
                (3, 4, "#27313a"),
                (1, 2, "#20364b"),
                (0, -1, "#adbecb"),
            ):
                im.paste(colour, (l + du, t + dv, r + du, b + dv), mask)
        im.paste(col, rect, mask)

    sign = stone(SIGN, 128, 82, (220, 211, 196))
    for left, right, school, english in (
        (26, 732, "数学与统计学院", "School of Mathematics and Statistics"),
        (816, 1763, "物理与光电工程学院", "School of Physics and Optoelectronic Engineering"),
    ):
        word(sign, (left + 3, 11, right - 3, 104), school, kai, "#244f78", 24, True)
        word(sign, (left, 115, right, 149), english, "arialbd.ttf", "#234e75", raised=True)
    put(SIGN, sign)
    led = Image.new("RGB", BANNER[2:], "#51171d")
    word(led, (27, 16, 1109, 68), "南京信息工程大学2026年藕舫楼实验室应急消防演练", bold, "#ffd5b1")
    draw = ImageDraw.Draw(led)
    for i in range(0, led.width, 4):
        draw.line((i, 0, i, led.height), fill="#7e302c")
    for j in range(0, led.height, 4):
        draw.line((0, j, led.width, j), fill="#6d2728")
    put(BANNER, led)
    band = Image.new("RGB", FROST[2:], "#126a97")
    word(band, (79, 20, 568, 64), "南京信息工程大学", bold, "#d5e4e9", 58)
    put(FROST, band)
    plaque = Image.new("RGB", DIRECTORY[2:], "#173c74")
    for k, ch in enumerate(NAME):
        word(plaque, (52, 20 + 75 * k, 116, 77 + 75 * k), ch, bold, "#ffdf99")
    for k, text in enumerate(("数学与统计学院", "物理与光电工程学院")):
        for j, ch in enumerate(text):
            word(plaque, (154 + k * 27, 20 + 24 * j, 172 + k * 27, 38 + 24 * j), ch, small, "#f4eee4")
    put(DIRECTORY, plaque)
    for i, cell in enumerate(PANES):
        pane = Image.new("RGB", cell[2:], "#2c343b")
        glass(pane, 4, 4, 120, 230, 417 + i * 7, curtain=i not in (0, 3, 4))
        draw = ImageDraw.Draw(pane)
        for j in (59, 180):
            draw.rectangle((3, j, 124, j + 4), "#24333e")
            draw.line((4, j, 122, j), "#6f8187")
        if i % 2:
            draw.rectangle((113, 147, 116, 159), "#b0aca0")
        put(cell, pane)
    # Small boards convey the layout and subject of the lobby display,
    # without reproducing personal names, telephone numbers or QR codes.
    for k, cell in enumerate(NOTICE):
        card = Image.new("RGB", cell[2:], "#ad2330")
        draw = ImageDraw.Draw(card)
        draw.rectangle((4, 27, 123, 220), "#fff1d7")
        word(card, (12, 5, 116, 22), ("消防安全", "实验室安全", "应急演练")[k], bold, "#ffecd7")
        for j in range(3):
            t = j * 60 + 37
            draw.ellipse((11, t + 3, 40, t + 32), "#c4483c")
            draw.polygon(
                [(17, t + 24), (20, t + 11), (25, t + 16), (28, t + 5), (34, t + 23), (24, t + 29)],
                "#ffd072",
            )
            draw.rectangle((48, t + 2, 94, t + 6), "#a0231e")
            for i in range(6):
                draw.line(
                    (48, t + 11 + i * 5, 112 - ((i + j + k) * 7) % 18, t + 11 + i * 5), "#876f62", 2
                )
            draw.line((12, t + 48, 114, t + 48), "#d3986c")
        put(cell, card)
    board = Image.new("RGB", BULLETIN[2:], "#185581")
    draw = ImageDraw.Draw(board)
    word(board, (120, 10, 314, 33), "学院公告栏", bold, "#eaf8f8", 60)
    for j in range(3):
        for i in range(4):
            l, t = 8 + 105 * i, 42 + 65 * j
            draw.rectangle((l, t, l + 98, t + 57), "#e0e5da")
            draw.rectangle((l + 3, t + 3, l + 95, t + 17), "#4c95af")
            for q in range(5):
                draw.line(
                    (l + 6, t + 24 + 6 * q, l + 90 - (i + j + q) * 2, t + 24 + 6 * q), "#708c97", 2
                )
    put(BULLETIN, board)
    put(TILE, stone(TILE, 94, 59, (226, 222, 214)))


def plan(u, d):
    return xz(X, Z, YAW, u, d)


def local(x, z):
    return xz(0.0, 0.0, -YAW, x - X, z - Z)


def rect(l, r, a, b):
    return Polygon([plan(u, d) for u, d in ((l, a), (r, a), (r, b), (l, b))])


def outline(poly):
    return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]


def print_panel(f, left, right, d, low, top, cell, colour=0xFFFFFF, uv=None):
    x, y, w, h = cell
    coords = uv or style.uv((x + ATLAS[0], y + ATLAS[1], w, h))
    f.mesh("streetscape").quad(
        f.p(left, d, low), f.p(right, d, low), f.p(right, d, top), f.p(left, d, top), colour, coords
    )


def cladding(f, l, r, d, y, top, col=0xF5F1E8):
    """Aligned honed granite without stretching a tile across the whole facade."""
    x, b, w, h = TILE
    u, v, end, _, _, high, _, _ = style.uv((x, ATLAS[1] + b, w, h))
    count = max(1, round((r - l) / 4.8))
    rows = max(1, round((top - y) / 2.8))
    for j in range(rows):
        base, cap = y + (top - y) * j / rows, y + (top - y) * (j + 1) / rows
        for k in range(count):
            a, c = l + (r - l) * k / count, l + (r - l) * (k + 1) / count
            s = u + (end - u) * min(1.0, (c - a) / 4.5)
            t = v + (high - v) * min(1.0, (cap - base) / 2.7)
            print_panel(f, a, c, d, base, cap, TILE, col, (u, v, s, v, s, t, u, t))


def stone_deck(f, l, r, back, front, height, colour):
    """Use the pale cut-stone swatch on the stair treads and flat roofs."""
    x, b, w, h = TILE
    u, v, end, _, _, high, _, _ = style.uv((x, ATLAS[1] + b, w, h))
    nx, nz = max(1, round((r - l) / 4.8)), max(1, round((front - back) / 3.0))
    dx, dz = (r - l) / nx, (front - back) / nz
    s, t = u + (end - u) * min(1.0, dx / 4.6), v + (high - v) * min(1.0, dz / 2.9)
    uv = (u, v, s, v, s, t, u, t)
    batch = f.mesh("streetscape")
    for j in range(nz):
        d = front - j * dz
        for k in range(nx):
            a = l + k * dx
            batch.quad(
                f.p(a, d, height),
                f.p(a + dx, d, height),
                f.p(a + dx, d - dz, height),
                f.p(a, d - dz, height),
                colour,
                uv,
            )


def sides(f, l, r, back, front, low, top, col):
    for x, a, b in ((l, back, front), (r, front, back)):
        f.quad((x, a, low), (x, b, low), (x, b, top), (x, a, top), col)


def ledge(f, l, r, back, front, low, top, col):
    mid, depth = (l + r) / 2, front - back
    f.panel(mid, front, low, r - l, top - low, tint(col, 0.89), upper=col)
    f.tiletop(mid, (front + back) / 2, low, r - l, depth, tint(col, 0.54), down=True)
    f.tiletop(mid, (front + back) / 2, top, r - l, depth, tint(col, 1.11))


def glass(f, l, r, d, y, top, col):
    """Independent bottom-first panes for the native night-light pass."""
    f.panel((l + r) / 2, d, y, r - l, top - y, tint(col, 0.80), "window", tint(col, 1.16))


def sash(f, l, r, d, y, top, key, opening=False):
    """Tinted classroom sash. A few top-hung vents lean out of the reveal."""
    ix = key % 6
    pane = PANES[ix]
    c = (0x597181, 0x587183, 0x81949B, 0x617A85, 0x546775, 0x72848C)[ix]
    off = d + 0.015
    if key % 3 == 0:
        glass(f, l, r, off, y, top, c)
        for pct in (0.237, 0.748):
            f.panel((l + r) / 2, off + 0.032, y + pct * (top - y), r - l, 0.054, INK, "metal", 0x526065)
    else:
        print_panel(f, l, r, off, y, top, pane, tint(0xF3F5F9, 0.88 + (key % 5) * 0.026))
    if opening:
        start, end = y + (top - y) * 0.256, y + (top - y) * 0.732
        a, b = off + 0.241, off + 0.052
        l, r = l + 0.054, r - 0.054
        f.quad(
            (l, a, start),
            (r, a, start),
            (r, b, end),
            (l, b, end),
            0x4E6573,
            "window",
            (0x314454, 0x314454, 0x788E9B, 0x788E9B),
        )
        f.panel((l + r) / 2, a + 0.006, start - 0.027, r - l + 0.043, 0.061, INK, "metal", 0x92A2A2)
        for x in (l, r):
            f.mesh("metal").tri(f.p(x, a, start), f.p(x, b, end), f.p(x, b, start), 0x20282F)


def grid(f, width, bays, levels, *, light_top=False, seed=0, detail=True):
    """Deep square-cut sandstone lattice, narrow shadow slots and white attic."""
    step = width / bays
    thick = min(0.44, 0.242 * step)
    back = -0.545 if detail else -0.255
    for j in range(levels):
        white = light_top and j == levels - 1
        stone = SNOW if white else SAND
        y = BASE + j * PITCH
        top = y + PITCH
        low = y + (0.51 if white else 1.075)
        ledge(f, 0.0, width, back, 0.0, y, y + 0.29, stone)
        if white:
            ledge(f, 0.0, width, back, 0.0, y + 0.29, low, stone)
        else:
            # The pierced spandrel is a real recess, not another row of windows.
            f.panel(width / 2, back, y + 0.29, width, 0.535, 0x846D58, upper=0x453F3C)
            ledge(f, 0.0, width, back, -0.017, y + 0.825, low, stone)
        for k in range(bays):
            a = k * step + (thick if k == 0 else thick / 2)
            b = (k + 1) * step - (thick if k == bays - 1 else thick / 2)
            key = seed + 31 * k + 17 * j
            sash(f, a, b, back, low, top, key, opening=detail and key % 19 == 4)
    for start, finish, stone in (
        (0, levels - int(light_top), SAND),
        (levels - 1, levels, SNOW) if light_top else (0, 0, SNOW),
    ):
        if finish <= start:
            continue
        low, top = BASE + start * PITCH, BASE + finish * PITCH
        for k in range(bays + 1):
            mid = min(width - thick / 2, max(thick / 2, k * step))
            out = 0.047 if k % 5 == 0 else 0.019
            shade = tint(stone, 0.954 + 0.012 * ((k * 7 + seed) % 6))
            sides(f, mid - thick / 2, mid + thick / 2, back, out, low, top, tint(shade, 0.75))
            for j in range(start, finish):
                y = BASE + j * PITCH
                cladding(f, mid - thick / 2, mid + thick / 2, out, y, y + PITCH, tint(shade, 1.12))
            f.tiletop(mid, (out + back) / 2, top, thick, out - back, shade)
    y = BASE + levels * PITCH
    ledge(f, 0.0, width, back, 0.017, y, y + 0.84, SNOW if light_top else SAND)


def punched(f, width, bays, levels, *, first=0, pale=True, margin=0.68, seed=0):
    """Quieter light limestone return with deeply punched vertical slots."""
    span = (width - 2 * margin) / bays
    w = min(1.18, span * 0.56)
    material = 0xFFFEFD if pale else 0xE7CDA8
    for j in range(first, levels):
        y, top = BASE + j * PITCH, BASE + (j + 1) * PITCH
        low, head = y + 0.76, top - 0.375
        cladding(f, 0.0, width, 0.0, y, low, material)
        cladding(f, 0.0, width, 0.0, head, top, material)
        last = 0.0
        for k in range(bays):
            x = margin + (k + 0.5) * span
            l, r = x - w / 2, x + w / 2
            cladding(f, last, l, 0.0, low, head, material)
            # Reveal normals point into each opening.
            sides(f, l, r, 0.0, -0.224, low, head, 0xA09D91)
            f.tiletop(x, -0.112, low, w, 0.224, 0xC8C5BC)
            f.tiletop(x, -0.112, head, w, 0.224, 0x786F65, down=True)
            key = j * 19 + k * 41 + seed
            sash(f, l, r, -0.224, low, head, key, key % 29 == 8)
            last = r
        cladding(f, last, width, 0.0, low, head, material)
    cladding(f, 0.0, width, 0.0, BASE + levels * PITCH, BASE + levels * PITCH + 0.84, material)


def arcade(f, width, bays, skip=0):
    """Low glazed base on the less visible perimeter, behind paired columns."""
    step = width / bays
    for k in range(skip, bays):
        a, b = k * step, (k + 1) * step
        cladding(f, a, b, -0.11, -0.08, 1.12, 0xA7A398)
        if k % 6 == 2:
            cladding(f, a, b, -0.11, 1.12, BASE, 0xE0D7C8)
        else:
            for n in range(3):
                l = a + n * step / 3.0
                glass(f, l, l + step / 3, -0.108, 1.12, 4.74, 0x46535A)
                f.panel(l, -0.062, 1.12, 0.063, 3.62, INK)
            f.panel((a + b) / 2, -0.065, 3.62, step, 0.089, 0x495256)
            cladding(f, a, b, -0.11, 4.74, BASE, 0xE7DFD3)
        f.box(a + 0.205, -0.115, -0.08, 0.41, 0.235, BASE + 0.08, 0xCAC2B4)
    f.box(width - 0.21, -0.115, -0.08, 0.42, 0.235, BASE + 0.08, 0xCAC2B4)


def balustrade(f, width, y, count, height=1.01):
    """Toughened glass roof balustrade, with narrow metal posts."""
    bay = width / count
    for j in range(count):
        x = (j + 0.5) * bay
        f.panel(x, 0.0, y + 0.11, bay - 0.046, height - 0.13, 0x7FA2AE, "glass", 0xC1DAE1)
    for j in range(count + 1):
        f.box(j * bay, 0.0, y, 0.035, 0.042, height, STEEL, "metal")
    f.box(width / 2, 0.0, y + height, width + 0.055, 0.054, 0.044, 0xB5C3C5, "metal")


def terrace(f, start, end, levels, deck, rng):
    """A planted reading terrace and its recessed glazed access bay."""
    span, width = start - end, SOUTH - COURT
    outer = f.at(SOUTH, start, pi / 2)
    inner = f.at(COURT, end, -pi / 2)
    grid(outer, span, max(4, round(span / 1.66)), levels, seed=levels + 22)
    punched(inner, span, max(3, round(span / 2.12)), levels, seed=levels + 31)
    f.tiletop((SOUTH + COURT) / 2, (start + end) / 2, deck, width, span, 0xB6A896)
    bed = f.mesh("grass")
    bed.floor(rect(COURT + 0.18, SOUTH - 0.18, end + 0.20, start - 0.20), deck + 0.014, 0xB5BC78, 4.0)
    apron = Polygon(
        [
            plan(COURT + u, start - v)
            for u, v in (
                (0.67, 1.17),
                (3.0, 0.64),
                (8.55, 0.93),
                (width - 0.74, 3.34),
                (width - 1.0, span - 2.35),
                (6.67, span - 0.38),
                (2.24, span - 0.39),
                (0.73, 4.35),
            )
        ]
    )
    f.mesh("slabs").floor(apron, deck + 0.028, 0xE7D0B3, 3.22)
    f.box(COURT + 2.04, start - 3.81, deck + 0.02, 2.13, 0.46, 0.37, 0x977754)
    f.box(COURT + 2.04, start - 3.81, deck + 0.37, 2.23, 0.52, 0.078, 0xC09566)
    for j in range(8):
        x, z = plan(COURT + 0.78 + 1.35 * j, start - 0.58 if j % 3 else end + 1.52)
        f.pack.place("shrub", x, deck + 0.047, z, rng.random() * tau, 0.59, 0.53, 0.59)
    lip = SNOW if levels == 5 else 0xD7B689
    f.box((SOUTH + COURT) / 2, start - 0.14, deck, width, 0.29, 0.17, lip)
    f.box(COURT + 0.14, (start + end) / 2, deck, 0.29, span, 0.17, lip)
    f.box(SOUTH - 0.14, (start + end) / 2, deck, 0.29, span, 0.17, lip)
    for edge, length in (
        (f.at(COURT, start - 0.21), width),
        (outer.at(0.0, -0.17), span),
        (inner.at(0.0, -0.17), span),
    ):
        balustrade(edge, length, deck + 0.16, ceil(length / 1.65))
    # Each stair-step in the skyline has a shadowed glass wall with a
    # white surround. At the last deck the wall closes the eastern end.
    if levels >= 5:
        return
    g = f.at(COURT, end)
    for j in range(8):
        l, r = j * width / 8, (j + 1) * width / 8
        glass(g, l, r, 0.039, deck, deck + PITCH, 0x485F68)
        g.panel(l, 0.099, deck, 0.063, PITCH, 0x323F46)
    g.panel(width / 2, 0.081, deck + 2.36, width, 0.076, 0x354144)
    g.box(width / 2, 0.52, deck + PITCH - 0.42, width + 0.02, 1.24, 0.42, SNOW)
    for k in (0.225, width - 0.225):
        g.box(k, 0.52, deck, 0.45, 1.24, PITCH - 0.39, SNOW)


def rooftop(f):
    """The L-shaped upper roof, plant rooms, shared pipeway and fan bank."""
    roof = unary_union([rect(NORTH, 0.0, BACK, 0.0), rect(0.0, COURT, BACK, RETURN)])
    stone_deck(f, NORTH, 0.0, BACK, 0.0, HEIGHT - 0.22, 0xDED4CA)
    stone_deck(f, 0.0, COURT, BACK, RETURN, HEIGHT - 0.22, 0xDED4CA)
    curb = roof.difference(roof.buffer(-0.245, join_style="mitre"))
    f.mesh("solid").walls(curb, HEIGHT - 0.245, HEIGHT, SNOW)
    f.mesh("solid").floor(curb, HEIGHT, 0xE7E4D9)
    for u, d, w, depth in ((-14.16, -22.61, 8.0, 14.6), (10.35, -50.74, 9.28, 7.35)):
        f.box(u, d, HEIGHT - 0.24, w, depth, 2.55, 0xDFD7CA)
        f.box(u, d, HEIGHT + 2.30, w + 0.34, depth + 0.33, 0.145, 0xECE8DE)
        f.box(u, d, HEIGHT + 2.44, w - 0.32, depth - 0.32, 0.081, 0x9E9C98)
        for j in range(6):
            f.panel(u, d + depth / 2 + 0.018, HEIGHT + 0.33 + 0.182 * j, w * 0.59, 0.116, 0x606469)
    for j in range(12):
        u, d = -5.86, -5.1 - j * 1.77
        f.box(u, d, HEIGHT - 0.23, 2.06, 1.49, 1.24, 0x9CAAA8)
        f.box(u, d, HEIGHT + 0.97, 2.13, 1.56, 0.098, 0xE1E0D8)
        for du in (-0.49, 0.49):
            p = plan(u + du, d)
            f.mesh("metal").rod(pair(p, HEIGHT + 1.058), pair(p, HEIGHT + 1.117), 0.405, INK, sides=9)
    for k in range(3):
        u, d = -3.27 - 0.36 * k, -44.8 - 0.36 * k
        f.box(u, (d - 4.1) / 2, HEIGHT + 0.053, 0.27, -d - 4.1, 0.28, STEEL, "metal")
        f.box((u + 10.4) / 2, d, HEIGHT + 0.042, 10.4 - u, 0.271, 0.27, STEEL, "metal")


def wings(f):
    """Orient all returns and corners using the same west-facing frame."""
    west = f.at(NORTH, 0.0)
    arcade(west, -NORTH - 5.2, 4)
    cladding(west, 0.0, 1.36, 0.0, BASE, HEIGHT, 0xFDFDFA)
    for j in range(7):
        y = BASE + j * PITCH
        glass(west, 1.36, 4.06, -0.015, y, y + PITCH, 0x426276)
        west.panel(2.71, 0.014, y, 2.69, 0.17, INK, "metal")
        west.panel(2.71, 0.014, y, 0.068, PITCH, 0x454C4E, "metal")
    cladding(west, 1.36, 4.06, 0.0, HEIGHT - 0.84, HEIGHT)
    grid(west.at(4.06, 0.0), -NORTH - 4.06, 10, 7, light_top=True, seed=2)
    grid(f.at(0.0, 0.0, pi / 2), -RETURN, 23, 7, light_top=True, seed=5)
    punched(f.at(0.0, RETURN), COURT, 7, 7, first=1, margin=1.64, seed=11)
    north = f.at(NORTH, BACK, -pi / 2)
    east = f.at(COURT, BACK, pi)
    for face, width, columns in ((north, -BACK, 26), (east, COURT - NORTH, 17)):
        arcade(face, width, round(width / 4.3))
        punched(face, width, columns, 7, seed=13)
    # The stepped wing rises eastward in five independent roof gardens.
    stops = (-6.84, -15.24, -23.64, -32.04, -40.44, BACK)
    rng = Random(1114839562)
    arcade(f.at(SOUTH, stops[0], pi / 2), stops[0] - BACK, 12)
    arcade(f.at(SOUTH, BACK, pi), SOUTH - COURT, 3)
    for levels, (start, end) in enumerate(pairwise(stops), 1):
        terrace(f, start, end, levels, BASE + levels * PITCH + 0.84, rng)
        if levels == 1:
            face = f.at(COURT, start)
            for j in range(8):
                span = (SOUTH - COURT) / 8
                glass(face, j * span, (j + 1) * span, 0.0, BASE, BASE + PITCH, 0x657F8A)
                face.box(j * span, 0.045, BASE, 0.087, 0.127, PITCH, STEEL, "metal")
            face.box((SOUTH - COURT) / 2, 0.056, BASE + PITCH, SOUTH - COURT, 0.16, 0.84, SNOW)
    punched(f.at(SOUTH, BACK, pi), SOUTH - COURT, 5, 5, pale=False, seed=15)
    # Only the two upper floors of the eastern block rise completely
    # above the southern terraces. The lower step exposes one extra bay.
    for start, end, first in ((RETURN, stops[-2], 4), (stops[-2], BACK, 5)):
        depth = start - end
        punched(f.at(COURT, start, pi / 2), depth, round(depth / 2.13), 7, first=first)
    rooftop(f)


def garden_roof(f):
    """A second garden sits one floor above the low skylit entrance hall."""
    end = -13.35
    y = BASE + PITCH + 0.84
    g = f.at(0.0, end)
    f.mesh("slabs").floor(rect(0.0, COURT, RETURN, end), y, 0xE2CDB1, 4.26)
    f.mesh("grass").floor(rect(0.21, COURT - 0.21, RETURN + 0.15, end - 0.18), y + 0.017, 0x9CA065, 3.2)
    paved = Point(plan(8.53, -24.56)).buffer(8.04, quad_segs=2)
    f.mesh("slabs").floor(paved, y + 0.035, 0xDAC1A6, 3.6)
    for j in range(6):
        u, d = 8.53 + 4.87 * cos(j * pi / 3), -24.56 + 4.87 * sin(j * pi / 3)
        f.at(u, d, pi / 2 - j * pi / 3).box(0.0, 0.0, y + 0.024, 2.12, 0.53, 0.45, 0xA9794E)
    for j in range(23):
        u = 0.86 if j % 2 else COURT - 0.86
        x, z = plan(u, RETURN + 1.43 + (j // 2) * 1.87)
        f.pack.place("shrub", x, y + 0.011, z, j * 1.63, 0.94, 0.82, 0.91)
    for j in range(10):
        glass(g, j * 1.72, (j + 1) * 1.72, 0.0, COPING, y - 0.35, 0x546975)
        g.panel(j * 1.72, 0.04, COPING, 0.08, y - COPING - 0.35, INK)
    g.box(COURT / 2, 0.63, y - 0.36, COURT, 1.32, 0.36, 0xDBD7C9)
    balustrade(g.at(0.0, 0.87), COURT, y, 11)
    # Two rows of four pyramidal rooflights at the west end of the court.
    for a in (0, 1):
        for j in range(4):
            u, d = 5.31 + 1.84 * j, -6.97 - 1.84 * a
            f.box(u, d, COPING, 1.84, 1.84, 0.27, 0x56656B)
            top = f.p(u, d, COPING + 0.85)
            corners = [
                f.p(u + dx, d + dz, COPING + 0.27)
                for dx, dz in (
                    (-0.91, 0.91),
                    (0.91, 0.91),
                    (0.91, -0.91),
                    (-0.91, -0.91),
                    (-0.91, 0.91),
                )
            ]
            for p, q in pairwise(corners):
                f.mesh("metal").tri(p, q, top, 0x89A9B6)
                f.mesh("metal").rod(p, top, 0.026, 0xC0C5C3, sides=4, cap=False)


def building_name(f):
    """Shallow steel letters on the stone pier, visibly raised at close range."""
    from fontTools.ttLib import TTFont
    from east_arch import glyph, relief

    fonts = Path("C:/Windows/Fonts")
    face = next(
        p for name in ("simkai.ttf", "STKAITI.TTF", "msyhbd.ttc") if (p := fonts / name).exists()
    )
    with TTFont(face, fontNumber=0, lazy=True) as font:
        for k, ch in enumerate(NAME):

            def at(x, y, depth):
                return f.p(-2.95 + 1.12 * k + x, 2.188 + depth, 3.52 + y)

            shape = glyph(font, ch, 0.77, 0.68, 0.004)
            relief(f.mesh("metal"), shape, at, -0.018, 0.066, 0xE2DFD0, 0x51565A, False)


def entrance(f):
    """Glass vestibule with visible ceiling, jambs, door tracks and display."""
    l, r, d = 1.11, 23.61, -0.46
    # The doors are closed. Behind them the lighting and second glazing line
    # give depth when approaching the landing, without adding a playable room.
    rear = d - 4.17
    f.tiletop((l + r) / 2, (d + rear) / 2, LANDING, r - l, d - rear, 0x90877E)
    f.tiletop((l + r) / 2, (d + rear) / 2, SILL, r - l, d - rear, 0x666460, down=True)
    sides(f, l, r, d, rear, LANDING, SILL, 0x827963)
    for h in (0.0, 1.07, 2.14):
        for u in (5.38, 8.52, 11.64, 17.82, 20.91):
            f.tiletop(u, d - 0.79 - h, SILL - 0.024, 1.51, 0.082, 0xFFEFCD, "glow", down=True)
    for u in (3.46, 12.88, 17.55, 22.1):
        f.box(u, d - 2.53, LANDING, 0.61, 0.51, SILL - LANDING, 0xAB9478)
    for i in range(20):
        x = l + (r - l) * (i + 0.5) / 20.0
        f.panel(x, rear, LANDING, (r - l) / 20.0, SILL - LANDING, 0x223038, upper=0x5A6B70)
        f.panel(x - 0.53, rear + 0.032, LANDING, 0.071, SILL - LANDING, 0x1D272B)
        f.panel(x, rear + 0.04, LANDING + 2.44, (r - l) / 20.0, 0.09, 0x857F73)
        if i in (3, 9, 14, 17):
            f.panel(x, rear + 0.054, LANDING + 0.82, 0.77, 1.63, 0xAD9472)
    for a, b, count in ((l, 6.41, 5), (6.41, 10.63, 4), (10.63, r, 12)):
        door = a == 6.41
        bay = (b - a) / count
        for j in range(count):
            u = a + bay * j
            centre = u + bay / 2
            f.panel(
                centre, d, LANDING, bay - 0.039, 2.51, 0x577281 if door else 0x658692, "glass", 0x99AFB9
            )
            glass(f, u + 0.017, u + bay - 0.017, d, LANDING + 2.49, SILL, 0x394A56)
            f.box(
                u,
                d + 0.031,
                LANDING,
                0.047 if door else 0.078,
                0.105,
                SILL - LANDING,
                0x8D9393 if door else 0x303839,
                "metal",
            )
            if u < 18.7:
                print_panel(
                    f, u + 0.034, u + bay - 0.034, d + 0.067, LANDING + 1.01, LANDING + 1.147, FROST
                )
            else:
                for k in range(6):
                    f.panel(
                        u + (k + 0.5) * bay / 6,
                        d - 0.93,
                        LANDING,
                        bay / 6,
                        2.42,
                        0xAAA591 if (k + j) % 2 else 0x706D61,
                        upper=0x9B967D,
                    )
        f.box((a + b) / 2, d + 0.027, LANDING, b - a, 0.115, 0.101, 0x667277, "metal")
        f.box((a + b) / 2, d + 0.027, LANDING + 2.427, b - a, 0.121, 0.105, 0x464C4F, "metal")
    f.box(DOOR, d + 0.102, LANDING + 2.425, 4.51, 0.227, 0.142, 0x9B9992, "metal")
    f.box(DOOR, d + 0.241, LANDING + 2.428, 0.26, 0.088, 0.085, 0x283638)
    f.box(DOOR, d + 0.295, LANDING + 2.46, 0.055, 0.018, 0.019, 0x67C0A3, "glow")
    for x in (DOOR - 2.12, DOOR + 2.12):
        f.box(x, d + 0.118, LANDING, 0.12, 0.15, 2.487, 0x868984, "metal")
        f.box(x, d + 0.24, LANDING + 1.12, 0.211, 0.102, 0.36, 0x172A31)
        f.panel(x, d + 0.297, LANDING + 1.17, 0.16, 0.21, 0x405967, upper=0x6E9CAB)
    f.box(DOOR, d + 0.131, 4.118, 7.88, 0.169, 0.759, 0x241D1B)
    print_panel(f, DOOR - 3.86, DOOR + 3.86, d + 0.225, 4.175, 4.82, BANNER)
    for side in (-1, 1):
        centre = DOOR + side * 4.47
        for j in range(5):
            u = centre + (j - 2) * 0.678
            for dx in (-0.201, 0.201):
                f.box(u + dx, 0.29, LANDING, 0.029, 0.036, 0.84, INK, "metal")
                f.box(u + dx, 0.29, LANDING, 0.064, 0.384, 0.042, INK, "metal")
            f.box(u, 0.29, LANDING + 0.47, 0.662, 0.067, 1.185, 0x792421)
            print_panel(
                f,
                u - 0.312,
                u + 0.312,
                0.332,
                LANDING + 0.494,
                LANDING + 1.633,
                NOTICE[(j + (side + 1)) % 3],
            )
    # Two cheeks close the otherwise open joint under the glazing.
    f.box(-2.05, 0.79, -0.05, 6.32, 2.756, SILL + 0.05, 0xC7BAA6)
    cladding(f, -5.21, 1.11, 2.177, -0.01, SILL)
    print_panel(f.at(1.119, 2.12, pi / 2), 0.035, 2.538, 0.0, 2.34, 4.59, BULLETIN)
    building_name(f)
    f.box(24.195, 0.79, -0.05, 1.17, 2.749, SILL + 0.05, 0xC6BCAC)
    cladding(f, 23.61, 24.78, 2.177, -0.01, SILL)
    # Continue the smaller wing to the north face of the stepped block.
    f.box(24.691, -3.66, -0.07, 0.16, 6.45, SILL + 0.07, 0xC8BAA5)
    cladding(f.at(24.785, -0.4, pi / 2), 0.0, 6.47, 0.0, -0.03, SILL)
    g = f.at(24.78, -6.84)
    cladding(g, 0.0, SOUTH - 24.78, 0.0, -0.09, BASE)
    # Full soffit, recessed downlights, horizontal joints and a drip edge.
    f.box(9.785, 0.865, SILL, 30.0, 2.653, COPING - SILL, 0xC4B8A6)
    stone_deck(f, 0.0, COURT, -13.35, -0.453, COPING, 0xDBD6C9)
    stone_deck(f, COURT, 24.78, -6.84, -0.453, COPING, 0xDBD6C9)
    f.box(24.68, -3.62, SILL, 0.202, 6.42, COPING - SILL, 0xCEC1AB)
    for k in range(22):
        u = 1.14 + k * 1.063
        f.tiletop(u, 0.864, SILL - 0.005, 0.012, 2.63, 0x706961, down=True)
        if k % 2 == 1:
            f.tiletop(u, 1.17, SILL - 0.011, 0.148, 0.147, 0x463E37, down=True)
            f.tiletop(u, 1.17, SILL - 0.017, 0.098, 0.097, 0xFFEDCE, "glow", down=True)
    for v in (0.31, 1.36):
        f.tiletop(12.37, v, SILL - 0.006, 22.5, 0.013, 0x6D655C, down=True)
    cladding(f, -5.21, 3.12, 2.205, SILL, COPING, 0xF9F3EB)
    cladding(f, 15.64, 24.78, 2.205, SILL, COPING, 0xF9F3EB)
    print_panel(f, 3.12, 15.64, 2.205, SILL + 0.03, COPING - 0.036, SIGN)
    f.box(9.785, 2.203, COPING - 0.035, 30.02, 0.067, 0.048, 0xE8DFCB)
    f.box(9.785, 2.212, SILL - 0.013, 30.02, 0.051, 0.046, 0x7F7363)
    f.box(19.3, -1.48, COPING + 0.93, 7.92, 2.88, 0.154, 0xDDD5C5)
    for u in (15.6, 23.0):
        f.box(u, -1.43, COPING, 0.16, 0.16, 0.95, 0x8B9090, "metal")
    balustrade(f.at(15.36, -0.12), 7.89, COPING + 1.077, 6, 0.73)


def handrail(f, a, b):
    """Uprights with square shoes, two rails and glass held in small clips."""
    x, d, y = a
    du, dv, dh = (q - p for p, q in zip(a, b))
    n = max(1, ceil(dist(a[:2], b[:2]) / 1.427))
    steel = f.mesh("metal")

    def at(t, h):
        return f.p(x + t * du, d + t * dv, y + t * dh + h)

    for j in range(n + 1):
        u, v, h = x + j * du / n, d + j * dv / n, y + j * dh / n
        f.box(u, v, h - 0.04, 0.053, 0.056, 1.082, BRONZE, "metal")
        f.box(u, v, h - 0.013, 0.1, 0.10, 0.091, 0x73462F, "metal")
        if j == n:
            continue
        p, q = (j + 0.031) / n, (j + 0.969) / n
        f.mesh("glass").quad(at(p, 0.14), at(q, 0.14), at(q, 0.98), at(p, 0.98), 0xB7C7BF)
        for high in (0.26, 0.835):
            f.box(u, v, h + high, 0.112, 0.092, 0.037, 0x705841, "metal")
    for h, rad, col in ((0.122, 0.016, 0x86482E), (1.027, 0.037, BRONZE), (1.05, 0.018, 0xE4A05B)):
        steel.rod(at(0.0, h), at(1.0, h), rad, col, sides=6, cap=False)


def approach(f, data, add):
    """Eight walkable risers and a straight ramp from the Mingde end."""
    steps = data.setdefault("steps", [])
    centre, width = (STAIR_L + STAIR_R) / 2.0, STAIR_R - STAIR_L
    rise = (LANDING - GROUND) / COUNT
    foot = EDGE + COUNT * RUN
    # Individual nosings and a cap on the final landing share one level.
    for j in range(COUNT):
        back, front = foot - (j + 1) * RUN, foot - j * RUN
        top = GROUND + (j + 1) * rise
        cladding(f, STAIR_L, STAIR_R, front, top - rise, top, 0xB7B4B0)
        f.panel(centre, front + 0.003, top - 0.027, width, 0.027, 0x928A82, upper=0xD0C9BE)
        stone_deck(f, STAIR_L, STAIR_R, back, front, top, 0xD9D3CE)
        for v in (0.047, 0.092):
            f.tiletop(centre, front - v, top + 0.003, width - 0.134, 0.018, 0x746E64)
        for k in range(5 + j % 2):
            u = STAIR_L + width * (k + 1 - 0.5 * (j % 2)) / 6.0
            f.tiletop(u, front - 0.22, top + 0.003, 0.012, 0.21, 0x8E8377)
            f.panel(u, front + 0.004, top - rise, 0.012, rise, 0x7E756A)
        sides(f, STAIR_L, STAIR_R, back, front, -0.005, top, 0xA89A87)
        steps.append(
            [outline(rect(STAIR_L, STAIR_R, back - 0.003, front + 0.003)), round(top + 0.005, 4)]
        )
    for u in (STAIR_L, STAIR_R):
        handrail(f, (u, foot, GROUND + 0.115), (u, EDGE, LANDING))
        add(rect(u - 0.062, u + 0.062, EDGE - 0.06, foot + 0.063), LANDING + 1.06)
    deck = unary_union([rect(1.10, 23.63, -0.46, EDGE), rect(STAIR_R, RAMP_L, EDGE, RAMP_OUT)])
    stone_deck(f, 1.10, 23.63, -0.46, EDGE, LANDING, 0xE5DED1)
    stone_deck(f, STAIR_R, RAMP_L, EDGE, RAMP_OUT, LANDING, 0xE5DED1)
    f.quad(
        (STAIR_R, EDGE, 0.0),
        (STAIR_R, RAMP_OUT, 0.0),
        (STAIR_R, RAMP_OUT, LANDING),
        (STAIR_R, EDGE, LANDING),
        0xA99F91,
    )
    steps.append([outline(deck.buffer(0.004, join_style="mitre")), LANDING + 0.005])
    for l, r in ((1.09, STAIR_L), (RAMP_L, 23.67)):
        cladding(f, l, r, EDGE, 0.0, LANDING, 0xE0D9C8)
        handrail(f, (l, EDGE, LANDING), (r, EDGE, LANDING))
    handrail(f, (23.61, EDGE, LANDING), (23.61, -0.34, LANDING))
    add(rect(RAMP_L - 0.063, 23.71, EDGE - 0.063, EDGE + 0.063), LANDING + 1.06)
    add(rect(23.55, 23.68, -0.46, EDGE + 0.063), LANDING + 1.06)
    f.box(24.19, 1.92, -0.05, 1.175, 0.842, LANDING + 0.05, 0xC3B9A6)
    cladding(f, STAIR_R, RAMP_L, RAMP_OUT, 0.0, LANDING)
    handrail(f, (STAIR_R, RAMP_OUT, LANDING), (RAMP_L, RAMP_OUT, LANDING))
    add(rect(STAIR_R - 0.05, RAMP_L + 0.06, RAMP_OUT - 0.065, RAMP_OUT + 0.065), LANDING + 1.06)
    # The slope meets a square turning platform at the top. Use the same
    # plan and rise for its side cheeks, tread surface and NL13 profile.
    mid = (EDGE + RAMP_OUT) / 2.0
    length = RAMP_R - RAMP_L

    def h(u):
        return LANDING + (GROUND - LANDING) * (u - RAMP_L) / length

    q = rect(RAMP_L, RAMP_R, EDGE, RAMP_OUT)
    mesh = f.mesh("slabs")
    low = len(mesh.p) // 3
    mesh.floor(q, 0.0, 0xE7E4D8, 3.65, fn=lambda x, z: h(local(x, z)[0]))
    slope = (LANDING - GROUND) / length
    normal = np.array([slope * cos(YAW), 1.0, slope * sin(YAW)])
    np.frombuffer(mesh.n, np.float32).reshape(-1, 3)[low:] = normal / np.linalg.norm(normal)
    data.setdefault("siteFloors", []).append(
        [
            round(v, 5)
            for v in (
                *plan(RAMP_L, mid),
                LANDING + 0.005,
                *plan(RAMP_R, mid),
                GROUND + 0.005,
                RAMP_OUT - EDGE,
            )
        ]
    )
    for d in (EDGE, RAMP_OUT):
        a, b = (RAMP_L, RAMP_R) if d == RAMP_OUT else (RAMP_R, RAMP_L)
        f.quad((a, d, 0.0), (b, d, 0.0), (b, d, h(b)), (a, d, h(a)), 0xBCB19A)
        first = RAMP_L if d == RAMP_OUT else 23.61
        handrail(f, (first, d, h(first)), (RAMP_R, d, GROUND))
        for i in range(ceil(RAMP_R - first)):
            l, r = first + i, min(first + i + 1, RAMP_R)
            add(rect(l, r, d - 0.06, d + 0.06), h(l) + 1.07)


def winter_plane(m):
    """A mature plane tree with pollarded forks and dry seed clusters."""
    rng = Random(121902)
    name = "planeOufang"
    bark, far = m.prefab(name, "bark"), m.prefab(name, "bark", 1)
    bud = m.prefab(name, "solid")
    points = [
        (0.0, -0.11, 0.0),
        (0.032, 0.42, 0.02),
        (0.086, 1.65, -0.04),
        (0.235, 3.28, 0.018),
        (0.39, 4.12, -0.067),
        (0.60, 4.96, -0.087),
    ]
    radii = (0.497, 0.383, 0.321, 0.305, 0.352, 0.227)

    def branch(path, sizes, n, colour):
        # Shared, tilted rings avoid daylight cracks at each crook of the trunk.
        u = (1.0, 0.0, 0.0)
        height = 0.0
        for k, (p, radius) in enumerate(zip(path, sizes)):
            axis = norm(sub(path[min(k + 1, len(path) - 1)], path[max(0, k - 1)]))
            v = norm(cross(axis, u))
            u = cross(v, axis)
            if k:
                height += dist(path[k - 1], p)
            base = len(bark.p) // 3
            for j in range(n + 1):
                angle = tau * j / n
                normal = plus(mul(u, cos(angle)), mul(v, sin(angle)))
                bark.vert(plus(p, mul(normal, radius)), normal, (j / n, height / 1.94), colour)
                if k and j < n:
                    i = base + j - n - 1
                    bark.i.extend((i, i + 1, i + n + 2, i, i + n + 2, i + n + 1))

    branch(points, radii, 11, 0xEFE0C2)
    far.rod(points[0], points[-1], 0.384, 0xC4BBA7, 0.223, 6, False)

    def grow(p, direction, span, up):
        return p[0] + span * cos(direction), p[1] + up, p[2] + span * sin(direction)

    def twig(p, angle, length, r, level):
        top = p
        for j in range(3):
            a = angle + rng.uniform(-0.4, 0.4)
            tip = grow(top, a, length * rng.uniform(0.22, 0.34), length * rng.uniform(0.13, 0.39))
            root = plus(top, mul(norm(sub(top, tip)), r * 0.50))
            bark.rod(
                root,
                tip,
                r * (1.0 - 0.26 * j),
                0xBBAC91,
                r * (0.74 - 0.26 * j),
                3 if not level else 5,
                False,
            )
            if level and j:
                fork = a + rng.uniform(0.59, 1.39) * (1 if j == 2 else -1)
                twig(tip, fork, length * rng.uniform(0.46, 0.77), r * 0.48, level - 1)
            elif not level:
                for side in (1, -1):
                    start = tip
                    t = a + side * rng.uniform(0.45, 1.25)
                    for n in range(2):
                        tip2 = grow(
                            start,
                            t + rng.uniform(-0.46, 0.46),
                            rng.uniform(0.17, 0.49),
                            rng.uniform(-0.19, 0.33),
                        )
                        bark.rod(start, tip2, 0.010 - 0.003 * n, 0xA39985, 0.007 - 0.004 * n, 3, False)
                        start = tip2
                if rng.random() > 0.37:
                    top = tip
                    continue
                drop = grow(tip, a, 0.027, -0.14)
                bud.rod(tip, drop, 0.005, 0x896441, 0.004, 3, False)
                seed = grow(drop, a, 0.005, -0.048)
                bud.rod(drop, seed, 0.026, 0x8A5A32, 0.024, 4, False)
                for k in range(3):
                    c = a + k * tau / 3
                    u = grow(tip, c, 0.156, -0.069)
                    v = grow(tip, c + 0.72, 0.09, -0.02)
                    bud.tri(tip, u, v, (0xA15F29, 0xB38439, 0x776D39)[k])
            top = tip
        return top

    for k in range(6):
        a = tau * k / 6 + rng.uniform(-0.27, 0.27)
        base = points[3 + k // 2]
        fork = grow(base, a, rng.uniform(0.85, 1.3), rng.uniform(1.28, 2.11))
        elbow = grow(fork, a + 0.26, rng.uniform(0.74, 1.15), rng.uniform(1.11, 2.29))
        branch((base, fork, elbow), (0.192, 0.143, 0.092), 8, 0xE5CFA9)
        tip = twig(elbow, a, 3.53, 0.085, 2)
        twig(elbow, a - 0.69, 2.73, 0.054, 2)
        twig(fork, a + 0.84, 2.95, 0.058, 2)
        far.rod(base, elbow, 0.199, 0xC5B699, 0.091, 4, False)
        far.rod(elbow, tip, 0.091, 0xADA092, 0.026, 3, False)
    return name


def trees(m, data):
    """Reseat only the five local stems, retaining all old tree table IDs."""
    transplants = [
        ((-1962.76, 121.90), (-6.66, 7.80), 0.96),
        ((-1958.87, 113.52), (-13.88, 7.54), 0.86),
        ((-1939.21, 134.96), (19.57, 8.77), 1.13),
        ((-1948.32, 131.97), (1.42, 8.07), 1.16),
        ((-1948.11, 141.06), (24.39, 7.36), 0.87),
    ]
    species = winter_plane(m)
    for j, (old, new, scale) in enumerate(transplants):
        (tree,) = (item for item in data["trees"] if dist(old, item[:2]) < 0.018)
        group, item = next(
            (key, entry)
            for key in ("plane0", "plane1", "osmanthus")
            for entry in m.instances[key]
            if dist(old, (entry[0], entry[2])) < 0.018
        )
        m.instances[group].remove(item)
        x, z = plan(*new)
        m.place(
            species,
            x,
            0.0,
            z,
            (YAW + (0.1 if j == 3 else pi if j == 2 else j * 1.63)),
            scale,
            scale * 1.08,
            scale,
        )
        tree[:] = [round(x, 2), round(z, 2), round(0.35 * scale, 2)]
    shrubs = m.instances["shrub"]

    def keep(p):
        u, d = local(p[0], p[2])
        return p[1] > 0.5 or not (0.0 < u < COURT and RETURN < d < 0.0)

    shrubs[:] = [p for p in shrubs if keep(p)]


def forecourt(f, data, drive, add):
    rng = Random(7134)
    beds = [rect(-16.25, 3.76, 5.18, 10.23), rect(12.91, 26.65, 5.19, 10.23)]
    walk = unary_union(
        [
            rect(-24.94, 31.0, 0.0, 17.2),
            rect(-25.29, -18.03, -3.91, 0.1),
            rect(-18.0, -5.13, -0.04, 0.15),
            rect(24.76, 31.0, -6.85, 4.31),
        ]
    )
    road = drive.intersection(rect(-34.0, 35.0, -10.0, 22.0)).buffer(0.016)
    forecourt = walk.difference(unary_union([*beds, road]))
    pavers = set_precision(forecourt, 1 / 1024)
    f.mesh("paving").floor(pavers, GROUND, 0xCEDFF8, 4.8)
    for d in (10.51, 16.92):
        f.tiletop(3.2, d, GROUND + 0.004, 53.53, 0.11, 0xA4967F)
    for u in (4.0, 12.61):
        f.tiletop(u, 7.88, GROUND + 0.004, 0.093, 5.51, 0x897C68)
    for i, (bed, l, r) in enumerate(zip(beds, (-16.25, 12.91), (3.76, 26.65))):
        inner = bed.buffer(-0.172, join_style="mitre")
        f.mesh("solid").walls(bed, 0.0, 0.237, 0xB7AC9D)
        f.mesh("solid").floor(bed.difference(inner), 0.237, 0xDDD6C9)
        f.mesh("grass").floor(inner, 0.222, 0x8B965E, 3.05)
        add(bed, 0.235)
        for k in range(round((r - l) * 3.5)):
            u = rng.uniform(l + 0.50, r - 0.50)
            d = rng.choice((5.84, 9.54)) + rng.uniform(-0.34, 0.34)
            x, z = plan(u, d)
            f.pack.place(
                "shrub", x, 0.214, z, rng.random() * tau, 0.65, 0.27 + rng.random() * 0.18, 0.51
            )
        for j in range(90):
            u, d = rng.uniform(l + 0.28, r - 0.28), rng.uniform(5.39, 10.54)
            y = 0.236 if d < 10.23 else 0.061
            f.at(u, d, rng.uniform(-pi, pi)).tiletop(
                0.0, 0.0, y, 0.093, 0.048, rng.choice((0x997240, 0xAB6B3C, 0xDBA85D))
            )
    # Layered garden boulder and the staked sapling beside the right ramp.
    stone = Point(plan(14.96, 8.31)).buffer(0.64, quad_segs=2)
    stone = rotate(scale(stone, 1.97, 0.95), YAW, use_radians=True)
    for k in range(5):
        g = stone.buffer(0.065 * k - 0.022 * k * k, join_style="mitre")
        f.mesh("cement").walls(g, 0.223 + 0.106 * k, 0.329 + 0.106 * k, 0xD8B58C)
        f.mesh("cement").floor(g, 0.329 + 0.106 * k, 0xD7B68C)
    add(stone, 0.76)
    for u in (14.85, 22.38):
        root = f.p(u, 6.13, 0.217)
        tree = f.mesh("bark")
        tree.rod(root, f.p(u + 0.08, 6.13, 4.29), 0.065, 0xB4A486, 0.027, 6, False)
        for k in range(6):
            a = k * pi / 3
            p = f.p(u + 0.04, 6.13, 2.43 + k * 0.257)
            q = f.p(u + 0.67 * cos(a), 6.13 + 0.67 * sin(a), 4.68 + k * 0.162)
            tree.rod(p, q, 0.028, 0xAD9774, 0.009, 4, False)
            if k % 2:
                t = f.p(u + 0.68 * cos(a), 6.13 + 0.68 * sin(a), 0.22)
                tree.rod(t, f.p(u, 6.13, 1.67), 0.035, 0x986E4E, sides=5, cap=False)
        add(rect(u - 0.12, u + 0.12, 6.01, 6.25), 3.75, 0.22)
    # Dark square lantern with warm, fluted faces. The two crossing strips
    # match the pedestrian way without an extra point light or lamp ID.
    u, d = LAMP
    f.box(u, d, 0.044, 0.36, 0.36, 0.247, 0x414344, "metal")
    f.box(u, d, 0.24, 0.246, 0.246, 3.18, 0x363739, "metal")
    f.box(u, d, 3.36, 0.392, 0.392, 1.84, 0x28272A, "metal")
    f.box(u, d, 5.19, 0.33, 0.33, 0.24, 0x222328, "metal")
    for j in range(4):
        face = f.at(u, d, j * pi / 2)
        for k in range(-2, 3):
            face.panel(k * 0.057, 0.198, 3.47, 0.027, 1.63, 0xD4C3A6, "glow")
        for k in (-1, 1):
            face.panel(k * 0.077, 0.125, 0.38, 0.023, 2.97, 0x9F9E95, "metal")
    # Sloping blue wayfinding marker, separate from the metal wall letters.
    g = f.at(-2.85, 4.43, -0.16)
    g.box(0.0, 0.0, GROUND, 0.98, 0.19, 1.94, 0x213951)
    g.box(0.0, 0.0, GROUND, 0.997, 0.225, 0.126, 0x64778B)
    print_panel(g, -0.478, 0.478, 0.101, 0.247, 1.97, DIRECTORY)
    add(rect(-3.388, -2.32, 4.21, 4.65), 2.01)
    trees(f.pack, data)


def bake(m, data, drive, slots):
    """Replace the existing nine trim entries and append new surveyed details."""
    (site,) = (b for b in data["buildings"] if b[3] == SITE)
    assert site[0] == NAME and abs(site[1] - HEIGHT) < 0.01
    assert len(slots) == len(set(slots)) == 9
    assert (
        max(
            abs(e - q)
            for p, target in zip(
                site[2],
                (
                    (NORTH, 0.0),
                    (0.0, 0.0),
                    (0.0, RETURN),
                    (COURT, RETURN),
                    (COURT, -6.84),
                    (SOUTH, -6.84),
                    (SOUTH, BACK),
                    (NORTH, BACK),
                ),
            )
            for e, q in zip(local(*p), target)
        )
        < 0.135
    )
    f = Face(m, X, Z, -YAW)
    trim = data["facadeSolids"]
    walls = data.setdefault("siteSolids", [])
    drive_near = drive.intersection(rect(-29.0, 38.0, -65.0, 30.0))

    def add(g, top, bottom=-0.08, index=None):
        assert g.is_valid and g.area > 0.002 and top > bottom
        assert drive_near.distance(g) > 0.018, ("Ou Fang driveway", g.bounds)
        entry = [outline(g), round(top, 4), round(bottom, 4)]
        if index is None:
            walls.append(entry)
        else:
            trim[slots[index]] = entry

    # The original U-shaped OSM perimeter remains the main collider. The
    # low glass hall fills its missing central podium. Leave the landing open.
    add(rect(-0.017, COURT + 0.025, RETURN - 0.025, -0.434), COPING, index=0)
    add(rect(COURT - 0.043, 24.78, -6.93, -0.434), COPING, index=1)
    add(rect(-5.21, 1.11, -0.58, 2.177), COPING, index=2)
    add(rect(-5.21, 24.78, -0.46, 2.205), COPING, SILL, index=3)
    add(rect(23.61, 24.78, -0.56, 2.34), COPING, index=4)
    add(rect(1.1, STAIR_L, EDGE - 0.065, EDGE + 0.065), LANDING + 1.06, index=5)
    for j, side in enumerate((-1, 1)):
        u = DOOR + side * 4.47
        add(rect(u - 1.68, u + 1.68, 0.123, 0.419), LANDING + 1.659, LANDING - 0.02, index=6 + j)
    u, d = LAMP
    add(rect(u - 0.18, u + 0.18, d - 0.18, d + 0.18), 5.43, index=8)
    add(rect(0.0, COURT, RETURN, -13.35), BASE + PITCH + 0.84, COPING - 0.016)
    wings(f)
    garden_roof(f)
    entrance(f)
    approach(f, data, add)
    forecourt(f, data, drive, add)
    print("Ou Fang west entrance, 8 storeys, 5 stepped roof gardens and a skylit court")
