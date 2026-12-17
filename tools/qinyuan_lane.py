"""Qinyuan Lane beside Fengyun Sports Ground.

The three footprints, existing entrances and east field fence are mapped
geometry. Finishes, decorative details and the ramp length are estimated from
the two views looking south. The entire texture sheet is procedural.
"""

from math import atan2, ceil, cos, dist, pi, sin, tau
from pathlib import Path
from random import Random

from shapely.geometry import LineString, Point, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

from feng_layout import DECK, EDGES, SITE as FIELD
from geometry import ROOT, xz
from street_detail import Face
import facade_skin

# The third footprint has no confirmed name or doorway in CommonsSites.
SITE = {"862952694": 13.74, "862952695": 13.88, "862952696": 13.74}
NEAR, MIDDLE, FAR = SITE
STREET = "971602094"
IVORY, RED, OXIDE = 0xF2E9D3, 0xB85540, 0x893D33
IRON, SILL, FRAME = 0x30373A, 0xA89E90, 0x344251
LIME = (4, 4, 1016, 1016)
BASE = (1028, 4, 1016, 504)
STREAK = (1028, 516, 1016, 504)
CONCRETE = (4, 1028, 1016, 1016)
PANE = (1028, 1028, 504, 504)
GRATE = (1540, 1028, 504, 120)
NOTICE = (1540, 1156, 504, 376)
LATTICE = (1028, 1540, 504, 504)
LOUVRE = (1540, 1540, 504, 504)


