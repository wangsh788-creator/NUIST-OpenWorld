"""Swan Lake island and the two walks near the west stadium.

Reference points 10263, 10265, 10323 on the campus guide. Existing
bridges, service roads and the water collision line remain the controls.
"""

from math import sin, cos, pi, radians
from random import Random

from shapely import STRtree, contains_xy, prepare
from shapely.geometry import Point, Polygon, LineString, box
from shapely.ops import unary_union

from survey_frame import Frame, contour, move_fixtures
from survey_planting import curve

IVORY = 0xF4F1E5
STONE = 0xCCC0AE
CAP = 0x394650
WOOD = 0x854637
RED = 0x96382A


def _disc(g, r, y, color, mat="slabs"):
    pad = Point(g.x, g.z).buffer(r, quad_segs=32)
    g.batch(mat).floor(pad, y, color, 4.6)
    return pad


def _stone_letters(g, words, height, size, front):
    from east_arch import glyph, relief
    from central_detail import relief_font

    font = relief_font("simkai")
    for i, word in enumerate(words):
        outline = glyph(font, word, size, size, 0.006)
        u = (i - (len(words) - 1) / 2) * size * 1.23
        relief(
            g.batch("solid"),
            outline,
            lambda x, y, z: g.pos(u + x, front + z, height + y),
            -0.009,
            0.019,
            0xB3291E,
            0x611D13,
        )


def _bench(g):
    for side in (-1, 1):
        g.box(side * 0.78, 0, 0.126, 0.51, 0.077, 0.49, CAP, "metal")
        g.box(side * 0.78, -0.21, 0.083, 0.072, 0.4, 0.985, CAP, "metal")
    for j in range(4):
        g.box(0, (j - 1.5) * 0.145, 2.1, 0.132, 0.462, 0.544, 0xB27B50)
    for j in range(2):
        g.box(0, -0.196, 2.1, 0.091, 0.687 + j * 0.161, 0.821 + j * 0.161, 0xAE754B)
    g.barrier(0, 0, 2.08, 0.53, 0.083, 0.92)


def _moon_gate(f, w):
    # Spandrels surrounding a real pierced opening, lit from both sides.
    for i in range(24):
        pts = []
        for t in (i * pi / 12, (i + 1) * pi / 12):
            x, y = cos(t), sin(t)
            reach = min(0.5 * w / max(1.0e-6, abs(x)), 1.05 / max(1.0e-6, abs(y)))
            pts.append(((0.689 * x, 0.689 * y + 1.67), (x * reach, 1.67 + y * reach)))
        (p, q), (r, s) = pts
        for side in (1, -1):
            poly = [(x, side * 0.169, y) for x, y in (p, q, s, r)]
            f.quad(*(poly if side == 1 else reversed(poly)), IVORY)
        f.quad((p[0], -0.169, p[1]), (p[0], 0.169, p[1]), (r[0], 0.169, r[1]), (r[0], -0.169, r[1]), CAP)
        f.line((p[0], 0.166, p[1]), (r[0], 0.166, r[1]), 0.056, 0x687075)
    f.box(0, 0, w, 0.34, 0.091, 0.62, IVORY)


