"""The east end of the lawn south of Changwang.

Local u points towards the north side of the lawn, d towards the viewer.
The sign, low winter border and the bronze are independent, walk-around
surfaces. Positions and the obscured back of the robe are approximations.
"""

from math import sin, cos, atan, pi, tau, hypot, sqrt, dist
from itertools import pairwise
from random import Random

from shapely.geometry import Polygon, Point, LineString, box
from shapely.ops import unary_union
from shapely.affinity import scale

from geometry import tint
from central_detail import (
    Face,
    ART,
    MEDAL,
    SCROLL,
    xy,
    shape,
    block,
    part,
    letters,
    clear_items,
    keep_open,
    transplant,
)
from east_arch import relief
from facade_design import tile, uv

X, Z, A = -2031.30, 229.30, pi / 2 + atan(0.165)
PEDESTAL = -27.1
CLOUD, PALE, DEEP, NAVY = 0xFFFDF0, 0xC6CFD4, 0x172B51, 0x284A77
BRONZE, EDGE, DEEPEN = 0x504C3D, 0x76694D, 0x28322F


def plan(u, d):
    return xy(Face(None, X, Z, A), u, d)


def badge(f, x, d, y, r):
    """A round, double-skinned medallion with an annular ceramic lip."""
    b = f.mesh(ART)
    u, v, l, _, _, t, _, _ = uv(tile(MEDAL))

    def tex(a):
        return ((u + l) * 0.5 + (l - u) * 0.494 * cos(a), (v + t) * 0.5 + (t - v) * 0.494 * sin(a))

    def p(a, z=0.0):
        return f.p(x + r * cos(a), d + z, y + r * sin(a))

    for i in range(64):
        a = i * tau / 64
        n = (i + 1) * tau / 64
        b.tri(f.p(x, d, y), p(a), p(n), 0xFFFFFF, ((u + l) * 0.5, (v + t) * 0.5, *tex(a), *tex(n)))
        f.mesh("solid").quad(p(a, -0.18), p(n, -0.18), p(n), p(a), PALE)
        f.mesh("solid").tri(f.p(x, d - 0.18, y), p(n, -0.18), p(a, -0.18), 0xB5BCCC)
        f.mesh("solid").rod(p(a, -0.007), p(n, -0.007), 0.012, CLOUD, sides=5, cap=False)


