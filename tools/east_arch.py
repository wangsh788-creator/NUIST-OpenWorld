"""First-generation Nanjing Institute of Meteorology gate in Nanqi Garden.

Measured proportions from the owner's south-facing elevation photo. Distances
and the path beyond the frame are estimates. The campus gateway on the
Meteorology Valley side is a separate structure. No textures from the photo.
"""

from itertools import pairwise
from math import sin, cos, pi, ceil, hypot
from pathlib import Path
from random import Random

import shapely as sh
from shapely.affinity import translate, scale
from shapely.geometry import Polygon, LineString, Point
from fontTools.ttLib import TTFont

from geometry import pair, xz, tint
from metro_front import Outlines


X, Z, YAW = -1840.0, 194.0, -0.125
STONE, CREAM, INSET = 0xE5DDCE, 0xEEE6D9, 0xD5CABD
STEEL, BRIGHT, SHADE = 0xB5BCC3, 0xDEE3E4, 0x7E8488
WINE, RED, GOLD = 0x770D22, 0xBA0F2C, 0xD9C498
PATH, DECK = 0.049, 0.537
POST, BASE = 1.84, 3.167
INNER, OUTER, HALF = 2.96, 3.52, 0.58
CENTRE = BASE - INNER * cos(HALF)
FRAME = 0.204


def xy(u, v):
    """u is the viewer's right, v points south towards the tunnel."""
    return xz(X, Z, YAW, u, v)


def pos(u, v, h):
    return pair(xy(u, v), h)


def rect(l, r, a, b):
    return Polygon([xy(u, v) for u, v in ((l, a), (r, a), (r, b), (l, b))])


def outline(poly):
    return [[round(x, 4), round(z, 4)] for x, z in list(poly.exterior.coords)[:-1]]


def glyph(face, char, w, h, weight=0.0):
    """Create one raised character, preserving its counters before extrusion."""
    chars = face.getGlyphSet()
    pen = Outlines(chars)
    chars[face.getBestCmap()[ord(char)]].draw(pen)
    shape = Polygon()
    for path in pen.paths:
        shape = shape.symmetric_difference(path)
    l, b, r, t = shape.bounds
    shape = scale(translate(shape, -(l + r) / 2, -(t + b) / 2), w / (r - l), h / (t - b), origin=(0, 0))
    if weight:
        shape = shape.buffer(weight, quad_segs=2, join_style="mitre")
    return sh.orient_polygons(sh.set_precision(shape.simplify(0.00125), 0.0005))


def relief(batch, shape, p, back, front, color, side, underside=True):
    for tri in sh.constrained_delaunay_triangles(shape).geoms:
        if tri.area < 1.0e-8:
            continue
        nodes = list(sh.orient_polygons(tri).exterior.coords)[:-1]
        batch.tri(*(p(x, y, front) for x, y in nodes), color)
        if underside:
            batch.tri(*(p(x, y, back) for x, y in reversed(nodes)), side)
    for piece in sh.get_parts(shape):
        if isinstance(piece, Polygon):
            for ring in (piece.exterior, *piece.interiors):
                for a, b in pairwise(ring.coords):
                    batch.quad(p(*a, back), p(*b, back), p(*b, front), p(*a, front), side)