def _garden_wall(g, side):
    # Leave two breaks in the wings opposite the footbridge approaches.
    for j in range(3):
        theta = side * (0.217 + 0.133 * j)
        f = g.wing(17.48 * sin(theta), -17.48 * cos(theta), theta)
        w = 2.35
        if j == 2:
            _moon_gate(f, w)
        else:
            f.box(0, 0, w, 0.352, 0.085, 1.123, IVORY)
            f.box(0, 0, w, 0.353, 2.245, 2.72, IVORY)
            for end in (-1, 1):
                f.box(end * 0.989, 0, 0.373, 0.37, 1.123, 2.245, IVORY)
                f.box(end * 0.839, 0, 0.078, 0.415, 1.056, 2.305, CAP)
            for top in (1.123, 2.245):
                f.box(0, 0, 1.73, 0.48, top - 0.045, top + 0.045, CAP)
            for m in range(-2, 3):
                f.box(m * 0.267, 0, 0.028, 0.051, 1.15, 2.219, 0x36524F, "metal")
            for y in (1.36, 2.01):
                f.box(0, 0, 1.7, 0.05, y, y + 0.033, 0x36524F, "metal")
        f.box(0, 0, w + 0.07, 0.541, 2.72, 2.826, 0x526069)
        f.box(0, 0, w + 0.08, 0.31, 2.826, 2.94, CAP)
        f.box(0, 0, w + 0.06, 0.39, 0.09, 0.28, 0x959C95)
        for k in range(-7, 8):
            f.line((k * 0.151, -0.26, 2.829), (k * 0.151, 0.26, 2.829), 0.036, 0x344149, sides=5)
        f.barrier(0, 0, w, 0.37, 0.0, 2.92)
        f.box(0, 0.945, w + 0.065, 1.41, 0.075, 0.341, 0x8F8882)
        f.barrier(0, 0.945, w, 1.41, 0.0, 0.686)


def _paving(g):
    from geometry import tint

    rng = Random(791)
    floor = g.batch()
    _disc(g, 17.92, 0.105, 0xAC9188, "solid")
    _disc(g, 1.9, 0.108, 0xDDC4B6, "solid")
    for band in range(16):
        inner = 1.9 + band + 0.01
        outer = inner + 0.978
        count = round(pi * (inner + outer) / 1.23)
        for j in range(count):
            a = (j + 0.5 * (band % 2)) * 2 * pi / count
            b = a + 2 * pi / count - 0.009 / inner

            def tile(r, t):
                return g.pos(r * cos(t), r * sin(t), 0.108)

            floor.quad(
                tile(inner, a),
                tile(inner, b),
                tile(outer, b),
                tile(outer, a),
                tint(0xCEACA1, rng.uniform(0.954, 1.02)),
            )


def _azalea(root):
    g = root.site(-2704.9, 478.1)
    rng = Random(551)
    for side in (-1, 1):
        for j in range(3):
            theta = side * (0.217 + 0.133 * j)
            f = g.wing(17.48 * sin(theta), -17.48 * cos(theta), theta)
            for k in range(7):
                u, v = (k - 3) * 0.33, 0.982 + 0.135 * sin(k * 2)
                x, z = f.xy(u, v)
                f.pack.place(
                    "shrub", x, 0.27, z, k * 0.77, 0.71, 0.69, 0.79, (0xF89D84, 0xDC8E90, 0xF87561)[k % 3]
                )
                for i in range(12):
                    x = u + rng.uniform(-0.24, 0.24)
                    z = v + rng.uniform(-0.31, 0.38)
                    y = rng.uniform(0.54, 0.79)
                    f.line(
                        (x, z, y - 0.05),
                        (x + 0.02, z, y + 0.071),
                        0.083,
                        rng.choice((0xB33F37, 0xD08468, 0xAB3235)),
                        "solid",
                        sides=5,
                    )