def texture(target):
    """Weathered paint, soot and runoff, with protected mip gutters."""
    import numpy as np
    from PIL import Image, ImageDraw

    rng = np.random.default_rng(219415)
    sheet = Image.new("RGB", (2048, 2048))

    def panel(cell, base, spread=1.0, runoff=0.0, damp=0.0):
        w, h = cell[2:]

        def cloud(a, b):
            grid = rng.normal(size=(b, a)).astype("f")
            return np.asarray(Image.fromarray(grid).resize((w, h), Image.Resampling.BICUBIC))

        y = np.linspace(0.0, 1.0, h)[:, None]
        v = 3.25 * cloud(w, h) + 2.9 * cloud(w // 4, h // 4) + 2.7 * cloud(w // 11, h // 11)
        v += 3.5 * cloud(17, 11) + 3.2 * cloud(7, 4)
        moss = cloud(24, 33) + 0.36 * cloud(83, 69) + 0.44 * cloud(6, 4)
        soot = np.maximum(0.0, 0.62 * cloud(157, 4) + 0.46 * cloud(65, 5) + 0.38 * cloud(26, 4))
        v -= 6.0 * np.maximum(0.0, moss - 1.0) ** 1.37
        v -= runoff * (0.4 + soot) * np.exp(-y * (5.41 + 1.48 * cloud(15, 3)))
        v -= damp * np.exp((y - 1.0) * 8.2) * (0.77 + 0.35 * moss + 0.7 * soot)
        v += rng.uniform(-0.6, 0.6)
        return Image.fromarray(
            np.clip(np.asarray(base) + spread * v[:, :, None], 0, 255).astype("uint8")
        )

    def paste(cell, art):
        x, y, w, h = cell
        assert art.size == (w, h)
        sheet.paste(
            Image.fromarray(np.pad(np.asarray(art), ((4, 4), (4, 4), (0, 0)), "edge")), (x - 4, y - 4)
        )

    paste(LIME, panel(LIME, (242, 237, 227), 0.76, 12.0, 5.0))
    paint = panel(BASE, (152, 64, 51), 1.1, 13.0, 33.0)
    brush = ImageDraw.Draw(paint)
    for _ in range(170):
        x = rng.random() * 1016
        y = 504 - rng.random() ** 2 * 43
        brush.ellipse((x, y, x + rng.random() * 6, y + rng.random() * 2), (154, 125, 99))
    paste(BASE, paint)
    paste(STREAK, panel(STREAK, (235, 230, 219), 1.15, 64.0, 4.0))
    wall = panel(CONCRETE, (193, 191, 175), 2.16, 53.0, 21.0)
    brush = ImageDraw.Draw(wall)
    for y in (197, 425, 651, 888):
        brush.line((0, y, 1016, y - 1), (135, 132, 125), 2)
        brush.line((0, y + 2, 1016, y + 1), (215, 205, 185))
    for _ in range(27):
        x = rng.random() * 1016
        y = rng.random() * 924
        for j in range(10):
            a = x + rng.uniform(-11.0, 9.0)
            b = y + rng.random() * 14
            brush.line((x, y, a, b), (108, 111, 101), 1)
            x, y = a, b
    paste(CONCRETE, wall)

    # Reflective glass with dark framing and the small upper tilt sash.
    for cell in (PANE, LATTICE, LOUVRE):
        im = panel(cell, (89, 111, 124), 0.39, 11.0, 19.0)
        g = ImageDraw.Draw(im)
        for j in range(3):
            l, r = ((19, 239), (264, 484), (19, 484))[j]
            a, b = (19, 167) if j == 2 else (189, 485)
            for y in range(a, b):
                slope = 1.0 - (y - a) / (b - a)
                colour = tuple(
                    round((c + 34 * slope) * (1.06 if j == 1 else 0.97))
                    for c in ((59, 83, 102) if j == 2 else (46, 60, 70))
                )
                g.line((l, y, r, y), colour)
            for k in range(5):
                t = rng.uniform(l, r - 4)
                g.line(
                    (t, a, t + (r - t) * 0.047, b),
                    (72, 94, 105) if rng.random() > 0.5 else (71, 87, 104),
                    1,
                )
            g.rectangle((l, a, r, b), outline=(27, 39, 41), width=8)
            g.line((l + 8, b - 8, r - 8, b - 8), (105, 112, 111), 2)
        g.rectangle((5, 4, 498, 499), outline=(41, 44, 45), width=16)
        g.rectangle((240, 184, 263, 486), fill=(42, 47, 48))
        g.rectangle((18, 167, 486, 189), fill=(38, 44, 45))
        if cell == LATTICE:
            for x in range(13, 504, 43):
                g.rectangle((x, 7, x + 5, 499), fill=(102, 103, 95))
                g.line((x, 7, x, 499), (189, 180, 165), 2)
            for y in (63, 132, 158, 348):
                g.rectangle((14, y, 493, y + 3), fill=(154, 154, 139))
        if cell == LOUVRE:
            for y in range(18, 163, 16):
                g.rectangle((18, y, 486, y + 13), fill=(66, 75, 77))
                g.rectangle((18, y, 486, y + 5), fill=(107, 114, 115))
        paste(cell, im)
    grate = panel(GRATE, (69, 65, 55), 1.13)
    g = ImageDraw.Draw(grate)
    for y in (11, 65):
        for x in range(9, 500, 20):
            g.rounded_rectangle(
                (x, y, x + 9, y + 43), radius=4, fill=(24, 24, 24), outline=(103, 95, 78), width=1
            )
    g.rectangle((1, 1, 502, 118), outline=(120, 110, 96), width=3)
    paste(GRATE, grate)
    # Pictograms only, without guessing the wording of the blue board.
    im = Image.new("RGB", NOTICE[2:], (43, 99, 133))
    g = ImageDraw.Draw(im)
    g.rectangle((8, 8, 495, 367), outline=(145, 186, 202), width=5)
    for x in (98, 252, 406):
        g.ellipse((x - 59, 34, x + 59, 152), fill=(240, 234, 213))
        for u in (-25, 25):
            g.ellipse((x + u - 10, 97, x + u + 10, 117), outline=IRON, width=5)
        g.line((x - 25, 106, x - 12, 78, x + 8, 106, x + 25, 106, x + 12, 69, x + 24, 69), IRON, 6)
        g.line((x - 39, 51, x + 37, 130), (166, 60, 46), 9)
    g.line((81, 219, 420, 219), (195, 225, 235), 9)
    g.line((163, 274, 341, 274), (163, 210, 219), 7)
    paste(NOTICE, im)
    sheet.save(target, quality=93, subsampling=0, optimize=True)


def _faces(g):
    ring = list(orient(g, sign=1).exterior.coords)
    for a, b in zip(ring, ring[1:]):
        angle = atan2(b[1] - a[1], b[0] - a[0])
        yield a, b, angle, dist(a, b)


def _portal(g):
    return max(_faces(g), key=lambda row: row[3] * (1.1 if row[1][0] < row[0][0] else 1.0))


def register(i, g, name, sign):
    # Called before facade_skin.paths. The two legacy F-approaches and
    # their sign anchors are on the south sides, away from the lane.
    if i == FAR:
        return
    a, b, angle, width = _portal(g)
    x, z = xz((a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, angle, 0.0, -0.67)
    sign(name, x, 4.71, z, min(8.0, width * 0.62), 1.03, angle + pi, "campus")


def _outline(poly):
    return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]


def _block(data, g, h, base=-0.07):
    data["siteSolids"].append([_outline(g), round(h, 4), round(base, 4)])


def _box(f, x, d, w, depth):
    return Polygon(
        [
            (a, c)
            for a, _, c in [
                f.p(x + u * w * 0.5, d + v * depth * 0.5, 0.0)
                for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))
            ]
        ]
    )


def _uv(cell):
    x, y, w, h = cell
    l, r, b, t = (
        (x + 0.5) / 2048,
        (x + w - 0.5) / 2048,
        1.0 - (y + h - 0.5) / 2048,
        1.0 - (y + 0.5) / 2048,
    )
    return l, b, r, b, r, t, l, t