class Garden:
    def __init__(self, m, data, drive):
        self.m = m
        self.data = data
        self.solids = data.setdefault("siteSolids", [])
        self.rng = Random(172911)
        self.road = drive.intersection(rect(-26, 22, -28, 17)).buffer(0.03)
        self.batch = {
            mat: m.at(X, Z, mat) for mat in ("solid", "metal", "slabs", "cement", "grass", "glow")
        }
        self.stone, self.steel = self.batch["solid"], self.batch["metal"]

    def box(self, u, v, y, w, d, h, col, mat="solid"):
        self.batch[mat].cube(*pos(u, v, y), w, h, d, col, YAW, True)

    def pipe(self, a, b, r=0.021, col=STEEL, n=7):
        self.steel.rod(pos(*a), pos(*b), r, col, sides=n, cap=False)

    def obstacle(self, poly, h, base=0.14):
        self.solids.append([outline(poly), round(h, 4), round(base, 4)])

    def weathering(self, u, w, depth, h, fade):
        # Subtle runoff and chips along the exposed front and side edges.
        for (x, v), (xx, vv) in pairwise(
            [(-w, -depth), (w, -depth), (w, depth), (-w, depth), (-w, -depth)]
        ):

            def edge(t, dy):
                return pos(u + (x + (xx - x) * t) * 1.005, (v + (vv - v) * t) * 1.005, h + dy)

            n = 19
            prev = fade * 0.23
            for j in range(n):
                tip = fade * self.rng.uniform(0.09, 1.0) ** 1.8
                a, b = j / n, (j + 1) / n
                f = self.rng.uniform(0.9, 1.045)
                corners = [edge(a, 0.0), edge(a, prev), edge(b, tip), edge(b, 0.0)]
                tones = [tint(c, f) for c in (0xA89F97, 0xCDC4BB, 0xD1C9C1, 0xAFA59C)]
                if fade < 0:
                    corners.reverse()
                    tones.reverse()
                self.stone.quad(*corners, tones[0], shade=tones)
                prev = tip

    def piers(self):
        texts = ("伟大的毛泽东思想万岁", "伟大的中国共产党万岁")
        with TTFont("C:/Windows/Fonts/msyhbd.ttc", fontNumber=0, lazy=True) as face:
            for u, word in zip((-POST, POST), texts):
                self.box(u, -0.022, 1.499, 0.748, 0.692, 2.942, STONE)
                # A projecting frame leaves a genuine shallow recess.
                self.box(u, 0.33, 1.563, 0.589, 0.021, 2.394, INSET)
                for sign in (-1, 1):
                    self.box(u + sign * 0.332, 0.353, 1.498, 0.084, 0.064, 2.946, CREAM)
                self.box(u, 0.353, 0.21, 0.58, 0.064, 0.33, CREAM)
                self.box(u, 0.353, 2.86, 0.58, 0.064, 0.218, CREAM)
                self.box(u, 0, 2.969, 0.774, 0.792, 0.04, 0xBFB6A9)
                self.box(u, 0, 3.033, 0.985, 0.985, 0.119, STONE)
                self.box(u, 0, 3.118, 0.742, 0.738, 0.084, 0xE0D8CE)
                self.weathering(u, 0.374, 0.385, 0.055, 0.075)
                self.weathering(u, 0.4925, 0.4925, 3.091, -0.072)
                self.obstacle(rect(u - 0.374, u + 0.374, -0.368, 0.385), 2.97)
                self.obstacle(rect(u - 0.493, u + 0.493, -0.493, 0.493), 3.156, 2.95)
                for i, char in enumerate(word):

                    def project(x, y, d):
                        return pos(u + x, d, 2.573 - i * 0.222 + y)

                    relief(
                        self.stone,
                        glyph(face, char, 0.303, 0.184, 0.0025),
                        project,
                        0.339,
                        0.376,
                        RED,
                        WINE,
                        False,
                    )

    def crown(self):
        """Six radial bays, two sets of chords, openwork end boxes."""

        def node(t, r, d):
            return r * sin(t), d, CENTRE + r * cos(t)

        angles = [HALF * (i / 3 - 1) for i in range(7)]
        for d in (-FRAME, FRAME):
            for radius in (INNER, OUTER):
                for i in range(36):
                    a, b = HALF * (i / 18 - 1), HALF * ((i + 1) / 18 - 1)
                    self.pipe(node(a, radius, d), node(b, radius, d), 0.024, BRIGHT, 9)
            for t in angles:
                self.pipe(node(t, INNER, d), node(t, OUTER, d), 0.022, STEEL, 8)
        for t in angles:
            for radius in (INNER, OUTER):
                self.pipe(node(t, radius, -FRAME), node(t, radius, FRAME), 0.019)
        for a, b in pairwise(angles):
            for r, s in ((INNER, OUTER), (OUTER, INNER)):
                self.pipe(node(a, r, -FRAME), node(b, s, -FRAME), 0.0125, SHADE)
                self.pipe(node(a, r, FRAME), node(b, s, FRAME), 0.0115, STEEL)
                self.pipe(node(a, r, -FRAME), node(b, r, FRAME), 0.012, STEEL)
            l, r = INNER * sin(a), INNER * sin(b)
            self.obstacle(
                rect(l, r, -FRAME - 0.04, FRAME + 0.085),
                CENTRE + OUTER * cos(min(abs(a), abs(b))) + 0.029,
                CENTRE + INNER * cos(max(abs(a), abs(b))) - 0.025,
            )
        for s in (-1, 1):
            u = OUTER * sin(HALF)
            h = CENTRE + OUTER * cos(HALF)
            for d in (-FRAME, FRAME):
                self.pipe((s * INNER * sin(HALF), d, BASE), (s * u, d, BASE), 0.022, BRIGHT)
                self.pipe((s * u, d, BASE), (s * u, d, h), 0.018)
                for j, (a, b, c, e) in enumerate(
                    ((u, 2.706, BASE, h), (u + 0.151, 2.555, BASE + 0.145, h - 0.145))
                ):
                    vertices = [(s * x, d, y) for x, y in ((a, c), (b, c), (b, e), (a, e), (a, c))]
                    for start, end in pairwise(vertices):
                        self.pipe(start, end, 0.021 if not j else 0.019, BRIGHT)
                    if j:
                        for start, end in zip(last[:-1], vertices[:-1]):
                            self.pipe(start, end, 0.012)
                    last = vertices
            for x in (u, 2.706):
                for y in (BASE, h):
                    self.pipe((s * x, -FRAME, y), (s * x, FRAME, y), 0.02)
            for x in (1.704, 2.106):
                self.box(s * x, 0, 3.157, 0.124, 0.482, 0.025, SHADE, "metal")
            self.obstacle(
                rect(s * INNER * sin(HALF), s * 2.706, -0.226, 0.226), h + 0.023, BASE - 0.023
            )
        # Thin gold supports and deep red raised letters rotate independently
        # with each truss bay. A full back plate reads from the garden too.
        family = Path("C:/Windows/Fonts/STXINWEI.TTF")
        with TTFont(family if family.exists() else "C:/Windows/Fonts/simkai.ttf", lazy=True) as face:
            for i, char in enumerate("南京气象学院"):
                t = (angles[i] + angles[i + 1]) / 2

                def project(x, y, d):
                    u, v, h = node(t, (INNER + OUTER) / 2 - 0.016 + y, d)
                    return pos(u + x * cos(t), v, h - x * sin(t))

                plate = Polygon([(-0.21, -0.209), (0.21, -0.209), (0.21, 0.209), (-0.21, 0.209)])
                relief(self.steel, plate, project, 0.212, 0.225, GOLD, 0xB4A276)
                relief(
                    self.stone,
                    glyph(face, char, 0.393, 0.393, 0.0045),
                    project,
                    0.224,
                    0.269,
                    0xBE1735,
                    WINE,
                    False,
                )

    def rail(self, a, b):
        u, v, h = a
        du, dv, dh = (q - p for p, q in zip(a, b))

        def at(t, dy):
            return u + t * du, v + t * dv, h + t * dh + dy

        length = hypot(du, dv)
        n = ceil(length / 1.76)
        for dy, r, col in ((0.127, 0.015, STEEL), (0.754, 0.016, STEEL), (0.961, 0.033, BRIGHT)):
            self.pipe(at(0, dy), at(1, dy), r, col, 8)
        for j in range(n + 1):
            self.pipe(at(j / n, -0.037), at(j / n, 0.962), 0.027, STEEL, 7)
            self.pipe(at(j / n, -0.023), at(j / n, 0.059), 0.047, SHADE)
            if j == n:
                break
            count = ceil(length / n / 0.162)
            for k in range(1, count):
                t = (j + k / count) / n
                self.pipe(at(t, 0.127), at(t, 0.754), 0.011, STEEL, 4)
            x, z, y = at(j / n, 0.0)
            self.obstacle(
                rect(
                    min(x, x + du / n) - 0.052,
                    max(x, x + du / n) + 0.052,
                    min(z, z + dv / n) - 0.052,
                    max(z, z + dv / n) + 0.052,
                ),
                y + max(0, dh / n) + 0.99,
            )

    def approach(self):
        # The north retaining wall of the existing underpass runs along
        # v=7.35. The walk bends WEST and reaches grade before the boulevard.
        for s in (-1, 1):
            self.rail((s * 3.24, 3.01, PATH), (s * 3.24, 4.25, DECK))
        for i in range(3):
            v = 3.06 + 0.38 * i
            h = PATH + (i + 1) * (DECK - PATH) / 4
            self.box(0, v + 0.19, h / 2, 6.6, 0.38, h, 0xC8C1B5)
            self.box(0, v + 0.037, h, 6.53, 0.041, 0.007, 0xEEE9DF)
            self.data.setdefault("steps", []).append(
                [outline(rect(-3.3, 3.3, v - 0.003, v + 0.383)), h + 0.008]
            )
        self.box(-4.6, 5.49, DECK / 2, 15.8, 2.58, DECK, 0xBEAFA2)
        self.batch["slabs"].floor(rect(-12.5, 3.3, 4.20, 6.78), DECK + 0.003, 0xE2DCD5, 4.3)
        self.data["steps"].append([outline(rect(-12.505, 3.3, 4.197, 6.78)), DECK + 0.008])
        self.rail((3.24, 4.25, DECK), (3.24, 6.71, DECK))
        self.rail((-12.50, 6.71, DECK), (3.24, 6.71, DECK))
        self.rail((-12.50, 4.25, DECK), (-3.24, 4.25, DECK))
        for k in range(34):
            for j in (0, 1):
                self.box(
                    -3.075 + k * 0.186, 4.44 + j * 0.14, DECK + 0.009, 0.048, 0.048, 0.013, 0x938778
                )

        # A gentle alternative to the steps. Ground and geometry are derived
        # from the very same endpoints, to avoid a ledge on either landing.
        a, b = -17.45, -12.50
        ramp = rect(a, b, 4.20, 6.78)

        def slope(x, z):
            u, _ = xz(0, 0, -YAW, x - X, z - Z)
            return PATH + (u - a) * (DECK - PATH) / (b - a)

        self.batch["slabs"].floor(ramp, 0.003, 0xE2DCD5, 4.3, fn=slope)
        self.data.setdefault("siteFloors", []).append(
            [*xy(a + 0.12, 5.49), PATH + 0.008, *xy(b - 0.12, 5.49), DECK + 0.008, 2.53]
        )
        for v in (4.20, 6.78):
            p = [pos(a, v, 0.012), pos(a, v, PATH), pos(b, v, DECK), pos(b, v, 0.012)]
            self.stone.quad(*(p if v < 5 else p[::-1]), 0xB3ADA1)
            w = 4.25 if v < 5 else 6.71
            self.rail((a, w, PATH), (b, w, DECK))
        landing = rect(-20.79, a, 4.20, 12.54).difference(self.road)
        self.batch["slabs"].floor(landing, PATH, 0xE1D8CC, 4.3)
        # North walk also meets the ground-level garden path on this side.
        self.batch["slabs"].floor(rect(-20.79, a, -2.61, 4.20), PATH - 0.006, 0xE1D8CC, 4.3)

    def court(self):
        # Travertine bands change direction where the court meets the garden.
        apron = rect(-4.26, 4.26, -1.74, 3.06)
        self.batch["slabs"].floor(apron, PATH, 0xEDE2D5, 4.4)
        for i in range(-3, 4):
            self.stone.floor(
                rect(i * 1.355 - 0.103, i * 1.355 + 0.103, -1.74, 3.06), PATH + 0.005, 0xA3897B
            )
        for v in (-1.68, 3.01):
            self.stone.floor(rect(-4.26, 4.26, v - 0.04, v + 0.04), PATH + 0.009, 0xA28F84)
        controls = [
            (0, -1.74),
            (0, -3.24),
            (3.82, -6.94),
            (2.66, -10.9),
            (-1.6, -12.6),
            (-8.56, -12.29),
            (-12.86, -10.16),
            (-14.7, -3.67),
            (-17.54, -1.1),
            (-19.14, -1.1),
        ]
        for _ in range(3):
            controls = (
                [controls[0]]
                + [
                    (u + (x - u) * k, v + (z - v) * k)
                    for (u, v), (x, z) in pairwise(controls)
                    for k in (0.25, 0.75)
                ]
                + [controls[-1]]
            )
        path = LineString([xy(u, v) for u, v in controls]).simplify(0.005)
        border = path.buffer(1.53, cap_style="flat")
        walk = path.buffer(1.425, cap_style="flat")
        self.batch["cement"].floor(border, PATH - 0.005, 0x756A5F, 2.51)
        self.batch["slabs"].floor(walk, PATH, 0xE8DECE, 4.4)
        self.stone.floor(walk.difference(path.buffer(1.309)), PATH + 0.006, 0x9C867A)
        for j in range(int(path.length / 1.38)):
            s = j * 1.38 + 0.28
            p = path.interpolate(s)
            q = path.interpolate(s + 0.08)
            dx, dz = (q.x - p.x) / 0.08, (q.y - p.y) / 0.08
            stripe = Polygon(
                [
                    (p.x + dx * a - dz * b, p.y + dz * a + dx * b)
                    for a, b in ((0, -1.43), (0, 1.43), (0.179, 1.43), (0.179, -1.43))
                ]
            )
            self.stone.floor(stripe.intersection(walk), PATH + 0.008, 0xA38D82)
        # Short concentric runs of two-tier stone seating follow the bend.
        for offset, n0, n1 in ((1, 13, 33), (-1, 11, 38)):
            for k in range(2):
                nodes = []
                for i in range(n0, n1 + 1):
                    s = i * 0.33
                    p, q = path.interpolate(s), path.interpolate(s + 0.06)
                    nx, nz = (p.y - q.y) / 0.06, (q.x - p.x) / 0.06
                    distance = offset * (1.65 + k * 0.406)
                    nodes.append((p.x + nx * distance, p.y + nz * distance))
                bed = LineString(nodes).buffer(0.194, cap_style="flat", join_style="mitre")
                h = PATH + (k + 1) * 0.176
                self.stone.walls(bed, 0.016, h, 0xC2BFB5)
                self.stone.walls(bed.buffer(0.004), h - 0.06, h - 0.041, 0x9E9B92)
                self.batch["cement"].floor(bed, h, 0xE9E5DD, 3.7)
                self.data["steps"].append([outline(bed.buffer(0.012)), h + 0.008])
        lawn = rect(-18.03, 12.14, -18.28, 4.2).difference(
            sh.union_all(
                [apron, border, rect(-3.31, 3.31, 3.06, 4.22), rect(-20.79, -17.45, -2.61, 4.20)]
            )
        )
        self.batch["grass"].floor(lawn, 0.014, 0xD6E5BA, 5.65)

    def screen(self):
        # Small lattice openings in the white return wall visible through
        # the arch. This is the inner garden wall, not a security perimeter.
        v = -17.4
        for i in range(-2, 3):
            u = i * 4

            def project(x, y, d):
                return pos(u + x, v + d, 1.205 + y)

            panel = Polygon([(-2, -1.0), (2, -1.0), (2, 1.0), (-2, 1.0)])
            window = Point(0, 0.06).buffer(0.572, quad_segs=2)
            relief(
                self.stone,
                sh.orient_polygons(panel.difference(window)),
                project,
                -0.13,
                0.13,
                0xEEEBE2,
                0xE0E0D6,
            )
            for angle in (-0.67, 0.67):
                for j in range(-3, 4):
                    strand = LineString([xz(0, 0.06, angle, k, 0.146 * j) for k in (-1, 1)])
                    cut = strand.intersection(window.buffer(0.035))
                    self.pipe(
                        *[(u + x, v + angle * 0.019, 1.205 + y) for x, y in cut.coords],
                        0.013,
                        0x575956,
                        4,
                    )
            for side in (-1, 1):
                self.box(u + 1.975 * side, v, 1.22, 0.06, 0.327, 2.15, STONE)
        self.box(0, v, 0.129, 20, 0.365, 0.263, 0x827A6E)
        self.box(0, v, 0.284, 20, 0.379, 0.051, 0x57585A)
        self.box(0, v, 2.201, 20.15, 0.373, 0.102, 0x4D5152)
        self.box(0, v, 2.276, 20.23, 0.649, 0.094, 0x656765)
        self.box(0, v, 2.327, 20.24, 0.182, 0.088, 0x4C4F50)
        for i in range(-57, 58):
            x = i * 0.176
            for s in (-1, 1):
                self.pipe((x, v, 2.352), (x, v + s * 0.35, 2.272), 0.046, 0x57595A, 5)
        self.obstacle(rect(-10, 10, v - 0.164, v + 0.164), 2.373)

    def planted_edges(self):
        # Low shrubs have no solid trunks. Preserve every numbered tree and
        # lamp from the surrounding street; keep both foreground approaches clear.
        for start, end, n, sy in [
            ((-12.4, -15.1), (10.0, -15.5), 23, 1.3),
            ((-7.7, -8.53), (-3.44, -8.45), 7, 1.0),
            ((-10.8, -6.37), (-10.65, 0.65), 9, 0.832),
            ((7.1, -12.45), (6.3, 1.93), 16, 1.2),
            ((-17.2, -5.35), (-15.9, -10.5), 7, 1.22),
            ((-15.94, 2.9), (-5.2, 2.8), 13, 0.64),
        ]:
            for j in range(n):
                t = j / (n - 1)
                u, v = (p + (q - p) * t + self.rng.uniform(-0.243, 0.243) for p, q in zip(start, end))
                size = self.rng.uniform(0.69, 1.08)
                col = self.rng.choice((0xB2D391, 0x88AF78, 0x6A925B, 0xAFD3A9))
                self.m.place(
                    "shrub",
                    *pos(u, v, 0.011),
                    self.rng.random() * pi,
                    size,
                    sy * self.rng.uniform(0.7, 1.3),
                    size,
                    col,
                )
        for u, v in ((-2.01, -3.48), (3.047, -2.85), (-5.52, -10.45), (-12.02, -4.09)):
            self.box(u, v, 0.175, 0.091, 0.091, 0.337, 0x505E66, "metal")
            self.box(u, v, 0.355, 0.086, 0.086, 0.068, 0xF1DCAC, "glow")
            self.box(u, v, 0.397, 0.129, 0.129, 0.03, STEEL, "metal")
            self.obstacle(rect(u - 0.054, u + 0.054, v - 0.054, v + 0.054), 0.412)
        u, v = 4.9, -10.71
        self.box(u, v, 1.498, 0.19, 0.213, 2.986, 0x51585D, "metal")
        self.box(u - 0.385, v, 2.976, 0.947, 0.212, 0.109, 0x646C71, "metal")
        self.box(u - 0.454, v, 2.914, 0.684, 0.135, 0.018, 0xFFE4AA, "glow")
        self.box(u, v + 0.11, 1.662, 0.112, 0.014, 0.886, 0xE1C377, "glow")
        self.obstacle(rect(u - 0.101, u + 0.101, v - 0.107, v + 0.107), 3.028)
        self.obstacle(rect(u - 0.864, u + 0.101, v - 0.107, v + 0.107), 3.028, 2.906)


def bake(m, D, dr):
    garden = Garden(m, D, dr)
    garden.piers()
    garden.crown()
    garden.approach()
    garden.court()
    garden.screen()
    garden.planted_edges()