def _island(root):
    g = root.wing(-2704.9, 478.1)
    pad = _disc(g, 19.72, 0.102, 0xA19B99)
    _disc(g, 19.01, 0.103, 0xC4B2A3, "solid")
    _paving(g)
    g.data["steps"].append([contour(pad), 0.108])
    g.data.setdefault("plazas", []).append(["天鹅湖音乐台", contour(pad)])
    for r in (3.05, 3.33, 16.68, 17.12):
        g.batch("paint").stroke(
            [g.xy(r * cos(i * pi / 64), r * sin(i * pi / 64)) for i in range(129)], 0.113, 0.061, 0xAB9385
        )
    for j in range(24):
        a = pi * j / 12
        g.batch("paint").stroke([g.xy(r * cos(a), r * sin(a)) for r in (3.34, 16.68)], 0.113, 0.033, 0xB9A494)
    for side in (-1, 1):
        _garden_wall(g, side)
        _bench(g.wing(side * 14.78, -6.96, side * 0.93))
        _bench(g.wing(side * 16.29, 0.62, side * 1.58))
    g.pin("天鹅湖音乐台", 0.26, 7.33, 0, "spot")
    # The waterside rail follows the existing bank. The southern lip
    # reaches the old road end without blocking the two accessible ramps.
    lip = Point(*g.xy(0, 0)).buffer(20.17, quad_segs=32)
    g.batch("solid").floor(lip.difference(pad), 0.096, 0xB4AF9F, 4.0)
    g.batch().walls(lip, -0.07, 0.094, 0x827972)
    g.path(
        "access-stage",
        [(0, -17.7), (0, -6.8), (0.26, 7.33), (1.48, 16.39)],
        4.14,
        height=0.097,
        color=0xCEBEB3,
    )
    # This route follows the surveyed centrelines on both sides of the island.
    root.path(
        "access-island-crossing",
        [
            (-2785.99, 452.89),
            (-2780.94, 449.69),
            (-2776.95, 447.48),
            (-2772.65, 442.82),
            (-2768.42, 440.25),
            (-2763.11, 439.93),
            (-2756.34, 440.18),
            (-2751.47, 441.76),
            (-2745.21, 447.73),
            (-2740.19, 456.22),
            (-2734.11, 462.77),
            (-2726.52, 464.28),
            (-2719.58, 468.1),
            (-2714.0, 470.4),
            (-2705.0, 471.48),
            (-2694.37, 469.79),
            (-2683.14, 467.46),
            (-2679.46, 468.24),
            (-2666.87, 466.4),
            (-2655.16, 463.88),
        ],
        2.59,
        height=0.078,
        color=0xC5BCAB,
    )
    return lip


def _pergola(root):
    g = root.wing(-2713.55, 415.28, -0.044)
    g.slab(0, 0, 21.65, 20.8, 0.086, 0xD2C8B4)
    for side in (-1, 1):
        f = g.wing(6.76 * side, 0)
        f.slab(0, 0, 6.51, 18.8, 0.094, 0xE1D9C9)
        for v in (-8.0, -4.0, 0.0, 4.0, 8.0):
            for u in (-2.49, 2.49):
                f.box(u, v, 0.48, 0.48, 0.061, 0.57, 0x8B877B)
                f.box(u, v, 0.284, 0.296, 0.53, 3.08, WOOD)
                f.box(u, v, 0.423, 0.463, 2.85, 3.17, 0x793B28)
                f.barrier(u, v, 0.481, 0.48, 0.0, 3.21)
            f.box(0, v, 6.23, 0.294, 3.12, 3.37, WOOD)
        for u in (-2.49, 2.49):
            f.box(u, 0, 0.245, 18.22, 3.23, 3.52, 0x753921)
        for j in range(-16, 17):
            f.box(0, 0.518 * j, 6.2, 0.147, 3.47, 3.65, 0x925239)
        for v in (-6.0, 0.0, 6.0):
            _bench(f.wing(1.89 * side, v, side * pi / 2))
        f.barrier(0, 0, 6.2, 18.22, 3.13, 3.66)
        f.path(
            "access-island-arbor-" + ("east" if side == 1 else "west"),
            [(0.0, -10.0), (0.0, 10.0)],
            2.12,
            height=0.09,
        )
    root.path(
        "access-island-axis",
        [
            (-2714.39, 396.32),
            (-2713.53, 416.88),
            (-2711.35, 432.06),
            (-2711.35, 440.61),
            (-2709.33, 451.69),
            (-2705.95, 460.89),
            (-2704.9, 471.48),
        ],
        3.93,
        height=0.087,
        color=0xDFD7C5,
    )
    return g.rect(0, 0, 22.5, 21.2)