def _panel(f, x, d, h, w, t, cell, ink=0xFFFFFF):
    f.mesh("qinyuan").quad(
        f.p(x - w / 2, d, h),
        f.p(x + w / 2, d, h),
        f.p(x + w / 2, d, h + t),
        f.p(x - w / 2, d, h + t),
        ink,
        _uv(cell),
    )


def _portal_trim(data, slots, f, i, name, body, width):
    # Every existing plinth, jamb, handle and sign keeps its array index.
    w = min(8.0, width * 0.62)
    trim = [[_outline(body.buffer(0.11, join_style="mitre")), 1.03, -0.1]]

    def box(x, d, h, length, height, depth, col):
        f.box(x, d, h - 0.5 * height, length, depth, height, col)
        low = h - height * 0.5
        trim.append(
            [
                _outline(_box(f, x, d, length, depth)),
                round(h + height * 0.5, 3),
                -0.1 if low < 0.04 else round(low, 3),
            ]
        )

    box(0.0, 0.22, 1.86, w, 3.75, 0.4, 0x37505C)
    box(0.0, 1.04, 3.96, w + 0.82, 0.33, 2.4, 0xDCD9CC)
    for j in (-1, 0, 1):
        box(j * w * 0.45, 0.48, 1.84, 0.16 if not j else 0.49, 3.8, 0.33, 0xB3B2AB)
    for j in (-1, 1):
        box(j * 0.23, 0.52, 1.54, 0.079, 1.1, 0.08, 0xE3BC76)
    if name:
        box(0.0, 0.5, 4.72, w + 0.5, 1.25, 0.3, 0x203F53)
    if len(trim) != len(slots[i]):
        raise ValueError("Check Qinyuan trim IDs for " + i)
    for slot, row in zip(slots[i], trim):
        data["facadeSolids"][slot] = row
    facade_skin.porch(f, i, name, width, "dorm", 0, OXIDE)


def _window(f, x, h, w, t, style, detail=False, d=0.017, light=False):
    # One narrow paired sash with a ventilator or a louvred transom.
    ink = 0xFFF5E0 if light else 0xB9C2C6
    _panel(f, x, d, h, w, t, style, ink)
    if not detail:
        f.panel(x, d + 0.004, h - 0.055, w + 0.13, 0.061, 0x726761)
        return
    trim = 0xC9C2B3 if light else FRAME
    for s in (-1, 1):
        f.box(x + s * (w + 0.04) * 0.5, d + 0.018, h - 0.033, 0.055, 0.082, t + 0.066, trim)
    f.box(x, d + 0.022, h - 0.098, w + 0.217, 0.211, 0.103, 0x978B77)
    f.box(x, d + 0.02, h + t - 0.012, w + 0.147, 0.108, 0.063, trim)
    f.box(x, d + 0.033, h, 0.041, 0.049, t * 0.696, trim)
    f.box(x, d + 0.026, h + t * 0.656, w, 0.066, 0.058, trim)
    if style == LOUVRE:
        for j in range(7):
            f.box(x, d + 0.035, h + t * (0.711 + 0.041 * j), w - 0.05, 0.061, 0.029, 0x6D7678)
    if style == LATTICE:
        for j in range(10):
            f.box(x + w * (j / 9 - 0.5), d + 0.124, h, 0.017, 0.022, t, 0x959485, "metal")
        for t0 in (0.06, 0.69, 0.74, 0.98):
            f.box(x, d + 0.128, h + t * t0, w + 0.045, 0.036, 0.026, 0x75796F, "metal")


def _gable(f, data, width, pitch):
    # Red blind wall with a single glazed stair door at the west end of 22.
    for x in (-width * 0.5 + 0.173, -1.32, 1.32, width * 0.5 - 0.173):
        f.box(x, 0.094, 0.018, 0.266, 0.225, 3.52, OXIDE)
        f.box(x, 0.094, 3.51, 0.266, 0.225, pitch * 4 - 3.38, 0xD5C9B7)
    for j in range(1, 4):
        _window(f, 0.0, j * pitch + 1.06, 1.595, 1.73, PANE, True, 0.055, True)
    f.box(0.0, 0.063, 0.005, 1.813, 0.139, 3.252, 0x968F81)
    for s in (-1, 1):
        f.box(s * 0.386, 0.153, 0.044, 0.753, 0.106, 2.437, 0xE5DBCA)
        f.panel(s * 0.386, 0.211, 1.036, 0.594, 1.217, 0x23353A, "window", 0x61727B)
        f.box(s * 0.114, 0.239, 1.078, 0.024, 0.055, 0.658, 0x554634, "metal")
        f.box(s * 0.816, 0.109, 0.04, 0.073, 0.163, 3.193, IVORY)
    f.panel(0.0, 0.167, 2.536, 1.513, 0.583, 0x39515A, "window", 0x536A72)
    _block(data, _box(f, 0.0, 0.161, 1.728, 0.208), 3.19)
    f.box(0.0, 0.211, 3.198, 1.765, 0.041, 0.074, IVORY)
    # Recessed underside of the broad metal eave.
    for j in range(43):
        f.box(width * ((j + 0.5) / 43 - 0.5), 0.293, 4 * pitch + 0.067, 0.035, 0.59, 0.074, 0xADA496)


