"""East commons, viewed across the square from the market street.

Use the two ends of the chamfer on footprint 862952691 as the chord.
The return to the north and the back-of-house bays are inferred. The
door, the reachable landing and the street sign share one local frame.
"""

from itertools import pairwise
from math import atan2, asin, cos, sin, hypot, pi, tau
from pathlib import Path
import random

from fontTools.ttLib import TTFont
from shapely.geometry import Point, Polygon, LineString
from shapely.ops import unary_union

from geometry import pair, xz, rings, tint
from street_detail import Face
from east_arch import glyph, relief
import facade_design as style

SITE = "862952691"
X, Z = -1771.87, 14.06
ANGLE = atan2(25.88, 14.7)
HALF = hypot(25.88, 14.7) / 2
DEPTH = 5.22
R = (HALF**2 + DEPTH**2) / (2 * DEPTH)
SWEEP = asin(HALF / R)
HEIGHT = 14.08
PANES = 24
JAMB = 4
BASE = 0.43
BRICK = (4, 1028, 1008, 504)
WALL = (1028, 1028, 504, 504)
ALLOY = (1540, 1028, 504, 504)
SILVER = 0xA5A8A7
FRAME = 0x404C50
GRAPHITE = 0x263438
CREAM = 0xE3DFD2
STONE = 0xADABA5
TILE = "streetscape"


def xy(x, d):
    return xz(X, Z, -ANGLE, x, d)


def local(x, z):
    return (x - X) * cos(ANGLE) - (z - Z) * sin(ANGLE), (x - X) * sin(ANGLE) + (z - Z) * cos(ANGLE)


def outline(poly):
    return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]


def register(sign):
    x, z = xy(0, DEPTH + 0.67)
    sign("东苑食堂", x, 4.71, z, 8.0, 1.03, -ANGLE, "campus")


def arc(i, y=0.0, project=0.0):
    """Each mullion leans outwards towards the upper, wider ring."""
    a = i * SWEEP / (PANES / 2)
    rad = R + 0.099 * min(y, 11.82) + project
    return rad * sin(a), DEPTH + rad * cos(a) - R


def p(i, y, d=0.0):
    return pair(xy(*arc(i, y, d)), y)


def wall(f, l, r, d, b, t, tile, tint_base=0xFFFFFF, step=3.6, mat=TILE):
    nx, ny = (
        max(1, round((r - l) / step)),
        max(1, round((t - b) / (step * (0.5 if tile == BRICK else 1.0)))),
    )
    uv = style.uv(tile)
    for i in range(nx):
        left, right = l + (r - l) * i / nx, l + (r - l) * (i + 1) / nx
        for j in range(ny):
            bottom, top = b + (t - b) * j / ny, b + (t - b) * (j + 1) / ny
            f.mesh(mat).quad(
                f.p(left, d, bottom),
                f.p(right, d, bottom),
                f.p(right, d, top),
                f.p(left, d, top),
                tint_base,
                uv,
            )


def from_edge(f, a, b):
    return f.at(*a, -atan2(b[1] - a[1], b[0] - a[0])), hypot(b[0] - a[0], b[1] - a[1])


def skin(f, x, d, w, depth, h, tile, step):
    """Box with wrapped brick or plaster, including returns exposed at an angle."""
    shape = [
        (x - w * 0.5, d + depth * 0.5),
        (x + w * 0.5, d + depth * 0.5),
        (x + w * 0.5, d - depth * 0.5),
        (x - w * 0.5, d - depth * 0.5),
    ]
    for a, b in pairwise(shape + [shape[0]]):
        g, span = from_edge(f, a, b)
        wall(g, 0, span, 0, -0.055, h, tile, step=step)
    f.tiletop(x, d, h, w, depth, STONE)
    f.box(x, d, h, w + 0.075, depth + 0.075, 0.101, 0xC8C5BB)