def _rock(g, levels, color, top, seed):
    # Rough stone cross sections, with a broad flat face left for lettering.
    rng = Random(seed)
    prev = None
    for dx, dz, w, d, h in levels:
        pts = [
            g.pos(dx + u * w, dz + v * d, h + (0.085 * rng.random() if v < 0.99 else 0))
            for u, v in (
                (-1.0, 0.37),
                (-0.74, 1),
                (0.71, 1),
                (1, 0.41),
                (0.94, -0.58),
                (0.44, -1),
                (-0.67, -0.89),
                (-0.92, -0.5),
            )
        ]
        if prev:
            for i in range(8):
                j = (i + 1) % 8
                g.batch().quad(prev[i], prev[j], pts[j], pts[i], color)
        prev = pts
    for i in range(8):
        g.batch().tri(pts[i], pts[(i + 1) % 8], g.pos(dx, dz, h + 0.067), top)


def _grove(root):
    g = root.wing(-2890.5, 677.3, radians(68.0))
    pad = _disc(g, 7.6, 0.084, 0x8E948F)
    _disc(g, 7.18, 0.089, 0xDCD8C9)
    _disc(g, 5.51, 0.093, 0xA2A497)
    _disc(g, 5.21, 0.098, 0xDFDDCF)
    g.data["plazas"].append(["院士林", contour(pad)])
    g.slab(0, -0.14, 6.55, 3.08, 0.104, 0xB1AC98)
    _rock(
        g,
        [
            (0, 0, 2.59, 0.85, 0.09),
            (0.083, 0.027, 2.24, 0.823, 1.27),
            (0.19, -0.02, 1.97, 0.723, 1.65),
            (0.31, -0.24, 0.84, 0.25, 1.81),
        ],
        0xD1C2A3,
        0xE8D8BB,
        33,
    )
    g.barrier(0, 0, 4.76, 1.67, 0.0, 1.76)
    _stone_letters(g, "院士林", 0.831, 0.57, 0.857)
    for side in (-1, 1):
        _bench(g.wing(side * 5.84, -0.66, side * 1.67))
    g.pin("院士林", 0, 4.57, 0, "spot")
    g.path("access-grove", [(0.0, 4.57), (0.0, 15.96)], 3.55, height=0.093)
    # Lightly staked young trees, spaced around the public walk.
    return pad