def skyline(f):
    """Blue-and-white silhouette on the right. Each layer has a real edge."""
    m = f.mesh("solid")

    def cut(q, z, col, thick=0.028):
        g = q if hasattr(q, "exterior") or hasattr(q, "geoms") else Polygon(q)
        assert g.is_valid
        relief(m, g, lambda x, y, z: f.p(x, z, y), z - thick, z, col, tint(col, 0.79), True)

    def loop(x, y, r, n=40):
        return Point(x, y).buffer(r, quad_segs=n // 4)

    def line(a, b, z, col, size=0.016):
        cut(LineString([a, b]).buffer(size * 0.5, cap_style="square"), z, col, 0.008)

    def arch(a, b, h0, h1, bulge):
        return [
            (a + (b - a) * i / 32, h0 + (h1 - h0) * i / 32 + bulge * sin(pi * i / 32))
            for i in range(33)
        ]

    def volume(g, z, col=DEEP, edge=0.037):
        if isinstance(g, list):
            g = Polygon(g)
        cut(g.buffer(edge, join_style="mitre"), 0.0, CLOUD, 0.159)
        cut(g, z, col)

    # Façade of the modern hall, the radar dome and two gabled wings.
    volume(
        [
            (1.93, 0),
            (1.93, 0.27),
            (2.31, 0.27),
            (2.31, 0.63),
            (2.79, 1.08),
            (3.15, 0.81),
            (3.43, 0.83),
            (3.43, 1.89),
            (3.33, 1.9),
            (3.33, 2.14),
            (3.87, 2.14),
            (3.87, 1.89),
            (3.74, 1.89),
            (3.74, 0.68),
            (4.29, 1.08),
            (4.62, 1.54),
            (4.89, 1.05),
            (5.39, 0.99),
            (5.81, 0.72),
            (5.91, 0.33),
            (5.98, 0.04),
            (5.98, 0),
        ],
        0.034,
    )
    cut(box(3.47, 0.67, 3.70, 1.86), 0.059, PALE)
    cut(box(3.30, 1.77, 3.88, 2.13), 0.068, NAVY)
    for i in range(11):
        cut(box(3.35 + 0.047 * i, 1.86, 3.37 + 0.047 * i, 2.09), 0.089, PALE)
    cut(box(3.275, 1.81, 3.907, 1.858), 0.105, DEEP)
    cut(box(3.24, 2.087, 3.96, 2.165), 0.112, CLOUD)
    cut(loop(3.60, 2.33, 0.34), 0.04, PALE, 0.184)
    cut(loop(3.60, 2.345, 0.318), 0.062, CLOUD)
    for k in range(5):
        a = 1.78 + 0.071 * k
        cut(box(a, 0, a + 0.080, 0.045 * (k + 1)), 0.06, PALE)
        cut(box(a, 0.045 * (k + 1), a + 0.096, 0.045 * (k + 1) + 0.020), 0.074, CLOUD)
    for j in range(6):
        p = 4.90 + 0.137 * j
        t = 0.823 - 0.062 * j
        cut(box(p, 0.015, p + 0.114, t), 0.057, NAVY)
        line((p, 0.029), (p, t + 0.065), 0.069, CLOUD, 0.021)
        line((p, 0.26), (p + 0.125, 0.26), 0.068, PALE, 0.017)
    cut(
        [
            (4.55, 0.785),
            (5.34, 0.943),
            (5.61, 0.827),
            (5.91, 0.51),
            (5.63, 0.928),
            (5.38, 1.06),
            (4.44, 0.87),
        ],
        0.084,
        CLOUD,
    )
    cut([(4.03, 0.03), (4.03, 1.02), (4.47, 1.61), (4.82, 1.11), (4.92, 0.03)], 0.119, CLOUD)
    cut([(4.12, 0.03), (4.12, 1.01), (4.47, 1.51), (4.73, 1.08), (4.81, 0.03)], 0.145, NAVY)
    cut([(4.47, 0.02), (4.47, 1.51), (4.73, 1.08), (4.81, 0.03)], 0.155, DEEP)
    for x in (4.306, 4.603):
        cut(loop(x, 1.007, 0.064, 20), 0.174, CLOUD)
        cut(loop(x, 1.007, 0.038, 20), 0.194, DEEP)
    for x in (4.153, 4.723):
        line((4.47, 1.017), (x, 0.838), 0.183, PALE, 0.018)
    line((4.47, 0.03), (4.47, 1.4), 0.19, CLOUD, 0.032)
    for j in range(3):
        line((4.21 + j * 0.057, 0.07), (4.21 + j * 0.057, 0.61), 0.177, PALE, 0.025)
    arc = arch(2.042, 4.087, 1.01, 0.40, 0.122)
    cut(arc + [(4.087, 0.0), (2.042, 0.0)], 0.121, NAVY)
    cut(arc + [(x, y - 0.12) for x, y in reversed(arc)], 0.153, CLOUD)
    cut([(x, y - 0.065) for x, y in arc] + [(x, y - 0.105) for x, y in reversed(arc)], 0.175, DEEP)
    for k in range(1, 14):
        x = 2.042 + k * 0.146
        tall = 1.01 - 0.61 * k / 14 + 0.122 * sin(pi * k / 14) - 0.12
        line((x, 0.019), (x, tall), 0.158, PALE, 0.019 if k != 3 else 0.064)
    for k in range(1, 6):
        a = arch(2.06, 4.045, 0.143 * k, 0.048 * k, 0.08 * k / 5)
        cut(a + [(x, y - 0.012) for x, y in reversed(a)], 0.162, PALE, 0.007)
    for k in range(6):
        line((2.074, 0.50 + 0.042 * k), (2.32, 0.484 + 0.042 * k), 0.175, DEEP, 0.02)
    cut(box(2.007, 0.003, 5.983, 0.052), 0.194, CLOUD)
    for x, t in [(3.81, 0.437), (3.957, 0.291), (4.84, 0.27)]:
        cut(scale(loop(x, t, 0.107), xfact=0.79, yfact=1.54), 0.215, 0x567091)
        line((x, 0.039), (x, t), 0.222, NAVY, 0.022)


def sign(f, data):
    f.box(0.0, 0.0, 0.019, 12.28, 0.56, 0.203, 0xEFEDE3)
    f.box(0.0, 0.011, 0.219, 12.27, 0.59, 0.042, CLOUD)
    f.panel(0.0, 0.285, 0.078, 12.28, 0.018, 0xC0B9A4)
    for k in range(8):
        f.panel(k * 1.53 - 5.36, 0.284, 0.026, 0.009, 0.193, 0x9A9D96)
    badge(f, -5.54, 0.158, 0.761, 0.494)
    letters(
        f,
        "从南信大走向世界",
        -1.668,
        -0.073,
        0.649,
        0.712,
        0.766,
        0.835,
        CLOUD,
        0xCDC9BC,
        0.214,
        weight=0.009,
    )

    # The cut-out is built standing directly on the coping.
    class CutFrame(Face):
        def p(self, u, d, h):
            return f.p(u, d, h + 0.265)

    skyline(CutFrame(f.pack, f.x, f.z, f.angle))
    block(data, shape(f, -6.14, 1.75, -0.294, 0.294), 1.21)
    for a, b, h in [(1.75, 3.29, 1.31), (3.29, 3.91, 2.95), (3.91, 5.01, 1.86), (5.01, 6.14, 1.3)]:
        block(data, shape(f, a, b, -0.294, 0.294), h)


def flowers(f, data):
    rng = Random(153452)

    def petal(batch, x, y, z, rise, r, angle, col):
        s, c = sin(angle), cos(angle)
        mid = (x + 0.64 * r * s, y + rise * 0.76, z + 0.64 * r * c)
        dx, dz = r * c * 0.317, -r * s * 0.317
        batch.quad(
            (x, y, z),
            (mid[0] - dx, mid[1], mid[2] - dz),
            (x + s * r, y + rise, z + c * r),
            (mid[0] + dx, mid[1] + 0.006, mid[2] + dz),
            col,
            shade=(tint(col, 0.61), col, tint(col, 1.14), col),
        )

    # Closely spaced individual nursery pots form the yellow rim of the bed.
    for name, gold in (
        ("winterBorderA", 0xE7A40D),
        ("winterBorderB", 0xFFC51A),
        ("winterBorderC", 0xE7810B),
    ):
        bowl = f.pack.prefab(name)
        bowl.rod((0, 0, 0), (0, 0.144, 0), 0.068, 0x773717, 0.096, 9, False)
        bowl.rod((0, 0.132, 0), (0, 0.160, 0), 0.103, 0x9E5429, 0.103, 9)
        bowl.rod((0, 0.157, 0), (0, 0.164, 0), 0.093, 0x472F24, 0.094, 9)
        for j in range(13):
            a = tau * j / 13
            petal(
                bowl,
                0,
                0.152,
                0,
                rng.uniform(0.017, 0.104),
                rng.uniform(0.085, 0.139),
                a,
                rng.choice((0x677729, 0x3F6127, 0x355422, 0x758337)),
            )
        for j in range(3):
            x, z = 0.054 * cos(tau * j / 3), 0.054 * sin(tau * j / 3)
            y = rng.uniform(0.225, 0.274)
            bowl.rod((0, 0.154, 0), (x, y, z), 0.006, 0x596726, 0.003, 4, False)
            for i in range(7):
                petal(bowl, x, y, z, rng.uniform(0.012, 0.027), 0.048, tau * i / 7, gold)
            bowl.rod((x, y - 0.012, z), (x, y + 0.031, z), 0.028, tint(gold, 0.85), 0.021, 6)
    for k in range(3):
        plant = f.pack.prefab("winterCentre" + str(k))
        for j in range(6):
            a = tau * j / 6
            x, z = 0.047 * sin(a), 0.047 * cos(a)
            h = rng.uniform(0.139, 0.292)
            plant.rod((0, -0.009, 0), (x, h, z), 0.008, 0x664633, 0.004, 4, False)
            for n in range(2):
                a += pi * 0.69
                petal(
                    plant,
                    x * 0.67,
                    h * (0.51 + 0.19 * n),
                    z * 0.67,
                    0.019,
                    0.067,
                    a,
                    rng.choice((0x773C39, 0x612C2A, 0x7C5030, 0x734130, 0x4D5323)),
                )
            plant.rod(
                (x, h - 0.015, z), (x, h + 0.018, z), 0.018, (0x90382F, 0x7A422B, 0x814125)[k], 0.011, 4
            )
    # Rounded rectangle in plan. The long edge sits behind the bronze in the
    # reverse view. Physical border follows the curved ends instead of an AABB.
    l, r, a, b = -5.92, 5.92, 0.457, 4.008
    g = shape(f, l + 1.53, r - 1.53, a + 1.53, b - 1.53).buffer(1.53, quad_segs=10)
    rim = g.exterior
    m = f.mesh("cement")
    m.walls(g, 0.024, 0.127, 0x744D37, step=1.12, rows=0.5)
    m.floor(g, 0.13, 0x725040, 0.86)
    block(data, g.buffer(0.068, quad_segs=2).simplify(0.047), 0.278)
    count = round(rim.length / 0.216)
    for j in range(count):
        p = rim.interpolate(j / count, normalized=True)
        size = rng.uniform(0.938, 1.052)
        f.pack.place("winterBorder" + rng.choice("AABBC"), p.x, 0.026, p.y, rng.uniform(0, tau), size)
    # Leave gaps between the rows and slight differences in height, as in
    # the December photographs. Avoid a solid hedge in front of the letters.
    interior = g.buffer(-0.204)
    for i in range(49):
        for j in range(14):
            u = -5.53 + 0.23 * i + rng.uniform(-0.044, 0.044)
            d = 0.746 + 0.229 * j + rng.uniform(-0.049, 0.049)
            p = xy(f, u, d)
            if interior.covers(Point(p)) and rng.random() > 0.042:
                f.pack.place(
                    "winterCentre" + str(rng.randrange(3)),
                    p[0],
                    0.126,
                    p[1],
                    rng.random() * tau,
                    rng.uniform(0.89, 1.22),
                    rng.uniform(0.72, 1.04),
                    rng.uniform(0.91, 1.23),
                )
    for j in range(139):
        u, d = rng.uniform(-7.93, 7.03), rng.uniform(-35.97, 12.34)
        if (abs(u) < 6.07 and -0.32 < d < 4.13) or (abs(u) < 3.23 and abs(d - PEDESTAL) < 3.32):
            continue
        leaf = f.mesh("solid")
        x, z = xy(f, u, d)
        petal(
            leaf,
            x,
            0.047,
            z,
            0.019,
            rng.uniform(0.071, 0.177),
            tau * rng.random(),
            rng.choice((0x925D28, 0xBB8937, 0x83632D, 0x875234)),
        )


def bronze(f, base):
    """Horizontal sections include a twisting hem, windward sleeve and cap.

    Relief ridges, nose, collar, ribs of the sash and beard cast their own
    shadows. One bronze, no photo planes or camera-facing pieces.
    """
    batch = f.mesh("solid")

    def at(x, z, h):
        return f.p(x - 0.082, z, base + h)

    def cast(sections, col=BRONZE, ripples=0, depth=0.0, twist=0.0, sides=32):
        rings = []
        for h, x, z, rx, rz in sections:
            ring = []
            for j in range(sides):
                a = j * tau / sides
                w = a * ripples + h * twist
                k = 1 + depth * (sin(w) + 0.49 * sin(1.5 * w + 0.3) + 0.17 * cos(w * 3.5))
                ring.append(at(x + rx * k * sin(a), z + rz * k * cos(a), h))
            rings.append(ring)
        for i, (lower, upper) in enumerate(pairwise(rings)):
            for j in range(sides):
                g = (j + 1) % sides
                hue = 1 + 0.033 * sin(7 * j + i * 0.7) + 0.041 * cos(11 * j - i * 0.88)
                if ripples:
                    hue += 0.043 * sin(ripples * tau * j / sides)
                batch.quad(lower[j], lower[g], upper[g], upper[j], tint(col, hue))
        for ring, cap, top in [(rings[-1], sections[-1], 1), (rings[0], sections[0], 0)]:
            pt = at(cap[1], cap[2], cap[0])
            for j in range(sides):
                other = (j + 1) % sides
                batch.tri(pt, ring[j if top else other], ring[other if top else j], col)

    def cord(points, r, col=EDGE):
        radii = [r] * len(points) if isinstance(r, (float, int)) else r
        for i, (p, q) in enumerate(pairwise(points)):
            batch.rod(at(*p), at(*q), radii[i], col, radii[i + 1], 7, False)

    # Low cast base, two shoes and the inner and outer garments.
    cast(
        [(0.0, 0.06, 0, 0.715, 0.504), (0.062, 0.06, 0, 0.75, 0.523), (0.094, 0.054, 0, 0.73, 0.50)],
        DEEPEN,
    )
    for s in (-1, 1):
        x = s * 0.295
        cast(
            [
                (0.079, x, 0.07, 0.176, 0.308),
                (0.105, x, 0.148, 0.198, 0.358),
                (0.186, x, 0.181, 0.172, 0.333),
                (0.279, x, 0.036, 0.139, 0.222),
            ],
            0x343933,
            sides=20,
        )
    cast(
        [
            (0.162, 0.057, 0, 0.633, 0.351),
            (0.225, 0.041, 0.005, 0.622, 0.353),
            (0.51, 0.008, 0.009, 0.553, 0.331),
            (0.916, -0.022, 0.012, 0.473, 0.303),
            (1.332, -0.035, 0, 0.437, 0.293),
            (1.83, -0.045, 0, 0.399, 0.282),
            (2.127, -0.033, 0.014, 0.418, 0.269),
            (2.33, -0.014, 0.018, 0.405, 0.263),
        ],
        0x404339,
        16,
        0.085,
        1.037,
        64,
    )
    cast(
        [
            (0.243, 0.032, -0.087, 0.658, 0.375),
            (0.298, 0.011, -0.077, 0.632, 0.389),
            (0.58, -0.01, -0.069, 0.578, 0.374),
            (1.14, -0.05, -0.03, 0.493, 0.381),
            (1.625, -0.071, -0.01, 0.44, 0.344),
            (2.009, -0.034, 0.015, 0.45, 0.347),
            (2.238, -0.028, 0.017, 0.43, 0.302),
            (2.425, -0.02, 0.016, 0.445, 0.286),
        ],
        BRONZE,
        12,
        0.068,
        -1.533,
        72,
    )
    cast(
        [
            (2.15, -0.018, 0.013, 0.429, 0.295),
            (2.26, -0.005, 0.027, 0.45, 0.314),
            (2.44, -0.023, 0.031, 0.508, 0.342),
            (2.66, -0.014, 0.024, 0.504, 0.314),
            (2.824, -0.006, 0, 0.477, 0.28),
            (2.878, -0.009, 0, 0.402, 0.235),
            (2.992, -0.004, -0.01, 0.153, 0.160),
            (3.104, 0.003, 0.022, 0.124, 0.133),
        ],
        BRONZE,
        8,
        0.031,
        1.11,
        48,
    )
    # The left sleeve hangs lower. The opposite corner of the robe lifts
    # away from the plinth and narrows to a rounded, folded tip.
    cast(
        [
            (0.167, -0.503, -0.038, 0.066, 0.109),
            (0.248, -0.527, -0.01, 0.157, 0.208),
            (0.466, -0.573, 0.018, 0.22, 0.301),
            (0.914, -0.571, 0.026, 0.208, 0.338),
            (1.329, -0.506, 0.042, 0.241, 0.315),
            (1.827, -0.461, 0.063, 0.255, 0.342),
            (2.027, -0.414, 0.046, 0.27, 0.308),
            (2.293, -0.413, 0.014, 0.192, 0.27),
            (2.674, -0.385, 0.001, 0.142, 0.23),
            (2.817, -0.374, 0.005, 0.106, 0.151),
        ],
        0x4C4B3E,
        8,
        0.085,
        0.935,
        40,
    )
    cast(
        [
            (0.302, 1.226, -0.211, 0.076, 0.066),
            (0.332, 1.159, -0.184, 0.154, 0.119),
            (0.384, 1.089, -0.168, 0.208, 0.157),
            (0.434, 0.925, -0.148, 0.314, 0.202),
            (0.513, 0.783, -0.101, 0.396, 0.227),
            (0.681, 0.683, -0.058, 0.414, 0.259),
            (1.129, 0.593, -0.027, 0.377, 0.276),
            (1.62, 0.486, 0.01, 0.318, 0.302),
            (2.128, 0.409, 0.044, 0.263, 0.314),
            (2.336, 0.411, 0.024, 0.197, 0.271),
            (2.601, 0.392, 0.009, 0.154, 0.246),
            (2.806, 0.358, -0.022, 0.132, 0.16),
        ],
        0x4B493A,
        8,
        0.074,
        1.183,
        48,
    )
    cord(
        [
            (0.382, 0.244, 2.309),
            (0.556, 0.296, 1.904),
            (0.625, 0.269, 1.453),
            (0.73, 0.217, 1.063),
            (0.894, 0.174, 0.728),
            (1.014, 0.076, 0.503),
            (1.25, -0.144, 0.379),
        ],
        [0.018, 0.041, 0.043, 0.039, 0.038, 0.03, 0.019],
        0x635B45,
    )
    # Overlapping cuffs and loose sleeves across the front. Distinct folds
    # continue downwards from either side of the tucked hands.
    cast(
        [
            (1.636, -0.088, 0.323, 0.062, 0.09),
            (1.769, -0.11, 0.31, 0.223, 0.132),
            (1.845, -0.068, 0.33, 0.345, 0.164),
            (1.923, -0.082, 0.322, 0.428, 0.188),
            (2.043, -0.041, 0.318, 0.453, 0.193),
            (2.158, 0.004, 0.332, 0.42, 0.147),
            (2.219, 0.116, 0.308, 0.213, 0.122),
            (2.254, 0.214, 0.281, 0.108, 0.081),
        ],
        0x525040,
        8,
        0.044,
        -1.7,
        48,
    )
    for j, off in enumerate((-0.106, -0.037, 0.026)):
        cord(
            [
                (-0.344 + off, 0.385, 1.821),
                (-0.095 + off, 0.514, 1.928),
                (0.042 + off, 0.531, 2.093),
                (0.127 + off, 0.442, 2.196),
            ],
            [0.012, 0.027, 0.025, 0.009],
            0x796949 if j != 1 else 0x353C31,
        )
    cast(
        [
            (2.234, -0.014, 0.023, 0.458, 0.337),
            (2.254, -0.014, 0.021, 0.471, 0.351),
            (2.34, -0.014, 0.015, 0.464, 0.34),
            (2.361, -0.014, 0.015, 0.446, 0.324),
        ],
        0x706043,
    )
    for i in range(13):
        a = tau * i / 13
        cord(
            [
                (-0.014 + 0.466 * sin(a), 0.025 + 0.351 * cos(a), 2.263),
                (-0.014 + 0.466 * sin(a), 0.025 + 0.351 * cos(a), 2.332),
            ],
            0.024,
            0x3A4135,
        )
    # Broad cross collar with two layers of piping.
    for s in (-1, 1):
        q = [
            (0.144 * s, 0.066, 2.968),
            (0.2 * s, 0.204, 2.869),
            (0.135 * s, 0.29, 2.741),
            (0.021 * s, 0.363, 2.603),
            (-0.212 * s, 0.327, 2.43),
        ]
        cord(q, [0.031, 0.039, 0.047, 0.037, 0.009], 0x675F49)
        cord([(x + 0.036 * s, z + 0.006, h + 0.004) for x, z, h in q], 0.012, 0x373D34)
    for j, u in enumerate((-0.479, -0.366, -0.258, -0.113, 0.058, 0.172, 0.266, 0.387)):
        arc = []
        for k in range(11):
            t = k / 10
            h = 0.287 + 1.531 * t
            w = 0.64 - 0.17 * t
            x = u * (1.134 - 0.356 * t) + 0.042 * sin(3.9 * t + j * 0.74) - 0.035
            z = 0.36 * sqrt(max(0.011, 1 - (x / w) ** 2)) - 0.039 + 0.036 * t
            arc.append((x, z, h))
        cord(
            arc,
            [0.01, 0.023, 0.027, 0.034, 0.026, 0.03, 0.027, 0.024, 0.019, 0.012, 0.008],
            0x5C5844 if j % 2 else 0x484739,
        )
    head = [
        (2.956, 0.014, 0.153, 0.067, 0.107),
        (3.012, 0.012, 0.11, 0.108, 0.145),
        (3.092, 0.002, 0.08, 0.133, 0.163),
        (3.187, -0.003, 0.061, 0.145, 0.171),
        (3.236, -0.01, 0.032, 0.157, 0.177),
        (3.319, -0.004, 0.019, 0.158, 0.183),
        (3.388, 0.008, 0.013, 0.154, 0.159),
        (3.451, 0.012, 0, 0.111, 0.092),
    ]
    cast(head, 0x695F46, sides=32)
    for s in (-1, 1):
        cast(
            [
                (3.089, s * 0.141, 0.03, 0.013, 0.023),
                (3.153, s * 0.148, 0.035, 0.035, 0.049),
                (3.212, s * 0.142, 0.04, 0.028, 0.035),
                (3.238, s * 0.136, 0.05, 0.018, 0.027),
            ],
            BRONZE,
            sides=12,
        )
        cord(
            [
                (0.02 * s, 0.226, 3.221),
                (0.057 * s, 0.223, 3.235),
                (0.109 * s, 0.179, 3.223),
                (0.137 * s, 0.145, 3.208),
            ],
            [0.013, 0.022, 0.018, 0.006],
            DEEPEN,
        )
        cord(
            [(0.025 * s, 0.237, 3.187), (0.058 * s, 0.226, 3.183), (0.102 * s, 0.204, 3.192)],
            0.011,
            0x26342E,
        )
        cord(
            [
                (0.003, 0.272, 3.084),
                (0.05 * s, 0.253, 3.074),
                (0.094 * s, 0.217, 3.054),
                (0.12 * s, 0.175, 2.999),
            ],
            [0.015, 0.02, 0.016, 0.008],
            0x363E36,
        )
    cast(
        [
            (3.108, -0.008, 0.239, 0.035, 0.037),
            (3.135, -0.006, 0.252, 0.032, 0.048),
            (3.184, -0.006, 0.226, 0.021, 0.033),
            (3.254, -0.004, 0.195, 0.014, 0.023),
        ],
        0x74664A,
        sides=15,
    )
    cast(
        [
            (2.589, 0.028, 0.395, 0.016, 0.015),
            (2.676, 0.014, 0.364, 0.047, 0.033),
            (2.81, -0.004, 0.309, 0.077, 0.057),
            (2.915, 0.014, 0.241, 0.096, 0.084),
            (3.021, 0.012, 0.195, 0.114, 0.067),
            (3.094, 0.007, 0.156, 0.118, 0.043),
        ],
        0x3E4033,
        10,
        0.103,
        1.55,
        32,
    )
    # Soft folded cap with a central peak, kept close to the head silhouette.
    cast(
        [
            (3.291, 0, 0.011, 0.161, 0.181),
            (3.327, 0, 0.012, 0.169, 0.194),
            (3.394, 0.002, 0.003, 0.152, 0.189),
            (3.476, -0.005, -0.021, 0.167, 0.187),
            (3.516, -0.005, -0.04, 0.152, 0.143),
            (3.618, -0.008, -0.06, 0.021, 0.023),
        ],
        0x333A31,
    )
    cast(
        [
            (3.312, 0, 0.012, 0.169, 0.19),
            (3.349, 0, 0.013, 0.174, 0.196),
            (3.363, 0, 0.013, 0.17, 0.192),
        ],
        0x64593F,
    )


def statue(f, data):
    g = f.at(0.0, PEDESTAL)
    plinth = shape(g, -1.197, 1.197, -0.934, 0.934)
    plaza = shape(g, -3.04, 3.04, -2.96, 3.04)
    b = g.mesh("slabs")
    b.floor(plaza, 0.049, 0xEFECE1, 4.4)
    b.floor(plaza.difference(plaza.buffer(-0.126)), 0.054, 0x8B9186, 3.6)
    b.floor(shape(g, -1.31, 1.31, -1.06, 1.06), 0.065, 0x6F7772, 2.4)
    g.box(0, 0, 0.049, 2.394, 1.868, 0.091, 0x393D3B)
    g.box(0, 0, 0.136, 2.347, 1.832, 1.369, 0x252C2B)
    part(g, 0, 0.917, 0.153, 2.301, 1.33, SCROLL)
    g.box(0, 0, 1.503, 2.38, 1.855, 0.048, 0x414342)
    g.box(0, 0, 1.55, 2.397, 1.87, 0.022, 0x1B2527)
    block(data, plinth, 1.572)
    block(data, shape(g, -0.86, 0.993, -0.514, 0.549), 3.87, 1.565)
    block(data, shape(g, -0.716, 0.533, -0.36, 0.472), 4.439, 3.862)
    block(data, shape(g, -0.277, 0.141, -0.271, 0.312), 5.192, 4.431)
    bronze(g, 1.572)


def bake(m, data, drive):
    f = Face(m, X, Z, A)
    survey = shape(f, -6.65, 6.65, -31.3, 13.22)
    assert drive.distance(survey) > 0.79
    assert not any(survey.contains(Point(*p[:2])) for p in data["lamps"])
    clear_items(m, survey.buffer(0.21))
    keep_open(
        m,
        data,
        shape(f, -6.38, 6.38, -51.5, 13.18),
        f,
        [(-8.36, 9.41), (8.78, 6.23), (8.54, -40.03), (-8.51, -46.56), (-8.62, -20.4), (8.03, -21.44)],
        key="Fan Zhongyan",
    )
    lawn = shape(f, -9.34, 8.95, -47.21, 13.97).difference(drive.buffer(0.018))
    f.mesh("grass").floor(lawn, 0.032, 0xA0CC7A, 9.41)
    for lo, hi in [(-11.81, -9.34), (8.95, 11.01)]:
        paving = shape(f, lo, hi, -47.11, 14.721).difference(drive)
        f.mesh("slabs").floor(paving, 0.044, 0xE3DFCF, 5.7)
        f.mesh("cement").floor(paving.difference(paving.buffer(-0.132)), 0.047, 0xB4B8B3, 3.3)
    seasonal_canopies(m, data)
    sign(f, data)
    flowers(f, data)
    statue(f, data)
    print("Changwang lawn: eight raised letters, skyline, winter border, bronze and tablet")


def seasonal_canopies(m, data):
    """Vary the clipped crowns around the lawn and the tower sightline.

    The limewash, bark, leaf clumps and far branches are four batches of
    one prefab. Keep the original centres, radii and order in the save.
    """
    from geometry import plus, mul, norm

    rng = Random(12171534)

    def transfer(index, group, scale):
        x, z, r = data["trees"][index]
        rows = [
            (k, v)
            for k in ("plane0", "plane1", "osmanthus")
            for v in m.instances.get(k, [])
            if dist((v[0], v[2]), (x, z)) < 0.014
        ]
        if len(rows) != 1:
            return False
        key, v = rows[0]
        m.instances[key].remove(v)
        m.place(group, v[0], 0.0, v[2], v[3], scale[0], scale[1], scale[0])
        return True

    for seed in (0, 1):
        key = "planeWenzheng" + str(seed)
        main = m.prefab(key, "bark")
        far = m.prefab(key, "bark", 1)
        sleeve = m.prefab(key, "solid")
        leaf = m.prefab(key, "branch")
        limed = 0xDFDDD2
        main.rod((0, -0.12, 0), (0.083, 1.68, 0.026), 0.302, 0xB3A087, 0.207, 10, False)
        sleeve.rod((0, -0.129, 0), (0.045, 0.918, 0.014), 0.331, limed, 0.268, 10, False)
        root = (-0.098 if seed else 0.263, 3.016, 0.073)
        main.rod((0.079, 1.55, 0.024), root, 0.227, 0x928473, 0.249, 10, False)
        far.rod((0, -0.13, 0), root, 0.258, 0x938879, 0.204, 6, False)

        def tuft(tip, a, length, bias):
            c, s = cos(a), sin(a)
            u = mul((c, rng.uniform(-0.41, 0.41), s), length)
            v = mul((-s * bias, 1.0, c * bias), length * rng.uniform(0.57, 0.97))
            corners = [
                plus(plus(tip, mul(u, i)), mul(v, j)) for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            ]
            shade = (
                rng.choice(
                    [
                        (0x889766, 0x96AB6B, 0xCAD596, 0xE4E59B),
                        (0x96A56A, 0x98AC70, 0xD6ECBC, 0xDFEDA7),
                        (0xBC8C48, 0xAFA04A, 0xFFCA7E, 0xFDDD82),
                    ]
                )
                if seed
                else (0x96A283, 0x9EAF8A, 0xE8FDD6, 0xEFFFD9)
            )
            leaf.quad(*corners, shade[-1], n=norm((c * 0.45, 0.95, s * 0.45)), shade=shade)

        def around(p, a, d, h):
            return (p[0] + cos(a) * d, p[1] + h, p[2] + sin(a) * d)

        for j in range(5 + seed):
            a = j * tau / (5 + seed) + rng.uniform(-0.19, 0.26)
            fork = around(root, a, rng.uniform(0.28, 0.86), rng.uniform(0.71, 1.76))
            elbow = around(fork, a + 0.41, rng.uniform(0.43, 1.36), rng.uniform(0.58, 1.74))
            top = around(elbow, a - 0.15, rng.uniform(0.29, 0.58), rng.uniform(1.06, 2.29))
            main.rod(root, fork, 0.136, 0xAC9580, 0.104, 7, False)
            main.rod(fork, elbow, 0.107, 0xA79C8A, 0.088, 6, False)
            main.rod(elbow, top, 0.089, 0x9E8D77, 0.044, 6, False)
            far.rod(root, elbow, 0.12, 0x9B896E, 0.052, 4, False)
            far.rod(elbow, top, 0.059, 0xA39680, 0.027, 4, False)
            for k in range(4):
                base = elbow if k > 1 else top
                ang = a + (-1 if k % 2 else 1) * rng.uniform(0.57, 1.43)
                node = around(base, ang, rng.uniform(0.51, 1.24), rng.uniform(0.51, 1.1))
                peak = around(node, ang + 0.61, rng.uniform(0.26, 1.11), rng.uniform(0.51, 1.46))
                main.rod(base, node, 0.042, 0xB7A586, 0.029, 5, False)
                main.rod(node, peak, 0.031, 0xA89376, 0.017, 4, False)
                far.rod(base, peak, 0.037, 0x9E8A74, 0.014, 3, False)
                tuft(peak, ang, rng.uniform(0.87, 1.77), 0.58)
                if (k + seed) % 2 == 0:
                    tuft(node, ang + pi * 0.42, rng.uniform(0.84, 1.49), -0.47)
                for sign in (-1, 1):
                    tip = around(
                        node, ang + sign * 0.67, rng.uniform(0.38, 0.81), rng.uniform(0.45, 1.22)
                    )
                    main.rod(node, tip, 0.024, 0xAC9E87, 0.009, 4, False)
    f = Face(m, X, Z, A)
    moved = 0
    for index, (x, z, r) in enumerate(data["trees"]):
        u, d = (x - X) * f.c - (z - Z) * f.s, (x - X) * f.s + (z - Z) * f.c
        edge = 6.42 < abs(u) < 11.9 and -54.0 < d < 15.0
        tower = -2101.0 < x < -2025.0 and 94.0 < z < 116.0
        if not (edge or tower):
            continue
        thin = (edge and u > 0.0 and d < 1.4) or (tower and -2050.0 < x < -2025.0 and z < 106.0)
        if thin and ((edge and d < -12.0) or tower):
            tree = "planeLanjiang" + str(index % 2)
            w, h = rng.uniform(0.91, 1.35), rng.uniform(0.99, 1.59)
        else:
            tree = "planeWenzheng" + str(index % 2)
            w = max(0.68, min(r / 0.227, 1.13)) * (0.84 if thin else 1.0)
            h = rng.uniform(0.96, 1.38) if r > 0.176 else rng.uniform(0.71, 0.88)
        moved += transfer(index, tree, (w, h))
    assert moved > 15, moved
    print("Long lawn and tower: varied crown and trunk geometry for", moved, "existing trees")