class Canteen:
    def __init__(self, pack, data, drive, slots):
        self.m = pack
        self.data = data
        self.main = Face(pack, X, Z, ANGLE)
        self.stone, self.metal, self.light = [self.main.mesh(key) for key in ("solid", "metal", "glow")]
        self.slots = iter(slots)
        self.drive = drive.intersection(Point(X, Z).buffer(98.0)).buffer(0.03)
        self.rng = random.Random(219691)
        (self.shape,) = [b for b in data["buildings"] if b[3] == SITE]

    def solid(self, poly, top, low=-0.1, *, reuse=True):
        assert poly.is_valid and not poly.intersects(self.drive), (
            "East hall road overlap",
            poly.bounds,
        )
        contact = [outline(poly), round(top, 4), round(low, 4)]
        if reuse:
            self.data["facadeSolids"][next(self.slots)] = contact
        else:
            self.data.setdefault("siteSolids", []).append(contact)

    def block(self, l, r, back, front, top, low=-0.1, reuse=True):
        self.solid(
            Polygon([xy(u, v) for u, v in ((l, back), (r, back), (r, front), (l, front))]),
            top,
            low,
            reuse=reuse,
        )

    def envelope(self):
        f = self.main
        # The old map approximated the bow with just two diagonal lines.
        # Give navigation and collisions the same arc as the new glazing.
        side = [local(*q) for q in self.shape[2]]
        a, b, _, e, k, j, i = side
        bow = [arc(n) for n in range(-PANES // 2, PANES // 2 + 1)]

        def boundary(curve):
            return Polygon([xy(*q) for q in [a, *curve, k, j, i]])

        footprint = boundary(bow)
        assert footprint.is_valid
        self.shape[2] = outline(footprint)
        self.solid(footprint.buffer(0.077, join_style="mitre"), 0.55)
        roof = boundary([arc(n, HEIGHT, 0.115) for n in range(-PANES // 2, PANES // 2 + 1)])
        f.mesh("cement").floor(roof, HEIGHT, 0xAAA9A2, 6.7)
        # Service wings, photographed end wall and high vent banks.
        for n, (l, r) in enumerate(((e, k), (k, j), (j, i), (i, a), (a, b))):
            g, w = from_edge(f, l, r)
            wall(g, 0, w, 0.0, -0.14, 1.54, style.tile(style.GRANITE), 0xC4C0BA, 2.8, "office")
            wall(g, 0, w, 0.0, 1.54, HEIGHT, WALL, step=3.25)
            g.box(w * 0.5, 0.01, HEIGHT - 0.15, w + 0.12, 0.22, 0.20, 0xC5C1B3)
            if n == 0:
                continue
            if n in (1, 2):
                for u in [w * 0.68] if n == 1 else [5.7, 10.4]:
                    for level in range(3):
                        for dx in (-0.56, 0.56):
                            for row in range(3):
                                low = 2.09 + level * 3.92 + row * 0.79
                                g.panel(u + dx, 0.015, low, 0.53, 0.5, 0xB6B4A8, upper=CREAM)
                                g.panel(
                                    u + dx, 0.023, low + 0.069, 0.406, 0.378, GRAPHITE, upper=0x596265
                                )
                                g.box(u + dx, 0.068, low - 0.017, 0.54, 0.192, 0.065, 0xA7A49B)
                                if row == 1:
                                    g.box(u + dx, 0.135, low + 0.177, 0.404, 0.225, 0.235, 0x9F9F95)
                                    g.panel(u + dx, 0.249, low + 0.207, 0.341, 0.162, 0x313C3F)
                                else:
                                    for vent in range(4):
                                        g.panel(
                                            u + dx,
                                            0.033,
                                            low + 0.119 + 0.082 * vent,
                                            0.395,
                                            0.02,
                                            0x707574,
                                        )
            if n == 1:
                continue
            start = 14.0 if n == 2 else 1.5
            count = max(1, round((w - start - 1.4) / 4.7))
            gap = (w - start - 1.4) / count
            for col in range(count):
                u = start + (col + 0.5) * gap
                for level in range(3):
                    y = 1.74 + level * 3.92
                    if col % 6 == 4 or (not level and col % 5 == 2):
                        continue
                    g.panel(u, 0.014, y - 0.1, gap * 0.76, 2.1, 0x616969)
                    for dx in (-1, 0, 1):
                        center = u + dx * gap * 0.238
                        g.panel(
                            center,
                            0.028,
                            y,
                            gap * 0.238 - 0.047,
                            1.885,
                            0x35434D,
                            "window",
                            0x728389 if (col + level) % 3 else 0x98A5A3,
                        )
                    g.box(u, 0.091, y - 0.1, gap * 0.79, 0.202, 0.107, 0xBBB8B0)
                    g.panel(u, 0.036, y + 1.45, gap * 0.742, 0.057, 0x9EA29F)
            for q in range(2 if n != 3 else 1):
                u = start + (0.24 + q * 0.50) * (w - start)
                if not q and n == 2:
                    # The service access on the old north wall has no street sign.
                    g.panel(u, 0.049, 0.018, 3.88, 3.12, 0x45585A)
                    for kx in (-1.0, 1.0):
                        g.panel(u + kx * 0.938, 0.069, 0.084, 1.82, 2.92, 0x778485)
                        g.panel(u + kx * 0.938, 0.079, 1.67, 1.39, 0.76, 0x314245)
                self.metal.rod(
                    g.p(u + 0.16, 0.10, 0.08), g.p(u + 0.16, 0.10, HEIGHT), 0.063, 0xA19F94, sides=7
                )
        for u, d in ((-21.0, -29.0), (-19.0, -40.0), (-12.0, -32.0), (-22.0, -20.0)):
            v = f.at(u, d, 0.745)
            v.box(0, 0, HEIGHT, 4.82, 2.8, 0.98, 0xB7B7AE)
            v.box(0, 0, HEIGHT + 0.98, 5.0, 2.98, 0.14, 0x969996)
            for side in (-1.0, 1.0):
                self.metal.rod(
                    v.p(side, 0, HEIGHT + 1.115), v.p(side, 0, HEIGHT + 1.23), 0.84, 0x444C4D, sides=12
                )
                for bar in range(-3, 4):
                    v.box(
                        side,
                        bar * 0.175,
                        HEIGHT + 1.235,
                        1.58 - abs(bar) * 0.124,
                        0.043,
                        0.025,
                        0x817E75,
                    )

    def panel(self, i, left, right, bottom, top, col, mat="solid", distance=0.0, uv=None, light=None):
        """Quad on one facet of the frustum. Keep trim coplanar with the facet."""

        def q(t, y):
            a, b = p(i, y, distance), p(i + 1, y, distance)
            return tuple((1 - t) * x + t * z for x, z in zip(a, b))

        self.main.mesh(mat).quad(
            q(left, bottom),
            q(right, bottom),
            q(right, top),
            q(left, top),
            col,
            uv,
            shade=(col, col, light, light) if light else None,
        )

    def curtain(self):
        # The cap follows the same sweep as the two dining galleries.
        for n in range(-PANES // 2, PANES // 2):
            for y in (11.82, 12.95):
                self.panel(n, 0, 1, y, y + 1.13, 0xFFFDF5, TILE, 0.205, style.uv(ALLOY))
                self.panel(n, 0, 1, y, y + 0.025, 0x716F65, "metal", 0.21)
            self.panel(n, 0, 1, 14.035, 14.13, SILVER, "metal", 0.222)
            self.panel(n, 0, 1, 11.72, 11.82, 0x393F3E, "metal", 0.195)
            self.stone.quad(
                p(n, 11.82, 0.21),
                p(n + 1, 11.82, 0.21),
                p(n + 1, 11.82, -0.055),
                p(n, 11.82, -0.055),
                0x706F67,
            )
            for low, high, c, upper in (
                (0.0, 0.43, 0xA5A098, 0xC2BEB3),
                (3.58, 4.24, 0x535759, 0x969A94),
                (7.32, 8.01, 0x646B6F, 0x888D8B),
                (8.01, 8.73, 0x5A707A, 0xA0ACB0),
            ):
                if low == 0 and -JAMB <= n < JAMB:
                    continue
                self.panel(n, 0, 1, low, high, c, "solid", 0.01, light=upper)
            for level, (lo, hi) in enumerate(((0.43, 3.58), (4.24, 7.32), (8.73, 11.82))):
                if level == 0 and -JAMB <= n < JAMB:
                    continue
                var = (
                    (1, 2, 0, 0, 2, 1, 0, 3, 0, 1, 0, 2)[n % 12] if level == 2 else (0 if n % 3 else 3)
                )
                cell = (4 + 512 * var, 1540, 504, 504)
                if (level * 17 + n * 7) % 8 in (2, 4, 5) and var not in (1, 2):
                    self.panel(n, 0, 1, lo, hi, 0x28383D, "window", 0.0, light=0x5F717A)
                else:
                    self.panel(n, 0, 1, lo, hi, 0xF6F8F8, TILE, 0.0, style.uv(cell))
                if level != 0:
                    # One rail across the gallery and five narrow balusters per bay.
                    for y in (0.18, 0.91):
                        self.panel(
                            n, 0, 1, lo + y, lo + y + 0.043, 0x899191, "metal", 0.117, light=0xC0C0B8
                        )
                    for j in range(5):
                        x = (j + 0.5) / 5
                        self.panel(
                            n, x - 0.009, x + 0.009, lo + 0.04, lo + 0.93, 0x858E8E, "metal", 0.109
                        )
                # Operable transoms and a raised catch at their bottom corner.
                self.panel(n, 0, 1, hi - 0.71, hi - 0.656, FRAME, "metal", 0.078)
                if (level + n) % 9 == 1:
                    self.panel(
                        n, 0.028, 0.97, hi - 1.36, hi - 0.736, 0x243639, "window", 0.092, light=0x58686B
                    )
                    self.panel(n, 0.028, 0.97, hi - 1.374, hi - 1.327, 0x9EAAA9, "metal", 0.098)
            for y in (0.408, 3.54, 4.20, 7.28, 7.975, 8.70, 11.735):
                self.panel(n, 0, 1, y, y + 0.068, FRAME, "metal", 0.064, light=0x767B79)
            low = 3.57 if -JAMB < n < JAMB else 0.046
            u = n * SWEEP / (PANES / 2)
            normal = (sin(u), cos(u))
            primary = n % 4 == 0
            width = 0.278 if primary else 0.066
            projection = 0.205 if primary else 0.075

            # Each structural leg is tapered in section and runs on the tilt.
            def pt(t, y, off):
                x, d = arc(n, y, off)
                return pair(xy(x + t * normal[1], d - t * normal[0]), y)

            corners = [
                (-width * 0.5, projection),
                (width * 0.5, projection),
                (width * 0.5, -0.052),
                (-width * 0.5, -0.052),
            ]
            for j, ((l, a), (r, b)) in enumerate(pairwise(corners)):
                c = (0xB4B4AC if not j else 0x898C88) if primary else (0x656B6D if not j else FRAME)
                self.metal.quad(pt(l, low, a), pt(r, low, b), pt(r, 11.82, b), pt(l, 11.82, a), c)
        # End returns meet the two masonry wings without an open roof seam.
        for side in (-1, 1):
            j = side * PANES // 2
            a, b = p(j, 0.03, 0.145), p(j, 11.82, 0.145)
            x, d = arc(j)
            c, e = pair(xy(x, d - 1.7), 11.82), pair(xy(x, d - 1.7), 0.03)
            self.stone.quad(*((a, b, c, e) if side > 0 else (e, c, b, a)), 0x535C5E)

    def fins(self):
        f = self.main
        # Brick stair tower, splayed name wall and projecting return.
        skin(f, -15.80, -1.27, 3.85, 6.10, 14.54, BRICK, 5.3)
        self.block(-17.725, -13.875, -4.32, 1.78, 14.64)
        for j in range(3):
            f.panel(-16.79, 1.8, 1.45 + j * 3.92, 0.73, 2.95, 0x34464B, "window", 0x839494)
            f.box(-16.79, 1.84, 2.71 + j * 3.92, 0.73, 0.105, 0.058, SILVER, "metal")
        a, b = (10.4, -0.29), (21.53, 4.86)
        wing, w = from_edge(f, a, b)
        skin(wing, w / 2, -0.178, w, 0.38, 17.7, BRICK, 5.94)
        self.solid(
            Polygon(
                [
                    (x, z)
                    for x, _, z in [
                        wing.p(u, d, 0) for u, d in ((0, -0.37), (w, -0.37), (w, 0.012), (0, 0.012))
                    ]
                ]
            ),
            17.8,
        )
        # The white wall is offset from the fin, with light slots on its return.
        skin(f, 15.21, 2.68, 3.75, 5.29, 15.71, WALL, 3.26)
        self.block(13.335, 17.085, 0.035, 5.325, 15.81)
        skin(f, 17.86, 3.11, 1.62, 3.63, 13.45, WALL, 3.26)
        self.block(17.05, 18.67, 1.295, 4.925, 13.55)
        for u, back, span in ((15.21, 5.325, 3.75), (17.86, 4.925, 1.62)):
            wall(
                f,
                u - span / 2,
                u + span / 2,
                back + 0.012,
                0,
                1.66,
                style.tile(style.GRANITE),
                0xB9B6AA,
                2.5,
                "office",
            )
        for i in range(3):
            b = i * 3.92 + 0.49
            f.panel(12.96, 2.25, b, 0.69, 3.33, 0x394748, "window", 0x72898B)
            f.box(12.99, 2.29, b + 2.64, 0.75, 0.086, 0.055, 0x7B8583, "metal")
        family = Path("C:/Windows/Fonts/STXINWEI.TTF")
        with TTFont(family if family.exists() else "C:/Windows/Fonts/simkai.ttf", lazy=True) as font:
            for j, ch in enumerate("东校区食堂"):

                def face(x, y, d):
                    return wing.p(w - 1.13 + x, d, 14.37 - 1.76 * j + y)

                relief(
                    self.stone,
                    glyph(font, ch, 0.827, 0.92, 0.011),
                    face,
                    0.041,
                    0.148,
                    0xE8C47E,
                    0x65401F,
                )
            # Free-standing lettering on the stainless-steel hoop at the roof.
            for j, ch in enumerate("厚善园"):
                i = (j - 1) * 1.985
                u, d = arc(i, HEIGHT, -0.21)
                stand = f.at(u, d, i * SWEEP / (PANES / 2))
                for x in (-0.26, 0.26):
                    stand.box(x, 0, HEIGHT - 0.02, 0.044, 0.044, 1.17, FRAME, "metal")
                    self.metal.rod(
                        stand.p(x, -0.97, HEIGHT), stand.p(x, 0, HEIGHT + 0.91), 0.023, FRAME, sides=5
                    )

                def face(x, y, z):
                    return stand.p(x, z, HEIGHT + 0.89 + y)

                relief(
                    self.stone,
                    glyph(font, ch, 0.798, 0.83, 0.012),
                    face,
                    0.042,
                    0.123,
                    0xFFCF69,
                    0x926833,
                )

    def portal(self):
        f = self.main
        # Two banks of glass doors flank the round central column. The
        # shallow flight terminates before the floor used by the F prompt.
        f.box(0, 5.10, BASE, 11.2, 0.24, 3.16, GRAPHITE)
        self.block(-5.60, 5.60, 4.98, 5.22, 3.59)
        for side in (-1, 1):
            x = side * 5.52
            f.box(x, 4.86, BASE, 0.21, 1.04, 3.23, 0x6C7779, "metal")
            self.block(x - 0.105, x + 0.105, 4.34, 5.38, 3.66)
            for j in range(5):
                u = side * (0.62 + j * 1.06)
                f.panel(u, 5.241, BASE + 0.081, 1.018, 2.385, 0x1E323B, "window", 0x445E67)
                f.panel(u, 5.256, BASE + 1.145, 1.025, 0.13, 0x327997)
                f.panel(u, 5.263, BASE + 1.182, 0.136, 0.049, 0x98C8CD)
                f.panel(u, 5.247, 2.979, 1.016, 0.586, 0x26373B, "window", 0x54676D)
                f.box(side * (0.095 + j * 1.06), 5.258, BASE, 0.056, 0.072, 3.12, 0x7B8081, "metal")
                f.box(u, 5.275, BASE + 0.061, 1.032, 0.047, 0.099, 0x868C8C, "metal")
                if j in (1, 2):
                    grip = side * 2.213 + side * (j - 1.5) * 0.207
                    self.metal.rod(
                        f.p(grip, 5.382, 1.16), f.p(grip, 5.382, 2.18), 0.023, 0xD5C7A5, sides=7
                    )
                    for h in (1.24, 2.1):
                        self.metal.rod(
                            f.p(grip, 5.26, h), f.p(grip, 5.393, h), 0.022, 0x929288, sides=6
                        )
        for j in range(12):
            self.light.rod(
                f.p(j * 0.96 - 5.28, 5.812, 3.506),
                f.p(j * 0.96 - 5.28, 5.812, 3.548),
                0.046,
                0xFFECCD,
                sides=8,
            )
        f.box(0, 5.24, 2.907, 11.0, 0.124, 0.076, 0x8A9091, "metal")
        f.box(0, 5.41, 3.54, 12.05, 1.56, 0.318, 0xB4B5B0)
        self.block(-6.025, 6.025, 4.63, 6.19, 3.858, 3.54)
        for j in range(10):
            f.panel(-5.416 + j * 1.204, 6.205, 3.56, 1.194, 0.269, 0x868A89, "metal", 0xD0D0C9)
        self.metal.rod(f.p(0, 5.306, BASE), f.p(0, 5.306, 3.552), 0.272, 0xC7C6B9, sides=12)
        self.solid(Point(xy(0, 5.306)).buffer(0.272, quad_segs=4), 3.55, reuse=False)
        for j in range(3):
            top = BASE - j * 0.124
            front = 6.343 + j * 0.43
            poly = Polygon(
                [xy(u, v) for u, v in ((-6.75, 4.13), (6.75, 4.13), (6.75, front), (-6.75, front))]
            )
            self.data["steps"].append([outline(poly), round(top, 3)])
            f.mesh("slabs").floor(poly, top, 0xD1C5B4, 3.8)
            f.mesh("cement").walls(poly, top - 0.126, top, 0xB4AA9C, step=3.0, rows=0.05)
            f.box(0, front + 0.006, top - 0.032, 13.52, 0.019, 0.032, 0xEDE1CA)
        # Exposed sides of the landing are not tall enough to impede walking.
        for j in (-1.0, 1.0):
            for k in range(6):
                f.box(j * (4.08 + k * 0.43), 6.104, BASE + 0.001, 0.26, 0.198, 0.009, 0xD4BA85)
        # Clamp the notice case to the eighth inclined rib. Its wings follow
        # the tangent so the inner corner stays in front of the glass.
        case = f.at(*arc(8, 2.68, 0.372), 8 * SWEEP / (PANES / 2))
        for y in (2.24, 3.12):
            case.box(0, -0.129, y, 0.146, 0.23, 0.07, FRAME, "metal")
        case.box(0, 0, 2.16, 1.44, 0.086, 1.062, 0xD4D3C9, "metal")
        case.panel(0, 0.048, 2.19, 1.385, 0.986, 0xE8E6DD)
        case.panel(0, 0.055, 2.743, 1.385, 0.433, 0xAE302C)
        with TTFont("C:/Windows/Fonts/simhei.ttf", lazy=True) as font:
            for j, ch in enumerate("光盘行动"):

                def notice(x, y, z):
                    return case.p((j - 1.5) * 0.302 + x, z, 2.96 + y)

                relief(
                    self.stone,
                    glyph(font, ch, 0.222, 0.223),
                    notice,
                    0.056,
                    0.065,
                    0xFFF3D9,
                    0xC3B296,
                    False,
                )
        for n in range(3):
            case.panel(0, 0.054, 2.29 + n * 0.128, 1.22 - 0.14 * (n % 2), 0.032, 0x797C73)

    def planter(self, u, d, w, l, tree=False):
        f = self.main
        foot = Polygon(
            [
                xy(x, z)
                for x, z in (
                    (u - w / 2, d - l / 2),
                    (u + w / 2, d - l / 2),
                    (u + w / 2, d + l / 2),
                    (u - w / 2, d + l / 2),
                )
            ]
        )
        bed = foot.buffer(-0.254).buffer(0.254, quad_segs=4)
        self.solid(bed, 0.462, reuse=False)
        f.mesh("cement").walls(bed, 0.048, 0.414, 0xB8B7B0, step=2.3, rows=0.24)
        lip = bed.buffer(0.025)
        self.stone.walls(lip, 0.414, 0.46, 0xD1CDC4)
        self.stone.floor(lip.difference(bed.buffer(-0.18)), 0.46, 0xD5D0C5)
        f.mesh("grass").floor(bed.buffer(-0.178), 0.414, 0xC2AF92 if tree else 0xA4AE88, 1.7)
        for j in range(max(2, round(w / 0.55))):
            col = self.rng.choice((0xB79368, 0xD47D70, 0x9FAA7B, 0x83955B))
            x = u + (j - (round(w / 0.55) - 1) * 0.5) * 0.48
            self.m.place(
                "shrub", *f.p(x, d + 0.12, 0.36), self.rng.random() * pi, 0.51, 0.56, 0.49, col
            )

    def bollard(self, u, d):
        f = self.main
        radius = 0.307
        for j in range(7):
            low = -0.5 * pi + j * pi / 7
            high = low + pi / 7
            self.stone.rod(
                f.p(u, d, 0.376 + radius * sin(low)),
                f.p(u, d, 0.376 + radius * sin(high)),
                max(0.014, radius * cos(low)),
                0xB0ABA1 if j != 3 else 0x99877B,
                max(0.014, radius * cos(high)),
                sides=12,
                cap=False,
            )
        self.stone.rod(f.p(u, d, 0.055), f.p(u, d, 0.158), 0.244, 0x8C897F, sides=10)
        self.solid(Point(xy(u, d)).buffer(0.302, quad_segs=3), 0.683, reuse=False)

    def forecourt(self):
        f = self.main
        # The through-walk faces the intersection at the west end of the
        # market. Keep the right edge below the service lane, left of the dorm.
        cut = unary_union(
            [Polygon(poly).buffer(0.08) for _, _, poly, _, on in self.data["buildings"] if on]
        )
        court = Polygon(
            [
                xy(u, v)
                for u, v in (
                    (-20.3, -2.0),
                    (20.8, -1.27),
                    (31.0, 5.61),
                    (28.0, 20.3),
                    (23.6, 25.03),
                    (2.36, 40.0),
                    (-2.37, 29.0),
                    (-14.20, 13.88),
                    (-20.3, 10.0),
                )
            ]
        )
        court = court.difference(self.drive).difference(cut)
        court = court.buffer(-0.6, quad_segs=4).buffer(0.6, quad_segs=4)
        # Draw continuous rectangular stone strips rather than a line decal
        # projected over the drivable lane. The intersections are unioned once.
        self.data.setdefault("eastPaving", []).extend(outline(g) for g in rings(court))
        f.mesh("slabs").floor(court, 0.049, 0xE2DDD2, 4.8)
        bands = []
        for u in range(-18, 32, 6):
            bands.append(LineString((xy(u, -3), xy(u, 42))).buffer(0.141, cap_style=2))
        for d in range(9, 30, 6):
            bands.append(LineString((xy(-22, d), xy(34, d))).buffer(0.139, cap_style=2))
        for q in (0.43, 0.98):
            bands.append(court.buffer(-q).difference(court.buffer(-q - 0.118)))
        f.mesh("cement").floor(court.intersection(unary_union(bands)), 0.054, 0x908882, 3.8)
        # Retain the same destructible-tree slot and update both draw levels.
        src = (-1761.95, 20.68)
        dst = xy(14.92, 7.29)
        (row,) = [t for t in self.data["trees"] if hypot(t[0] - src[0], t[1] - src[1]) < 0.012]
        ((group, instance),) = [
            (k, a)
            for k in ("plane0", "plane1", "osmanthus")
            for a in self.m.instances.get(k, [])
            if hypot(a[0] - src[0], a[2] - src[1]) < 0.012
        ]
        # Reuse the sparse deciduous street-tree LOD pair at a sapling scale.
        sapling = "planeLanjiang0"
        assert sapling in self.m.defs
        self.m.instances[group].remove(instance)
        self.m.place(sapling, dst[0], 0.0, dst[1], -ANGLE + 0.13, 0.59, 0.691, 0.576)
        row[:3] = [round(dst[0], 2), round(dst[1], 2), 0.108]
        for k in ("bench", "bin", "shrub"):
            items = self.m.instances.get(k, [])
            items[:] = [a for a in items if not court.contains(Point(a[0], a[2]))]
        from east_street import park_cycles

        park_cycles(f, self.data, -10.9, 13.6, "02-1010")
        self.planter(14.92, 7.29, 4.32, 3.52, True)
        for u, d in ((-10.21, 10.45), (-6.9, 16.04), (7.2, 15.91), (14.91, 19.76)):
            self.planter(u, d, 1.49, 1.01)
        for u in (-5.4, -2.77, 7.58, 10.15, 12.72, 15.29, 17.86):
            self.bollard(u, 18.48)
        for u, d in ((-13.85, 7.3), (18.8, 10.82)):
            self.m.place("bench", *f.p(u, d, 0.05), -ANGLE, 1.0)
            self.block(u - 1.01, u + 1.01, d - 0.29, d + 0.29, 1.0, reuse=False)
        # Put a clear destination at the foot of the stairs on both maps.
        (place,) = [q for q in self.data["pois"] if q[0] == "东苑食堂"]
        place[1], place[2] = [round(v, 3) for v in xy(0, DEPTH + 2.65)]
        place[4] = round(ANGLE, 5)


def bake(pack, data, drive, slots):
    h = Canteen(pack, data, drive, slots)
    h.envelope()
    h.curtain()
    h.fins()
    h.portal()
    h.forecourt()
    assert not list(h.slots)