def _poet(root):
    g = root.wing(-2758.5, 623, 0.184)
    pad = _disc(g, 4.45, 0.082, 0xB2B5A9)
    _disc(g, 3.96, 0.093, 0xDAD5C6)
    g.data["plazas"].append(["李白雕像", contour(pad)])
    g.box(0, 0, 3.73, 2.57, 0.072, 0.244, 0x797B70)
    g.box(0, 0, 3.15, 2.04, 0.244, 0.39, 0xA3A39A)
    g.box(0, 0, 2.93, 1.87, 0.39, 1.18, 0x5A605E)
    g.barrier(0, 0, 3.24, 2.19, 0.0, 4.97)
    # Original faceted bronze study of the steep rock and flowing sleeve.
    bronze = 0x594E42
    edge = 0x716052
    _rock(
        g,
        [
            (0.46, 0, 0.81, 0.72, 1.18),
            (0.69, 0, 0.62, 0.55, 2.83),
            (1.39, -0.19, 0.68, 0.48, 3.78),
            (1.51, -0.21, 0.61, 0.43, 4.03),
            (1.37, -0.37, 0.31, 0.27, 4.23),
        ],
        0x564D41,
        edge,
        14,
    )

    def metal(start, end, r1, r2, col=bronze):
        g.batch().rod(g.pos(*start), g.pos(*end), r1, col, rb=r2, sides=12)

    # Each horizontal section is slightly rotated and fluted.
    # Let the hem and the wide sleeves fold into the rock at the base.
    def mantle(levels, folds, seed):
        from geometry import tint

        rng = Random(seed)
        prev = None
        n = 36
        for x, z, y, w, d, twist, ripple, slant in levels:
            ring = []
            for i in range(n):
                a = -2 * pi * i / n
                r = 1 + ripple * (sin(a * folds + twist) + 0.22 * cos(a * 3)) + 0.022 * rng.random()
                ring.append(
                    g.pos(x + w * r * cos(a), z + d * r * sin(a), y + slant * cos(a) + 0.009 * sin(5 * a))
                )
            if prev:
                for i in range(n):
                    j = (i + 1) % n
                    col = tint(bronze, rng.uniform(0.83, 1.16))
                    g.batch().quad(prev[i], prev[j], ring[j], ring[i], col)
            prev = ring
        for i in range(n):
            g.batch().tri(ring[i], ring[(i + 1) % n], g.pos(x, z, y + 0.023), bronze)

    mantle(
        [
            (-0.22, 0.12, 1.14, 0.81, 0.64, 0, 0.14, 0.05),
            (-0.265, 0.077, 1.5, 0.74, 0.55, 0.21, 0.19, 0.12),
            (-0.356, 0.105, 2.15, 0.568, 0.476, 1.17, 0.18, 0.06),
            (-0.396, 0.114, 2.63, 0.486, 0.41, 1.4, 0.11, -0.04),
            (-0.47, 0.13, 2.94, 0.412, 0.36, 1.65, 0.14, -0.08),
            (-0.526, 0.095, 3.37, 0.521, 0.345, 0.7, 0.091, -0.077),
            (-0.601, 0.077, 3.85, 0.5, 0.34, 1.1, 0.12, -0.008),
            (-0.624, 0.061, 4.02, 0.311, 0.217, 1.25, 0.085, 0.04),
            (-0.664, 0.082, 4.16, 0.175, 0.174, 1.45, 0.1, 0.07),
        ],
        8,
        25,
    )
    mantle(
        [
            (-1.14, 0.035, 1.5, 0.067, 0.069, 0.52, 0.23, -0.023),
            (-1.336, 0.056, 1.964, 0.383, 0.216, 0.7, 0.27, -0.21),
            (-1.429, 0.029, 2.641, 0.521, 0.269, 0.62, 0.17, -0.157),
            (-1.469, 0.009, 2.96, 0.57, 0.316, 0.43, 0.091, -0.079),
            (-1.375, 0.035, 3.21, 0.627, 0.266, 0.2, 0.072, 0.085),
            (-0.922, 0.061, 3.755, 0.221, 0.213, 0.45, 0.101, 0.049),
            (-0.778, 0.043, 3.896, 0.124, 0.157, 0.625, 0.12, 0.01),
        ],
        5,
        63,
    )
    mantle(
        [
            (0.18, -0.018, 2.13, 0.098, 0.065, 0.069, 0.14, 0),
            (0.355, 0.26, 2.61, 0.32, 0.178, 0.971, 0.193, 0.32),
            (0.377, 0.219, 3.09, 0.431, 0.25, 1.53, 0.163, 0.23),
            (0.215, 0.18, 3.53, 0.624, 0.32, 2.612, 0.14, 0.08),
            (0.13, 0.137, 3.79, 0.671, 0.22, 2.214, 0.14, 0.07),
            (-0.229, 0.158, 3.92, 0.252, 0.1, 2.61, 0.2, 0),
        ],
        6,
        18,
    )
    mantle(
        [
            (-0.737, 0.148, 4.117, 0.109, 0.173, 0.04, 0.015, -0.019),
            (-0.731, 0.113, 4.246, 0.197, 0.192, 0.05, 0.014, 0.091),
            (-0.715, 0.079, 4.428, 0.232, 0.211, 0.075, 0.01, 0.029),
            (-0.71, 0.041, 4.628, 0.246, 0.253, 0, 0.01, 0),
            (-0.712, 0.013, 4.78, 0.203, 0.216, 0, 0.013, 0.01),
            (-0.709, -0.026, 4.849, 0.123, 0.163, 0, 0.04, 0.01),
        ],
        4,
        7,
    )
    metal((-0.723, -0.176, 4.669), (-0.608, -0.349, 4.851), 0.121, 0.166)
    metal((-0.91, 0.142, 4.487), (-1.034, 0.184, 4.39), 0.077, 0.026, edge)
    metal((-0.817, 0.177, 4.242), (-0.995, 0.241, 3.872), 0.119, 0.019)
    metal((-0.824, -0.231, 4.84), (-0.292, -0.331, 4.82), 0.038, 0.018, edge)
    metal((-0.87, 0.197, 3.97), (-0.17, 0.394, 3.14), 0.077, 0.041, edge)
    metal((-0.393, 0.213, 4.05), (-0.642, 0.392, 3.697), 0.08, 0.071, edge)
    metal((-1.886, 0.047, 3.108), (-2.172, 0.126, 3.044), 0.126, 0.068, edge)
    metal((0.63, 0.196, 3.572), (1.03, 0.16, 3.927), 0.155, 0.08, edge)
    _stone_letters(g, "李白", 0.75, 0.343, 0.94)
    g.pin("李白雕像", 0, 4.22, 0, "spot")
    root.path(
        "access-poet",
        [(-2779.8, 629.6), (-2769.0, 628.8), g.xy(0, 4.22), (-2748.38, 633.6), (-2743.12, 641.0)],
        2.39,
        height=0.085,
    )
    root.path("access-poet-base", [g.xy(0, 4.22), g.xy(0, 2.38)], 1.94, height=0.086)
    return pad