def _balconies(f, data, pitch):
    centre, width = 0.906, 5.35
    for level in range(1, 5):
        sill = pitch * level
        f.box(centre, 0.816, sill - 0.13, width, 1.68, 0.152, 0xD9CBB9)
        f.box(centre, 1.612, sill - 0.169, width + 0.045, 0.144, 0.285, OXIDE)
        _block(data, _box(f, centre, 0.816, width, 1.69), sill + 0.041, sill - 0.178)
        if level == 4:
            continue
        f.box(centre, 1.625, sill + 0.075, width, 0.13, 0.457, RED)
        f.box(centre, 1.625, sill + 0.519, width, 0.128, 0.086, 0x80322A)
        f.box(centre, 1.63, sill + 0.998, width, 0.061, 0.052, IRON, "metal")
        for j in range(37):
            f.box(
                centre + width * (j / 36 - 0.5),
                1.635,
                sill + 0.566,
                0.024,
                0.025,
                0.45,
                0x52585B,
                "metal",
            )
        for s in (-1, 1):
            f.box(centre + s * (width * 0.5 - 0.06), 0.797, sill - 0.069, 0.147, 1.668, 1.096, OXIDE)
        _window(f, centre - 0.93, sill + 0.041, 1.718, 2.598, PANE, True)
        _window(f, centre + 1.07, sill + 0.929, 1.419, 1.762, PANE, True)
        _block(data, _box(f, centre, 1.619, width, 0.141), sill + 1.071, sill - 0.089)
    _window(f, centre, 0.652, 2.341, 2.375, LATTICE, True)


def _stair_core(f, data, x, pitch):
    # Flat projecting return and weather-stained red rooftop stair enclosure.
    w = 5.88
    top = 4 * pitch
    f.box(x, 0.53, 0.0, w, 1.076, top + 2.18, 0xDDD5C2)
    front = f.at(x, 1.08)
    _panel(front, 0.0, 0.003, -0.026, w, pitch + 0.026, BASE)
    _panel(front, 0.0, 0.003, pitch, w, 3 * pitch, LIME, 0xF1F3F5)
    _panel(front, 0.0, 0.003, top, w, 2.21, BASE, 0xF0E4D1)
    for j in range(1, 5):
        front.box(0.0, 0.036, j * pitch - 0.07, w + 0.034, 0.093, 0.183, RED)
    for s in (-1, 1):
        cap = f.at(x + s * w * 0.5, 0.53, s * pi * 0.5)
        _panel(cap, 0.0, 0.008, 0.0, 1.084, pitch, BASE)
        _panel(cap, 0.0, 0.008, top, 1.084, 2.183, BASE)
        for j in range(4):
            _window(cap, 0.0, j * pitch + 0.778, 0.598, 1.962, LATTICE)
    f.box(x, -1.128, top, w, 4.42, 2.187, OXIDE)
    f.box(x, -1.128, top + 2.171, w + 0.144, 4.557, 0.103, 0xB95A44)
    _block(data, _box(f, x, 0.53, w, 1.121), top + 2.227)


