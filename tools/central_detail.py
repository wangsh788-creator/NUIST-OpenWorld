"""Physical detailing shared by the Beichen, Qinyuan and lawn models.

Local u runs right along a facade. d is positive toward the viewer.
Textures are original procedural designs. No photographic image is loaded.
"""

from pathlib import Path
from functools import lru_cache
from itertools import pairwise
from math import atan2, dist, cos, sin, tau
from random import Random

import numpy as np
from fontTools.ttLib import TTFont
from shapely.geometry import Point, Polygon, LineString
from shapely.ops import unary_union
from street_detail import Face
from geometry import ROOT, tint, pair, rings
from facade_skin import textured, appliance
import facade_design as style
from east_arch import glyph, relief

ART = "zhongyuan"
CREAM, RUST, CONCRETE, LIME = 0, 1, 2, 3
BLUED, FOREST, TAUPE, DARK = 4, 5, 6, 7
SCROLL, MEDAL, CRUST, OLD = 8, 9, 10, 11
BRICK, SHADE, SPECIMEN, LAWN = 12, 13, 14, 15


def paint(path=ROOT / "Play/art/zhongyuan.jpg"):
    """The 4-pixel gutters prevent bleeding along window frames at distance."""
    from PIL import Image, ImageDraw, ImageFont

    n = 504
    out = Image.new("RGB", (2048, 2048))
    rng = np.random.default_rng(219013)
    random = Random(219013)

    def noise(x, y):
        a = Image.fromarray(rng.normal(0.0, 1.0, (y, x)).astype("float32"))
        return np.asarray(a.resize((n, n), Image.Resampling.BICUBIC))

    row, col = np.mgrid[:n, :n]

    def paste(slot, tex):
        if isinstance(tex, Image.Image):
            tex = np.asarray(tex)
        pad = np.pad(np.clip(tex, 0, 255).astype(np.uint8), ((4, 4), (4, 4), (0, 0)), mode="edge")
        out.paste(Image.fromarray(pad), (slot % 4 * 512, slot // 4 * 512))

    def field(rgb, m):
        return np.asarray(rgb) + m[:, :, None]

    for slot, base in [
        (CREAM, (231, 225, 210)),
        (RUST, (161, 72, 54)),
        (CONCRETE, (168, 166, 159)),
        (LIME, (226, 222, 211)),
        (CRUST, (211, 211, 209)),
        (OLD, (213, 206, 190)),
    ]:
        speck = noise(504, 504) * 3.4 + noise(126, 126) * 1.6 + noise(39, 44) * 2.5 + noise(6, 7) * 3.1
        if slot == CONCRETE:
            speck += noise(312, 312) * 5.6 + noise(64, 4) * 2.4
            speck[(col % 252 < 2) | (row % 126 < 2)] -= 31
            speck[(col % 252 == 2) | (row % 126 == 2)] += 18
        if slot in (OLD, CRUST, RUST):
            water = np.maximum(0, noise(44, 3) + noise(122, 6) * 0.44 + 0.3)
            speck -= water * np.exp(-row / 123.0) * (35 if slot == OLD else 16)
            speck += np.minimum(0.0, noise(12, 15) - 0.8) * 3.7
        if slot == LIME:
            speck += (col % 36 < 2) * -12 + (row % 14 < 1) * -14
        paste(slot, field(base, speck))
    for slot, base in [
        (BLUED, (71, 95, 109)),
        (FOREST, (67, 88, 87)),
        (TAUPE, (103, 108, 106)),
        (DARK, (47, 63, 73)),
    ]:
        # A faint bank of vertical blinds is seen behind cool upper panes.
        fold = 11 * np.sin((col + noise(12, 4) * 2.9) / 6.0) + 5 * np.sin(col / 3.2)
        drape = fold + 19 + noise(42, 4) * 4
        w = 0.13 + 0.69 * (slot == TAUPE) + 0.17 * (slot == FOREST)
        rise = (1 - row / n) ** 1.4
        k = (
            noise(6, 5) * 2.5
            + noise(48, 26) * 1.6
            + noise(n, n) * 1.4
            + (rise - 0.58) * 39
            + drape * w
            - 20 * np.exp(-row / 42.0)
        )
        screen = field(base, k)
        screen[:, :, 2] += rise * 8
        if slot in (BLUED, FOREST):
            for i in range(6):
                x = random.randrange(450)
                screen[(abs(col - x - row * 0.23) < random.uniform(0.8, 8)) & (row < 157)] += 10
        paste(slot, screen)
    tablet = field((36, 42, 42), noise(504, 504) * 2.7 + noise(48, 34) * 1.1 + noise(5, 4) * 1.8)
    board = Image.fromarray(np.uint8(np.clip(tablet, 0, 255)))
    draw = ImageDraw.Draw(board)

    def font(name, k):
        return ImageFont.truetype("C:/Windows/Fonts/" + name + ".ttf", k)

    for y, message, size in (
        (94, "范 仲 淹", 55),
        (174, "989   —   1052", 22),
        (265, "先天下之忧而忧", 36),
        (336, "后天下之乐而乐", 36),
        (428, "《 岳 阳 楼 记 》", 22),
    ):
        draw.text((252, y), message, font=font("simkai", size), anchor="mm", fill=(200, 174, 121))
    draw.line((184, 210, 320, 210), fill=(163, 138, 88), width=2)
    paste(SCROLL, board)
    badge = Image.new("RGB", (n, n), (250, 250, 245))
    w = ImageDraw.Draw(badge)
    navy = (24, 49, 85)
    for r, width in ((241, 9), (225, 3), (169, 4)):
        w.ellipse((252 - r, 252 - r, 252 + r, 252 + r), outline=navy, width=width)

    def ring(letters, size, lo, hi, flip=False):
        for j, ch in enumerate(letters):
            a = (lo + (hi - lo) * j / (len(letters) - 1)) * tau / 360
            stamp = Image.new("RGBA", (82, 82))
            ImageDraw.Draw(stamp).text((41, 41), ch, font=font("simhei", size), anchor="mm", fill=navy)
            stamp = stamp.rotate(
                -a * 360 / tau + (180 if flip else 0), resample=Image.Resampling.BICUBIC
            )
            badge.paste(stamp, (round(211 + 196 * sin(a)), round(211 - 196 * cos(a))), stamp)

    ring("南京信息工程大学", 37, -61, 61)
    ring("NANJING UNIVERSITY OF INFORMATION SCIENCE & TECHNOLOGY", 14, 257, 103, True)
    w.ellipse((99, 108, 405, 386), fill=navy)
    for off in (0, 22):
        pts = [(int(114 + 268 * k / 160), int(264 + off + 13 * sin(k * tau / 140))) for k in range(161)]
        w.line(pts, fill="white", width=7, joint="curve")
    pts = [
        (int(203 + (9 + 0.086 * i) * cos(i / 28.0)), int(207 + (9 + 0.086 * i) * sin(i / 28.0)))
        for i in range(606)
    ]
    w.line(pts, fill="white", width=13, joint="curve")
    w.arc((245, 155, 372, 257), 178, 369, fill="white", width=11)
    w.text((252, 331), "1960", font=font("simhei", 36), anchor="mm", fill="white")
    paste(MEDAL, badge)
    m = noise(504, 504) * 4.0 + noise(42, 50) * 3.0 + noise(11, 12) * 1.7
    m[((col + ((row // 26) % 2) * 32) % 64 < 2) | (row % 26 < 2)] -= 24
    paste(BRICK, field((221, 208, 182), m))
    louvre = field((60, 69, 71), noise(504, 504) * 1.6 + noise(4, 5) * 2.3 + ((row % 28) - 14) * 1.64)
    paste(SHADE, louvre)
    tarmac = field((134, 131, 125), noise(504, 504) * 15 + noise(21, 64) * 3.0 + noise(6, 7) * 4.6)
    paste(SPECIMEN, tarmac)
    paste(LAWN, field((111, 136, 74), noise(n, n) * 18 + noise(88, 132) * 5 + noise(12, 17) * 3.4))
    out.save(path, quality=94, subsampling=0, optimize=True)
    print("Zhongyuan", path.name, path.stat().st_size, "bytes")


def xy(f, u, d):
    x, _, z = f.p(u, d, 0.0)
    return (x, z)


def shape(f, l, r, a, b):
    return Polygon([xy(f, u, d) for u, d in ((l, a), (r, a), (r, b), (l, b))])


def bounds(g):
    return [[round(a, 5), round(b, 5)] for a, b in list(g.exterior.coords)[:-1]]


def block(data, g, h, low=-0.08, slots=None):
    assert g.is_valid and g.area > 0.0005 and h > low
    row = [bounds(g), round(h, 4), round(low, 4)]
    if slots is None:
        data.setdefault("siteSolids", []).append(row)
    else:
        data["facadeSolids"][next(slots)] = row


def part(f, u, d, y, w, h, slot, col=0xFFFFFF):
    textured(f, u, d, y, w, h, ART, style.tile(slot), col)


def render_wall(f, left, right, d, y, top, slot, col=0xFFFFFF, span=5.14, split=4.2):
    nx = max(1, round((right - left) / span))
    ny = max(1, round((top - y) / split))
    dx = (right - left) / nx
    dh = (top - y) / ny
    for j in range(nx):
        for k in range(ny):
            part(f, left + (j + 0.5) * dx, d, y + k * dh, dx, dh, slot, col)


def glass(f, u, d, y, w, h, seed, *, bars=False, fan=False, light=False, old=False):
    """Recess shadow, projected granite sill, recessed panes, sill drip and grilles."""
    iron = 0x475359 if old else 0x9D9C8E
    cap = 0xABA799 if old else 0xC7C3B7
    frame = 0x455159 if old else 0xC3C4BE
    f.panel(u, d + 0.013, y - 0.08, w + 0.15, h + 0.15, 0x878577, upper=0x79786F)
    f.panel(u, d + 0.027, y - 0.03, w + 0.058, h + 0.058, 0x393F40)
    part(f, u, d + 0.035, y, w, h, (DARK, FOREST, BLUED, TAUPE, BLUED)[seed % 5])
    f.box(u, d + 0.087, y - 0.081, w + 0.24, 0.256, 0.079, cap)
    f.panel(u, d + 0.093, y - 0.19, w + 0.15, 0.104, 0x7E807B, upper=0x656360)
    sides = u - w / 2, u + w / 2
    for edge in sides:
        f.panel(edge, d + 0.108, y, 0.068, h, iron, upper=frame)
        f.quad(
            (edge, d + 0.04, y),
            (edge, d + 0.133, y),
            (edge, d + 0.133, y + h),
            (edge, d + 0.04, y + h),
            cap,
        )
    for v in (0.0, h * 0.684, h):
        f.panel(u, d + 0.112, y + v - 0.024, w, 0.048, frame)
    f.panel(u, d + 0.114, y, 0.05, 0.684 * h, iron, upper=frame)
    if light:
        f.panel(u - w * 0.229, d + 0.046, y + 0.044, w * 0.412, h * 0.616, 0x6E7474, "window", 0x83949A)
    if fan:
        part(f, u, d + 0.068, y + h * 0.703, w - 0.06, h * 0.284, SHADE)
    if bars:
        n = max(4, round(w / 0.146))
        for j in range(1, n):
            f.panel(u - w / 2 + j * w / n, d + 0.147, y, 0.021, h, 0x909492)
        for v in (0.34, 0.67):
            f.panel(u, d + 0.151, y + v * h, w, 0.032, 0x818788)


@lru_cache(maxsize=4)
def relief_font(name):
    return TTFont("C:/Windows/Fonts/" + name + ".ttf", lazy=True)


def letters(
    f,
    text,
    u,
    d,
    y,
    width,
    height,
    pitch,
    col,
    edge,
    depth=0.075,
    *,
    name="simhei",
    weight=0.0,
    mat="solid",
    fn=None,
):
    font = relief_font(name)
    for j, ch in enumerate(text):
        x = u + (j - (len(text) - 1) * 0.5) * pitch

        def point(a, b, c):
            return f.p(x + a, d + c + (fn(x + a) if fn else 0.0), b + y)

        relief(f.mesh(mat), glyph(font, ch, width, height, weight), point, 0.0, depth, col, edge, True)


def stairs(f, data, u, w, start, end, run, n, top, color=0xC4BFB4, *, grade=0.055):
    for i in range(n):
        nose = end - i * run
        h = grade + (top - grade) * (i + 1) / n
        tread = shape(f, u - w / 2, u + w / 2, start, nose)
        data["steps"].append([bounds(tread), round(h, 4)])
        mesh = f.mesh("slabs")
        previous = grade + (top - grade) * i / n
        visible = shape(f, u - w / 2, u + w / 2, nose - run - 0.004 if i < n - 1 else start, nose)
        mesh.floor(visible, h, color, 2.95)
        f.mesh("cement").walls(visible, 0.038, h - 0.002, tint(color, 0.92), step=3.2, rows=0.44)
        f.panel(u, nose + 0.005, h - 0.033, w, 0.031, tint(color, 1.17))
        f.tiletop(u, nose - 0.052, h + 0.002, w, 0.035, 0xAEACA4)
        if i and run > 0.27:
            for off in range(-round(w * 0.43), round(w * 0.43) + 1):
                f.panel(u + off, nose + 0.003, previous, 0.012, h - previous, 0x868481)


def clear_items(pack, area, groups=("shrub", "bin", "bench")):
    for k in groups:
        rows = pack.instances.get(k, [])
        rows[:] = [r for r in rows if not area.contains(Point(r[0], r[2]))]


def transplant(pack, data, source, dest, *, species="", scale=None):
    """Move an existing contact and its LOD mesh together. Never renumber trees."""
    (item,) = [r for r in data["trees"] if dist(r[:2], source) < 0.014]
    if species:
        assert species in pack.defs, species
    found = []
    for key in ("plane0", "plane1", "osmanthus", "planeLanjiang0", "planeLanjiang1"):
        found.extend(
            (key, r) for r in pack.instances.get(key, []) if dist((r[0], r[2]), source) < 0.014
        )
    ((group, row),) = found
    pack.instances[group].remove(row)
    if scale:
        row[4:7] = scale
        item[2] = round(0.174 * min(scale[0], scale[2]), 3)
    row[0], row[2] = [round(v, 3) for v in dest]
    item[0], item[1] = [round(v, 2) for v in dest]
    pack.instances[species or group].append(row)


def keep_open(pack, data, area, frame, destinations, *, key="walk"):
    """Replant the street trees displaced by a threshold or a flower bed."""
    taken = [tuple(r[:2]) for r in data["trees"] if area.intersects(Point(*r[:2]))]
    assert len(taken) <= len(destinations), (key, taken)
    for j, (old, where) in enumerate(zip(taken, destinations)):
        pos = xy(frame, *where)
        assert all(dist(pos, t[:2]) > 1.41 for t in data["trees"] if tuple(t[:2]) not in taken), (
            key,
            where,
        )
        transplant(pack, data, old, pos, species="planeLanjiang" + str(j % 2), scale=(0.88, 1.23, 0.93))
    print(key, "replanted", len(taken), "trees")


if __name__ == "__main__":
    paint()