def _plant(root, mask, water):
    coords = []
    rng = Random(17429)
    fixtures = STRtree([Point(x, z) for t in ("trees", "lamps", "surveyTrees") for x, z, *_ in root.data[t]])
    prepare(mask)

    def sapling(x, z, size=1.0, stake=False):
        p = Point(x, z)
        if contains_xy(mask, x, z) or len(fixtures.query(p, predicate="dwithin", distance=2.72)):
            return
        if any((a - x) ** 2 + (b - z) ** 2 < 3.78**2 for a, b in coords):
            return
        coords.append((x, z))
        tint = rng.choice((0xCEDE81, 0x87B481, 0xC8DA88, 0x7FB699, 0x98AA77, 0xDF975A, 0xB97A53))
        size = rng.uniform(0.69, 1.11) * size
        root.tree(x, z, 0.051, rng.uniform(-pi, pi), size, size * rng.uniform(1.03, 1.32), tint)
        if stake:
            for i in range(3):
                a = 2 * pi * i / 3
                root.line(
                    (x + 0.96 * cos(a), z + 0.96 * sin(a), 0.06),
                    (x + 0.11 * cos(a), z + 0.11 * sin(a), 1.57),
                    0.031,
                    0x676052,
                    sides=5,
                )
            root.line((x, z, 0.08), (x, z, 1.31), 0.134, 0x396F5F, sides=7)

    for x in range(-2903, -2800, 5):
        for z in range(649, 710, 5):
            sapling(x + rng.uniform(-1.0, 1.0), z + rng.uniform(-1.0, 1.0), 1.14, True)
    for x in range(-2788, -2644, 5):
        for z in range(353, 653, 5):
            if -2775 < x < -2666 or z < 540:
                if rng.random() < 0.66:
                    sapling(x + rng.uniform(-1.5, 1.5), z + rng.uniform(-1.7, 1.7), rng.uniform(1.15, 1.91))
    for z in range(465, 642, 5):
        x = -2812.0 + (z - 540) * 0.138
        for u in (-1.0, 7.0, 13.0):
            sapling(x + u + rng.uniform(-1.87, 1.87), z + rng.uniform(-1.0, 1.0), 1.18)
    for x in range(-2939, -2779, 5):
        for z in range(453, 484, 5):
            if rng.random() < 0.73:
                sapling(x + rng.uniform(-1, 1.0), z + rng.uniform(-1, 1.0), 1.36)
    # Discontinuous, low water-edge planting to keep the view open.
    for p in water.geoms if hasattr(water, "geoms") else [water]:
        if p.geom_type != "Polygon":
            continue
        for n in range(0, int(p.length), 2):
            q = p.exterior.interpolate(n)
            x, z = q.x, q.y
            if not (-2800 < x < -2650 and 358 < z < 611 and rng.random() < 0.42):
                continue
            for i in range(4):
                a, b = x + rng.uniform(-3.0, 3.0), z + rng.uniform(-3.0, 3.0)
                if not contains_xy(mask, a, b):
                    root.pack.place(
                        "shrub",
                        a,
                        0.053,
                        b,
                        rng.random() * pi,
                        1.18,
                        0.831,
                        1.19,
                        rng.choice((0xBAC276, 0xC77056, 0xDF9CA3)),
                    )
    print("Swan Lake, west field and grove:", len(coords), "trees")