def _building(m, data, slots, item):
    name, height, outline, i, _ = item
    body = Polygon(outline)
    pitch = (height - 0.44) * 0.25
    top = pitch * 4
    mid = body.centroid.coords[0]
    roof = m.at(*mid)
    roof.floor(body, height - 0.055, 0x8F8579)
    rim = body.buffer(0.154 if i != NEAR else 0.575, join_style="mitre")
    inner = body.buffer(-0.141, join_style="mitre")
    roof.walls(rim, top + 0.138, height, 0xB0563E if i == NEAR else 0xBAB2A5)
    roof.floor(rim.difference(inner), height + 0.026, 0xC8BDAE)
    plinth = body.buffer(0.11, join_style="mitre").difference(body)
    roof.walls(plinth, -0.16, 0.192, 0x776458)
    roof.floor(plinth, 0.193, 0x99816D)
    portal = _portal(body)
    for a, b, theta, width in _faces(body):
        f = Face(m, (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, pi - theta, mid)
        entry = a == portal[0] and b == portal[1]
        west = f.s < -0.85
        north = f.c < -0.85
        near = west or north
        count = max(1, round(width / 7.61))
        for j in range(count):
            x = ((j + 0.5) / count - 0.5) * width
            shade = (0xFFFAF1, 0xF8FAF9, 0xF6F8F6)[j % 3]
            _panel(f, x, 0.0, -0.154, width / count, pitch + 0.154, BASE)
            _panel(f, x, 0.0, pitch, width / count, 2.21 * pitch, LIME, shade)
            _panel(
                f,
                x,
                0.0,
                3.21 * pitch,
                width / count,
                height - 3.21 * pitch,
                LIME if i == NEAR else STREAK,
                shade,
            )
        for j in range(1, 5):
            f.box(
                0.0,
                0.049,
                j * pitch - 0.071,
                width + 0.081,
                0.115,
                0.194,
                0xA24634 if i == NEAR else 0xB15846,
            )
        f.tiletop(0.0, 0.22, top + 0.14, width + 0.17, 0.512, 0xA3998E, down=True)
        if entry:
            _portal_trim(data, slots, f, i, name, body, width)
        if west and i == NEAR:
            _gable(f, data, width, pitch)
        elif west:
            _balconies(f, data, pitch)
        elif width > 23.0:
            first = width * 0.5
            stair = north and i in (MIDDLE, FAR)
            if stair:
                _stair_core(f, data, first - 9.08, pitch)
            # Two tall narrow lights in each room bay. Leave the last
            # paired opening unobstructed beside the raised stair return.
            bays = max(1, round(width / 5.62))
            for j in range(bays):
                x = first - width * (j + 0.5) / bays
                if stair and j in (1, 2):
                    continue
                for side in (-1, 1):
                    midx = x + side * min(1.18, width / bays * 0.219)
                    for level in range(4):
                        if entry and level < 2 and abs(midx) < 5.1:
                            continue
                        detailed = near and j < 5
                        cell = LATTICE if level == 0 else LOUVRE if side == 1 and j % 3 != 2 else PANE
                        _window(f, midx, level * pitch + 0.817, 1.054, 2.135, cell, detailed)
        else:
            for j in range(4):
                _window(f, 0.0, j * pitch + 0.81, 1.427, 2.12, LATTICE if not j else PANE)
        if north or entry:
            for end in (-1, 1):
                x = end * (width * 0.5 - 0.164)
                f.mesh("metal").rod(
                    f.p(x, 0.087, 0.038), f.p(x, 0.087, height + 0.08), 0.062, 0x827B73, sides=7
                )
                for level in range(4):
                    f.box(x, 0.09, level * pitch + 0.33, 0.167, 0.145, 0.042, 0x645548)


def _edge(m, a, b):
    dx = b[0] - a[0]
    dz = b[1] - a[1]
    return Face(m, *a, -atan2(dz, dx)), dist(a, b)


def _field_frame(m, index):
    # +x follows the fence towards the north. +d faces out onto the lane.
    return _edge(m, FIELD.xy(*EDGES[index]), FIELD.xy(*EDGES[index - 1]))


def _floor(data, f, a, b, width):
    def end(q):
        x, y, z = f.p(*q)
        return [x, z, y]

    data["siteFloors"].append([*end(a), *end(b), width])


def _ramp(f, data):
    # A short sloped service ledge ends at a closed rail. It does not
    # interrupt the fence or connect to the court three metres above.
    start, end, stop = 1.72, 14.62, 16.15
    grade, high = 0.055, 1.419
    low, outer = 0.187, 1.771
    middle = (low + outer) * 0.5

    def h(x):
        return min(high, grade + (high - grade) * (x - start) / (end - start))

    for a, b in ((start, end), (end, stop)):
        _floor(data, f, (a, middle, h(a)), (b, middle, h(b)), outer - low - 0.068)
        f.quad(
            (a, outer, h(a) - 0.007),
            (b, outer, h(b) - 0.007),
            (b, low, h(b) - 0.007),
            (a, low, h(a) - 0.007),
            0xCCBFB1,
        )
        f.quad((a, outer, 0.014), (b, outer, 0.014), (b, outer, h(b)), (a, outer, h(a)), 0x968779)
        f.quad(
            (a, outer, h(a) - 0.064),
            (b, outer, h(b) - 0.064),
            (b, outer, h(b)),
            (a, outer, h(a)),
            0xC8BCA7,
        )
        n = ceil((b - a) / 1.74)
        for j in range(n):
            l, r = (a + (b - a) * q / n for q in (j, j + 1))
            _block(data, _box(f, (l + r) * 0.5, outer, r - l + 0.02, 0.093), h(r) + 1.018)
            f.box(l, outer, h(l) - 0.037, 0.06, 0.066, 1.06, 0x746C60, "metal")
            for y, radius in (
                (0.147, 0.014),
                (0.313, 0.014),
                (0.471, 0.014),
                (0.635, 0.014),
                (0.792, 0.014),
                (1.01, 0.033),
            ):
                f.mesh("metal").rod(
                    f.p(l, outer, h(l) + y),
                    f.p(r, outer, h(r) + y),
                    radius,
                    0x9E9484 if y < 1 else 0x785444,
                    sides=6,
                    cap=False,
                )
    back = f.at(stop, middle, pi * 0.5)
    back.box(0.0, 0.0, 0.0, outer - low, 0.085, high, 0x959188)
    for j in (-1.0, 0.0, 1.0):
        back.box((outer - low) * 0.5 * j, 0.0, high, 0.064, 0.065, 1.017, 0x76746A)
    for j in range(6):
        back.box(0.0, 0.0, high + 0.15 + 0.168 * j, outer - low, 0.045, 0.035, 0x908475)
    _block(data, _box(back, 0.0, 0.0, outer - low, 0.114), high + 1.021)


def _bank(m, data, f, length):
    # Grade across the lawn, ending against the original unbroken mesh.
    # This is not another stair or a passage to the sports ground.
    a, b = 1.48, length - 5.16
    top, foot = 0.185, 4.81
    h0, h1 = 2.923, 0.055

    def height(d):
        return h0 + (d - top) / (foot - top) * (h1 - h0)

    grass = f.mesh("grass")
    grass.quad(
        f.p(a, foot, h1 - 0.015),
        f.p(b, foot, h1 - 0.015),
        f.p(b, top, h0 - 0.014),
        f.p(a, top, h0 - 0.014),
        0xCDCC8D,
        uv=(0.0, 0.0, 3.51, 0.0, 3.51, 1.0, 0.0, 1.0),
    )
    _floor(
        data,
        f,
        ((a + b) / 2, top + 0.15, height(top + 0.15)),
        ((a + b) / 2, foot - 0.15, height(foot - 0.15)),
        b - a - 0.061,
    )
    for s, x in ((-1, a), (1, b)):
        pts = [(x, foot, 0.036), (x, top, 0.036), (x, top, h0)]
        f.mesh("solid").tri(*(f.p(*q) for q in (pts if s < 0 else pts[::-1])), 0x99947E)
        for j in range(4):
            d = top + (foot - top) * (j + 0.5) / 4
            _block(data, _box(f, x, d, 0.094, (foot - top) / 4 + 0.014), height(d) + 0.405)
            f.box(x, d, height(d) - 0.059, 0.11, 0.112, 0.611, 0x514E40)
        for h in (0.17, 0.53):
            f.mesh("metal").rod(f.p(x, top, h0 + h), f.p(x, foot, h1 + h), 0.032, 0x6A5E49, sides=7)
    # Lift the same stems that now stand on the bank. Their pole IDs and
    # planar positions survive so earlier damage and lamp references work.
    for idx, (x, z, r) in enumerate(data["trees"]):
        u = (x - f.x) * f.c - (z - f.z) * f.s
        d = (x - f.x) * f.s + (z - f.z) * f.c
        if not (a < u < b and top < d < foot):
            continue
        h = round(height(d) - 0.028, 3)
        for group in ("plane0", "plane1", "osmanthus"):
            for row in m.instances[group]:
                if dist((row[0], row[2]), (x, z)) < 0.017:
                    row[1] = h
        data.setdefault("fixtureBases", {}).setdefault("trees", {})[str(idx)] = h
    rng = Random(9407)
    for j in range(39):
        x = rng.uniform(a + 0.57, b - 0.57)
        d = rng.uniform(0.72, 1.48)
        m.place("shrub", *f.p(x, d, height(d) - 0.053), rng.random() * tau, 0.712, 0.723, 0.69)


def _cypress(m, data, f):
    # Upright evergreens behind the mesh. Unlike decorative planes, each
    # spray has its own stem, sloping silhouette and perforated foliage.
    name = "planeQinyuan"
    wood = m.prefab(name, "bark")
    leaf = m.prefab(name, "branch")
    wood.rod((0.0, -0.07, 0.0), (0.08, 7.48, 0.04), 0.149, 0xD1BCA6, 0.034, 8, False)
    rng = Random(69219)
    for j in range(59):
        a = j * 2.396 + rng.uniform(-0.24, 0.24)
        c, s = cos(a), sin(a)
        v = j / 59
        r = (1.36 - v * 0.96) * rng.uniform(0.79, 1.27)
        h = 1.87 + v * 5.34
        base = (v * 0.08, h, v * 0.04)
        end = (r * c, h + 1.13, r * s)
        wood.rod(base, end, 0.048, 0xBCA483, 0.014, 5, False)

        def pt(t, k):
            out = r * (0.336 + 0.92 * t)
            side = k * (0.47 + 0.76 * r)
            return (out * c - side * s, h + 2.44 * t - 0.433, out * s + side * c)

        leaf.quad(
            pt(0, -1),
            pt(0, 1),
            pt(1, 1),
            pt(1, -1),
            0x7C936E,
            n=(0.37 * c, 0.85, 0.37 * s),
            shade=(0x61755D, 0x677D61, 0xA1B587, 0xABB988),
        )
    # Reuse the four existing stem IDs that previously stood in the
    # paved cycle parking and in front of the west gable. They now occupy
    # the strip behind the fence, clear of every painted court.
    for j, old in enumerate(
        ((-2070.82, 291.63), (-2069.45, 300.52), (-2069.76, 297.22), (-2066.34, 308.98))
    ):
        (idx,) = (idx for idx, row in enumerate(data["trees"]) if dist(old, row[:2]) < 0.023)
        source, tree = next(
            (group, r)
            for group in ("plane0", "plane1", "osmanthus")
            for r in m.instances[group]
            if dist(old, (r[0], r[2])) < 0.023
        )
        m.instances[source].remove(tree)
        x, h, z = f.p(2.59 + 3.55 * j, -1.23, DECK)
        data["trees"][idx] = [round(x, 2), round(z, 2), 0.17]
        data.setdefault("fixtureBases", {}).setdefault("trees", {})[str(idx)] = DECK
        m.place(name, x, h, z, j * 1.648, 1.12, 0.89 + 0.056 * (j % 3), 1.09)


def _enclosure(m, data):
    # Do not rebuild feng_field's site slab or its diagonal wire. An outer
    # finish, vertical pales and a top bar sit on that existing perimeter.
    for index in (2, 3, 4):
        f, length = _field_frame(m, index)
        begin = length - 18.23 if index == 4 else 0.0
        n = ceil((length - begin) / 6.31)
        for j in range(n):
            x = begin + (length - begin) * (j + 0.5) / n
            width = (length - begin) / n
            _panel(
                f, x, 0.159, 0.03, width, DECK - 0.101, CONCRETE, (0xF3F3F3, 0xEBEEE9, 0xF6F0E8)[j % 3]
            )
            f.box(x, 0.161, DECK - 0.121, width, 0.073, 0.094, 0x9E9788)
        if index == 2:
            _bank(m, data, f, length)
        if index == 3:
            _ramp(f, data)
            _cypress(m, data, f)
            _panel(f, 1.024, 0.178, 1.195, 0.659, 0.889, NOTICE)
        n = ceil((length - begin) / 0.149)
        for j in range(n):
            x = begin + (length - begin) * (j + 0.5) / n
            f.box(x, 0.103, DECK + 0.113, 0.026, 0.026, 1.56, 0x2E3D32)
        f.box((begin + length) * 0.5, 0.103, DECK + 1.63, length - begin, 0.065, 0.069, 0x293C32)


def _lamps(m, data):
    # Low, black bowl-headed garden lights on the two sidewalk corners.
    post = m.prefab("qinyuanLamp", "metal")
    light = m.prefab("qinyuanLamp", "glow")
    for a, b, r, r1, col in (
        (0.028, 0.216, 0.154, 0.149, 0x35383B),
        (0.214, 1.153, 0.11, 0.086, 0x373536),
        (1.144, 3.277, 0.082, 0.069, 0x37383A),
        (3.252, 3.362, 0.097, 0.081, 0x8E8A7A),
        (3.844, 3.999, 0.327, 0.351, 0x4B4740),
        (3.969, 4.014, 0.353, 0.352, 0x29292A),
        (4.017, 4.12, 0.347, 0.215, 0x373937),
        (4.121, 4.174, 0.216, 0.018, 0x585850),
    ):
        post.rod((0.0, a, 0.0), (0.0, b, 0.0), r, col, r1, 12)
    for j in range(3):
        c, s = cos(tau * j / 3), sin(tau * j / 3)
        post.rod((0.04 * c, 3.225, 0.04 * s), (0.288 * c, 3.924, 0.288 * s), 0.031, 0x3A3832, 0.024, 7)
    light.rod((0.0, 3.758, 0.0), (0.0, 3.869, 0.0), 0.083, 0xB4A986, 0.278, 12)
    for old in ((-2069.39, 313.04), (-2083.75, 287.8)):
        (row,) = (item for item in data["lamps"] if dist(old, item[:2]) < 0.018)
        (part,) = (r for r in m.instances["lamp"] if dist(old, (r[0], r[2])) < 0.018)
        m.instances["lamp"].remove(part)
        m.place("qinyuanLamp", part[0], part[1], part[2], part[3])
        row[3] = 0.555


def _lane(m, data, drive):
    (road,) = (p for w, n, k, p, i in data["roads"] if i == STREET)
    _lamps(m, data)
    # An unmarked asphalt surface between the grates covers only the
    # straight photographic stretch, leaving both junctions intact.
    mapped = LineString(road[:5]).intersection(
        Polygon(
            [FIELD.xy(u, v) for u, v in ((58.0, -35.0), (85.0, -35.0), (85.0, 42.34), (58.0, 42.34))]
        )
    )
    street = mapped.buffer(3.722, cap_style=2, join_style=2).intersection(drive)
    m.at(*FIELD.xy(71.0, 11.0), "asphalt").floor(street, 0.076, 0xFFFFFF, 7.71)
    for j in (0, 1, 2, 3):
        f, length = _edge(m, road[j], road[j + 1])
        start = length - 33.0 if j == 0 else 0.0
        n = ceil((length - start) / 1.04)
        for sign in (-1, 1):
            for k in range(n):
                x = start + (length - start) * (k + 0.5) / n
                r = (length - start) / (2 * n)
                a, b = sign * 3.76 - 0.133, sign * 3.76 + 0.133
                f.mesh("qinyuan").quad(
                    f.p(x - r, b, 0.084),
                    f.p(x + r, b, 0.084),
                    f.p(x + r, a, 0.084),
                    f.p(x - r, a, 0.084),
                    0xEEE6DF,
                    _uv(GRATE),
                )

    def patch(x0, x1, v0, v1):
        return Polygon([FIELD.xy(u, v) for u, v in ((x0, v0), (x1, v0), (x1, v1), (x0, v1))])

    pads = unary_union(
        [
            patch(69.0, 78.57, 21.31, 41.01),
            patch(70.0, 85.0, -2.83, 21.31),
            patch(69.0, 79.61, -18.73, -2.83),
            patch(62.9, 72.0, -6.6, 36.91),
        ]
    )
    homes = unary_union([Polygon(p) for _, _, p, i, _ in data["buildings"] if i in SITE])
    bed = Polygon([FIELD.xy(*p) for p in EDGES])
    slabs = m.at(*FIELD.xy(72.0, 22.0), "slabs")
    slabs.floor(
        pads.difference(
            unary_union(
                [
                    drive.intersection(pads.buffer(5.0)).buffer(0.01),
                    homes.buffer(0.139),
                    bed.buffer(0.23),
                ]
            )
        ),
        0.044,
        0xE3DCCF,
        4.04,
    )
    rng = Random(675)
    for u, v in ((73.42, 30.31), (73.97, 4.24)):
        spots = [
            Point(FIELD.xy(u + rng.uniform(-0.36, 0.37), v + rng.uniform(-0.61, 0.63))).buffer(
                rng.uniform(0.117, 0.35), quad_segs=6
            )
            for _ in range(14)
        ]
        wet = unary_union(spots).buffer(0.053).buffer(-0.071)
        m.at(*FIELD.xy(u, v), "window").floor(wet, 0.085, 0x554F49)
    # Park in the paved recesses, away from the south-side F routes and
    # the central strip used by the shuttle, cars and playable scooters.
    for j, (u, v) in enumerate(
        (
            (80.51, 3.01),
            (80.61, 4.07),
            (80.46, 5.23),
            (80.73, 6.44),
            (80.64, 7.61),
            (65.8, 15.0),
            (65.86, 16.23),
            (66.1, 17.38),
            (66.09, 18.68),
            (65.87, 19.77),
        )
    ):
        x, z = FIELD.xy(u, v)
        yaw = FIELD.yaw + (pi * 0.5 if u > 70.0 else -pi * 0.5) + rng.uniform(-0.29, 0.21)
        m.place("parkCycle" + str(j % 3), x, 0.045, z, yaw)
        _block(data, _box(Face(m, x, z, -yaw), 0.0, 0.028, 0.602, 1.602), 1.12)
    hydrant = Face(m, *FIELD.xy(77.14, 17.34), -FIELD.yaw)
    hydrant.mesh("solid").rod(
        hydrant.p(0, 0, 0.043), hydrant.p(0, 0, 0.891), 0.117, 0xAE3024, 0.119, 12
    )
    hydrant.mesh("solid").rod(hydrant.p(0, 0, 0.871), hydrant.p(0, 0, 0.983), 0.153, 0xC5352B, 0.07, 12)
    for s in (-1, 1):
        hydrant.box(s * 0.364, 0.0, 0.04, 0.076, 0.102, 0.71, 0x26282A)
        hydrant.box(s * 0.364, 0.0, 0.381, 0.084, 0.108, 0.23, 0xCEAB37)
    hydrant.box(0.0, 0.0, 0.691, 0.801, 0.114, 0.091, 0xE2AD41)
    _block(data, _box(hydrant, 0.0, 0.0, 0.816, 0.239), 0.99)


def bake(m, data, drive, detail_slots):
    for i, height in SITE.items():
        (item,) = (v for v in data["buildings"] if v[3] == i)
        if abs(item[1] - height) > 0.001:
            raise ValueError("Check the height of " + i)
        _building(m, data, detail_slots, item)
    _enclosure(m, data)
    _lane(m, data, drive)
    print("Qinyuan Lane: 3 four-storey buildings, existing field entrance unchanged")


if __name__ == "__main__":
    texture(ROOT / "Play/art/qinyuan.jpg")