def bake(pack, data, roads):
    root = Frame(pack, data, 0.0, 0.0, 0.0)
    music = _island(root)
    arbor = _pergola(root)
    rock = _grove(root)
    li = _poet(root)
    island_loop = [
        (-2747.1, 445.91),
        (-2739.0, 436.2),
        (-2739.03, 423.09),
        (-2732.0, 411.1),
        (-2723.97, 403.33),
        (-2714.39, 401.36),
        (-2702.2, 401.13),
        (-2691.0, 414.0),
        (-2688.0, 431.0),
        (-2695.8, 448.0),
        (-2705.95, 460.89),
    ]
    root.path("access-island-loop", curve(island_loop), 2.325, height=0.083, color=0xD3C6A7)
    root.path(
        "access-swan-shore",
        curve(
            [
                (-2786.72, 452.89),
                (-2774.45, 477.9),
                (-2763.0, 493.52),
                (-2756.0, 518.3),
                (-2761.0, 538.06),
                (-2774.34, 555.59),
                (-2784.33, 579.46),
            ]
        ),
        2.36,
        height=0.08,
        color=0xD4CDB8,
    )
    clear = unary_union(
        [
            music.buffer(1.19),
            arbor.buffer(1.28),
            rock.buffer(1.83),
            li.buffer(1.3),
            *(p.buffer(0.565) for p in root.paths),
        ]
    )
    bounds = box(-2960, 325, -2620, 730)
    water = unary_union([Polygon(p).buffer(0) for p in data["water"]]).intersection(bounds)
    clear = clear.difference(water)
    # Bank-side pull-offs are also used for boarding and leaving a vehicle.
    # New trunks must clear both the water polygon and the inland railing.
    rail_shoulder = (
        unary_union([LineString([r[:2], r[2:4]]) for r in data["waterRails"]])
        .intersection(bounds)
        .buffer(4.25)
    )
    # The north approach to the IT tower leaves the campus ring road here.
    # Reserve the turn and forecourt for cars, including the final diagonal.
    tower_drive = LineString([(-2741.33, 639.85), (-2734.10, 683.40)]).buffer(3.65)
    mask = unary_union(
        [
            rail_shoulder,
            tower_drive,
            clear.buffer(0.83),
            roads.intersection(bounds).buffer(1.43),
            water.buffer(1.34),
            *(Polygon(q).buffer(3.27) for n, _, q, *_ in data["buildings"] if bounds.intersects(Polygon(q))),
            *(Polygon(q).buffer(3.92) for k, q in data["fields"] if bounds.intersects(Polygon(q))),
            *(
                LineString(q).buffer(w / 2 + 1.49)
                for w, n, t, q, _ in data["landmarkPaths"]
                if bounds.intersects(LineString(q))
            ),
            *(
                Polygon(p).buffer(0.79)
                for p, h, b in data["siteSolids"]
                if b < 2.2 and bounds.intersects(Polygon(p))
            ),
            *(Point(x, z).buffer(3.24) for n, x, z, *_ in data["pois"] if bounds.contains(Point(x, z))),
        ]
    )
    areas = [(x, z) for x in range(-2936, -2647, 4) for z in range(360, 704, 4)]
    move_fixtures(pack, data, clear, mask, areas, "West island and grove")
    _azalea(root)
    _plant(root, mask, water)
    data["siteSolids"].extend(root.physical)
