"""Wenda, NW of Wende. In this frame +u points to the east campus.
Dimensions are a photo-based reconstruction. Geometry and locomotion share
each station and each approach plane. Pancheng Xinjie stays on its own deck.
"""

from math import cos, sin, pi, ceil, hypot, atan2
from random import Random

from shapely.geometry import Polygon, LineString, Point, box
from shapely.ops import unary_union
from shapely.affinity import affine_transform

from geometry import pair, xz, lines
from source_map import points
import cedar_island

WEST, EAST = points("1498513299")
X, Z = ((a + b) * 0.5 for a, b in zip(WEST, EAST))
A = atan2(EAST[1] - WEST[1], EAST[0] - WEST[0])
HALF = hypot(EAST[1] - WEST[1], EAST[0] - WEST[0]) * 0.5
END, WIDTH = HALF + 33.0, 12.5
# End the cut on the same contact surface (.055) as the adjoining roadway.
HIGH, LOW = 0.029, -4.94
# The lowest point is the Wende approach. The old ramp dipped twice.
PROFILE = [
    (-END, HIGH),
    (-52.0, 0.009),
    (-50.0, -0.085),
    (-48.0, -0.266),
    (-46.0, -0.514),
    (-44.0, -0.797),
    (-30.0, -2.925),
    (-27.0, -3.359),
    (-25.0, -3.62),
    (-23.0, -3.827),
    (-HALF, -3.994),
    (-18.0, -4.105),
    (-13.0, -4.207),
    (0.0, -4.416),
    (HALF, -4.685),
    (35.0, -4.923),
    (48.0, -4.936),
    (END, LOW),
]


def world(u, v):
    return xz(X, Z, A, u, v)


def local(x, z):
    x -= X
    z -= Z
    return x * cos(A) + z * sin(A), z * cos(A) - x * sin(A)


def transform(shape):
    return affine_transform(shape, [cos(A), -sin(A), sin(A), cos(A), X, Z])


def level(u):
    for (a, h), (b, k) in zip(PROFILE, PROFILE[1:]):
        if u <= b:
            return h + (k - h) * max(0.0, (u - a) / (b - a))
    return LOW


# Graded arms of the Wende junction. (west, north, east, south, h00, du, dv)
# Each piece is a plane, not an axis-aligned step or a separate upper deck.
PADS = []


def along(u0, u1, v0, v1, h0, h1):
    PADS.append((u0, v0, u1, v1, h0, (h1 - h0) / (u1 - u0), 0.0))


def across(u0, u1, v0, v1, h0, h1):
    PADS.append((u0, v0, u1, v1, h0, 0.0, (h1 - h0) / (v1 - v0)))


# Northern lane by Huiyuan 11 and the narrower path between two rows of trees.
SPUR_GRADE = [(21.5, HIGH), (23.5, -0.196), (45.0, -4.548), (48.0, level(48)), (END, LOW)]
for (u, h), (s, k) in zip(SPUR_GRADE, SPUR_GRADE[1:]):
    along(u, s, -24.75, -12.5, h, k)
along(END, 69.0, -24.75, 12.5, LOW, LOW)
# East avenue, including the northbound junction with 682188155.
for u, s, h, k in [
    (69.0, 72.0, LOW, -4.791),
    (72.0, 83.0, -4.791, -3.88),
    (83.0, 88.0, -3.88, -3.702),
    (88.0, 104.0, -3.702, -3.702),
    (104.0, 109.0, -3.702, -3.442),
    (109.0, 143.0, -3.442, -0.209),
    (143.0, 148.0, -0.209, HIGH),
]:
    along(u, s, -14.9, 8.4, h, k)
across(88.0, 104.0, -66.0, -62.0, HIGH, -0.156)
across(88.0, 104.0, -62.0, -19.0, -0.156, -3.524)
across(88.0, 104.0, -19.0, -14.9, -3.524, -3.702)
# The road that leads south to Wenchang merges beside the crossing.
for u, s in [(35.0, 48.0), (48.0, END), (END, 69.0)]:
    along(u, s, 12.5, 23.0, level(u), level(s))
# Less than 2 cm crossfall at the foot of the southern approach.
across(35.0, 60.0, 23.0, 26.0, LOW, LOW)
across(35.0, 60.0, 26.0, 31.0, LOW, -4.701)
across(35.0, 60.0, 31.0, 83.0, -4.701, -0.206)
across(35.0, 60.0, 83.0, 88.0, -0.206, HIGH)


def elevation(u, v):
    if abs(u) <= END + 0.0001 and abs(v) <= WIDTH + 0.0001:
        return level(u)
    for l, n, r, s, h, du, dv in PADS:
        if l - 0.0001 <= u <= r + 0.0001 and n - 0.0001 <= v <= s + 0.0001:
            return h + du * (u - l) + dv * (v - n)
    return None


for j in range(29):
    step = 69.0 + 0.336 * j
    h = LOW + (HIGH - LOW) * (j + 1) / 29
    along(step, 69.0 + 0.336 * (j + 1), -24.75, -22.14, h, h)
APRON = unary_union([box(*pad[:4]) for pad in PADS])
EXCAVATION = transform(APRON)
# Keep the old planted buffer. A global change to the vegetation generator
# would reassign tree IDs and corrupt the meaning of saved damage elsewhere.
PAINT_CUT = EXCAVATION.buffer(0.094, join_style=2)
SIDE_ROUTE = [
    (59.8, -6.75),
    (56.6, -10.42),
    (53.8, -12.84),
    (50.4, -14.43),
    (45.6, -14.85),
    (37.0, -14.85),
    (27.0, -14.85),
    (23.6, -15.53),
    (20.5, -17.31),
    (18.95, -21.4),
]


def strike(batch, path, height, width, colour):
    """Clip only the stock markings that were painted on the old flat ground."""
    line = LineString(path)
    if colour == 0xE8B35D and line.intersects(cedar_island.PAINT_CUT):
        line = line.difference(cedar_island.PAINT_CUT)
        for part in lines(line):
            batch.stroke(list(part.coords), height, width, colour)
        return
    if not line.intersects(PAINT_CUT):
        batch.stroke(path, height, width, colour)
        return
    for part in lines(line.difference(PAINT_CUT)):
        batch.stroke(list(part.coords), height, width, colour)


def outline(shape):
    return [[round(x, 4), round(z, 4)] for x, z in list(shape.exterior.coords)[:-1]]


def p(u, v, h):
    return pair(world(u, v), h)


def mapped(batch, shape, h, du, dv, colour, scale):
    if shape.is_empty:
        return
    batch.floor(
        transform(shape),
        h,
        colour,
        scale,
        lambda x, z: sum(a * b for a, b in zip(local(x, z), (du, dv))),
    )


def bake(city):
    m = city.m
    data = city.D
    index = len(data["tunnels"])
    data["tunnels"].append([round(X, 4), round(Z, 4), round(A, 7), round(HALF, 4), 33.0, WIDTH, -LOW])
    data.setdefault("profiles", []).append(
        dict(
            index=index,
            type="avenue",
            samples=[[round(a, 6) for a in (u, *world(u, 0), A, h)] for u, h in PROFILE],
            aprons=[[round(a, 7) for a in pad] for pad in PADS],
        )
    )
    city.tunholes.append(city.rectangle(X, Z, 2 * END, 2 * WIDTH, A))
    city.tunTop.append(city.rectangle(X, Z, 2 * HALF, 2 * WIDTH + 0.5, A))
    _bridge(city)
    _surface(m)


def _bridge(city):
    m = city.m
    solid = m.at(X, Z)
    metal = m.at(X, Z, "metal")
    glow = m.at(X, Z, "glow")
    # The roof soffit slopes only at the drip lip, with a recessed light on
    # each side. Keep over 3.2 m clear at the high end for the campus shuttle.
    solid.cube(X, -0.26, Z, 2 * HALF, 0.58, 2 * WIDTH + 0.28, 0x9B9F9E, A, True)
    for u in range(-18, 19, 4):
        x, z = world(u, 0.0)
        solid.cube(x, -0.58, z, 0.23, 0.122, 2 * WIDTH, 0x808687, A, True)
        for v in (-7.78, 7.78):
            x, z = world(u + 0.29, v)
            solid.cube(x, -0.61, z, 1.98, 0.12, 0.54, 0x555C60, A, True)
            glow.cube(x, -0.68, z, 1.82, 0.045, 0.382, 0xFFEFD0, A, True)
    for side in (-1, 1):
        u = side * HALF
        x, z = world(u, 0.0)
        solid.cube(x, -0.31, z, 0.55, 0.752, 2 * WIDTH + 0.62, 0xA6ACAB, A, True)
        solid.cube(*p(u + 0.284 * side, 0.0, -0.573), 0.064, 0.096, 2 * WIDTH + 0.66, 0x676E70, A, True)
        # Vertical bars and parallel tubes behind the long navy inscription.
        for v in range(-61, 62):
            metal.cube(*p(u, 0.206 * v, 0.647), 0.096, 1.32, 0.053, 0x6B8090, A, True)
        for y in (0.122, 1.25, 1.38):
            metal.cube(*p(u, 0.0, y), 0.16, 0.084, 25.61, 0x627988, A, True)
        for h in (0.23, 0.53, 0.83):
            metal.rod(
                p(u - side * 0.21, -13.9, h), p(u - side * 0.21, 13.9, h), 0.112, 0x72818A, sides=8
            )
        text = "全面推进一流特色研究型大学建设" if side > 0 else "南京信息工程大学"
        w = 15.32 if side > 0 else 8.45
        solid.cube(*p(u + 0.192 * side, 0.0, 0.46), 0.129, 1.116, w + 0.13, 0x2F465C, A, True)
        city.sign(text, *p(u + 0.263 * side, 0.0, 0.46), w, 1.06, A - side * pi / 2, "road")
        for v in (-11.62, 11.62):
            solid.cube(*p(u, v, -2.304), 0.86, 4.81, 0.84, 0x9CA3A1, A, True)
            for h in (-2.14, -1.89):
                solid.cube(*p(u + 0.44 * side, v, h), 0.033, 0.139, 0.836, 0xE8D8A3, A, True)
            for y in (-0.8, -0.45, -0.10):
                solid.cube(*p(u, v, y), 1.01, 0.098, 1.08, 0x838B8A, A, True)


def _surface(m):
    asphalt = m.at(X, Z, "asphalt")
    pavement = m.at(X, Z, "paving")
    paint = m.at(X, Z, "paint")
    stone = m.at(X, Z)
    for (a, h), (b, k) in zip(PROFILE, PROFILE[1:]):
        covered = abs((a + b) * 0.5) < HALF

        def ribbon(dest, r0, r1, r2, r3, y, colour, tile):
            dest.quad(
                p(a, r0, h + y),
                p(a, r1, h + y),
                p(b, r3, k + y),
                p(b, r2, k + y),
                colour,
                (a / tile, r0 / tile, a / tile, r1 / tile, b / tile, r3 / tile, b / tile, r2 / tile),
            )

        # Match the slightly skew approach centre at both shoulders.
        def center(u):
            return -0.062 * max(0.0, u - HALF) + 0.00427 * max(0.0, -u - HALF)

        l, r = center(a), center(b)
        ribbon(asphalt, -WIDTH, WIDTH, -WIDTH, WIDTH, 0.0, 0x999EA2 if covered else 0xE8E8E6, 7.8)
        ribbon(paint, l - 0.061, l + 0.061, r - 0.061, r + 0.061, 0.016, 0xE4B357, 1.0)
        for side in (-1, 1):
            offset = side * 4.19
            ribbon(
                paint,
                l + offset - 0.055,
                l + offset + 0.055,
                r + offset - 0.055,
                r + offset + 0.055,
                0.017,
                0xE8E8D9,
                1.0,
            )
            v, w = l + side * 6.09, r + side * 6.09
            # The footpath flares into the side streets. Keep the crossing
            # flush there, including the opening for the smaller right fork.
            exposed = a >= (48.0 if side < 0 else 35.0)
            if exposed:
                if a == (48.0 if side < 0 else 35.0):
                    lo, hi = sorted((v, side * WIDTH))
                    pavement.quad(
                        p(a, lo, h + 0.084),
                        p(a, hi, h + 0.084),
                        p(a + 1.07, hi, level(a + 1.07) + 0.006),
                        p(a + 1.07, lo, level(a + 1.07) + 0.006),
                        0xD5D2C8,
                        (
                            a / 4.5,
                            lo / 4.5,
                            a / 4.5,
                            hi / 4.5,
                            (a + 1.07) / 4.5,
                            hi / 4.5,
                            (a + 1.07) / 4.5,
                            lo / 4.5,
                        ),
                    )
                    for q in (lo, hi):
                        face = [
                            p(a, q, h - 0.002),
                            p(a, q, h + 0.084),
                            p(a + 1.07, q, level(a + 1.07) + 0.006),
                        ]
                        stone.tri(*face, 0x939389)
                        stone.tri(*face[::-1], 0x939389)
                continue
            ribbon(
                pavement,
                *sorted((v, side * WIDTH)),
                *sorted((w, side * WIDTH)),
                0.084,
                0x999FA3 if covered else 0xE0DCD2,
                4.5,
            )
            stone.quad(
                p(a, v, h - 0.02), p(a, v, h + 0.085), p(b, w, k + 0.085), p(b, w, k - 0.02), 0x91918C
            )
            ribbon(
                stone,
                *sorted((v, v + side * 0.185)),
                *sorted((w, w + side * 0.185)),
                0.087,
                0xC1BFB3,
                1.0,
            )
    # Westbound zebra immediately beyond the Wende junction.
    for j in range(-7, 8):
        v = j * 0.803
        a, b = 48.55, 52.59
        paint.quad(
            p(a, v - 1.98 - 0.216, level(a) + 0.019),
            p(a, v - 1.98 + 0.216, level(a) + 0.019),
            p(b, v - 1.98 + 0.216, level(b) + 0.019),
            p(b, v - 1.98 - 0.216, level(b) + 0.019),
            0xF0EFDF,
        )
    # Walks, verge and curb paint for the three open approaches.
    spur = LineString(SIDE_ROUTE).buffer(1.164, quad_segs=6)
    lane = LineString(
        [
            (14.0, -27.4),
            (15.08, -24.76),
            (18.95, -21.4),
            (24.41, -20.1),
            (48.83, -20.63),
            (54.65, -19.77),
            (58.5, -16.36),
            (60.37, -11.38),
            (61.12, -2.38),
        ]
    )
    main = LineString([(END, -2.05), (61.12, -2.38), (95.81, -4.55), (115.48, -3.93), (149.0, -3.86)])
    south = LineString(
        [
            (48.0, 89.0),
            (44.88, 59.03),
            (44.76, 33.26),
            (46.67, 23.45),
            (50.05, 18.89),
            (57.1, 14.88),
            (60.16, 9.38),
            (61.12, -2.38),
        ]
    )
    north = LineString([(92.95, -68.0), (93.12, -58.88), (94.33, -34.26), (95.81, -4.55)])
    paved = unary_union(
        [
            centre.buffer(w, quad_segs=4)
            for centre, w in [(main, 6.08), (lane, 3.105), (south, 3.31), (north, 3.75)]
        ]
    )
    boundary = paved.buffer(-0.44).boundary.buffer(0.055)
    median = main.buffer(0.062, cap_style=2)
    for l, n, r, s, h, du, dv in PADS:
        tile = box(l, n, r, s)
        h -= du * l + dv * n
        for dest, shape, y, colour, size in [
            (pavement, tile, -0.012, 0xD2D2C9, 4.9),
            (asphalt, tile.intersection(paved), 0.0, 0xE8E8E6, 7.8),
            (paint, tile.intersection(boundary), 0.015, 0xE9E7DA, 1.0),
            (paint, tile.intersection(median), 0.018, 0xE4B357, 1.0),
            (pavement, tile.intersection(spur), 0.024, 0xEAE2CF, 3.2),
        ]:
            mapped(dest, shape, h + y, du, dv, colour, size)


def _edges(m, data):
    """Cap only exposed changes of level. The northern and southern openings
    are real gaps in the retaining walls as well as in the collision outline.
    """
    stone = m.at(X, Z, "cement")
    metal = m.at(X, Z, "metal")
    solid = m.at(X, Z)
    blocks = data.setdefault("siteSolids", [])

    def edge(a, b, h, k, cap, railing=True):
        length = hypot(b[0] - a[0], b[1] - a[1])
        if length < 0.03:
            return
        bottom = min(h, k) - 0.14
        tip = cap + 0.925 if railing else cap
        if railing:
            blocks.append(
                [
                    outline(LineString([world(*a), world(*b)]).buffer(0.115, cap_style=3)),
                    round(tip, 3),
                    round(bottom, 3),
                ]
            )
        f = [p(*a, h - 0.125), p(*a, cap), p(*b, cap), p(*b, k - 0.125)]
        for face in (f, f[::-1]):
            stone.quad(
                *face, 0x9BA19D, (0, 0, 0, (cap - h) / 3, length / 3, (cap - k) / 3, length / 3, 0)
            )
        if not railing:
            return
        mid = ((a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5)
        angle = A + atan2(b[1] - a[1], b[0] - a[0])
        solid.cube(*p(*mid, cap), length + 0.016, 0.104, 0.239, 0xB4B4AA, angle, True)
        for y, r in ((0.31, 0.023), (0.82, 0.035)):
            metal.rod(p(*a, cap + y), p(*b, cap + y), r, 0x6A7C83, sides=6)
        count = ceil(length / 1.83)
        for j in range(count):
            u, v = (q + (r - q) * j / count for q, r in zip(a, b))
            metal.rod(p(u, v, cap), p(u, v, cap + 0.858), 0.038, 0x5D7077, sides=5)

    # Follow the outer boundary, including the grade breaks of each arm.
    cut = box(-END, -WIDTH, END, WIDTH)
    ring = list(APRON.union(cut).exterior.coords)
    for a, b in zip(ring, ring[1:]):
        u, v = (0.5 * (k + l) for k, l in zip(a, b))
        if abs(u) <= END + 0.0001 and abs(v) <= WIDTH + 0.0001:
            continue
        if abs(u - SPUR_GRADE[0][0]) < 0.001 or (69.01 < u < 78.76 and -24.751 < v < -22.139):
            continue
        if abs(u - 69.0) < 0.001 and -24.75 < v < -14.9:
            # Exclude only the first tread of the side access flight.
            edge((69.0, -22.14), (69.0, -14.9), LOW, LOW, 0.108)
            continue
        h, k = elevation(*a), elevation(*b)
        if min(h, k) < -0.001:
            edge(a, b, h, k, 0.108)
    for side in (-1, 1):
        v = WIDTH * side
        for (a, h), (b, k) in zip(PROFILE, PROFILE[1:]):
            if a >= (48.0 if side < 0 else 35.0):
                continue
            covered = abs(0.5 * (a + b)) < HALF
            if side < 0 and a >= HALF:
                continue
            edge((a, v), (b, v), h, k, -0.34 if covered else 0.108, not covered)
    # The planted divider rises with the side path. Start with a low rounded
    # nosing at the crossing and expose progressively more stone at the bridge.
    knots = [(HALF, HIGH), *SPUR_GRADE[:-1]]
    rng = Random(167)
    for (a, h), (b, k) in zip(knots, knots[1:]):
        steps = ceil((b - a) / 0.87)
        for j in range(steps):
            u = a + (b - a) * j / steps
            v = a + (b - a) * (j + 1) / steps
            left = h + (k - h) * j / steps + 0.205
            right = h + (k - h) * (j + 1) / steps + 0.205
            low = min(level(u), level(v)) - 0.112
            blocks.append(
                [outline(transform(box(u, -12.745, v, -12.241))), max(left, right) + 0.51, low]
            )
            for lateral in (-12.711, -12.289):
                face = [
                    p(u, lateral, low),
                    p(u, lateral, left),
                    p(v, lateral, right),
                    p(v, lateral, low),
                ]
                if lateral > -12.5:
                    face.reverse()
                stone.quad(
                    *face,
                    0xA7A89D,
                    (
                        0.0,
                        0.0,
                        0.0,
                        (left - low) / 3.0,
                        (v - u) / 3.0,
                        (right - low) / 3.0,
                        (v - u) / 3.0,
                        0.0,
                    ),
                )
            solid.quad(
                p(u, -12.716, left),
                p(u, -12.284, left),
                p(v, -12.284, right),
                p(v, -12.716, right),
                0xBEBDAE,
            )
            for lateral in (-12.719, -12.281):
                metal.rod(p(u, lateral, left), p(v, lateral, right), 0.054, 0x737467, sides=6)
            if u < 42.0:
                for dy, radius in ((0.24, 0.018), (0.72, 0.038)):
                    metal.rod(
                        p(u, -12.5, left + dy), p(v, -12.5, right + dy), radius, 0x6E7D78, sides=6
                    )
                if j % 2 == 0:
                    metal.rod(p(u, -12.5, left), p(u, -12.5, left + 0.73), 0.038, 0x6E7D78, sides=5)
            for lateral, base in [(-12.5, (left + right) * 0.5), (-11.91, level(u) + 0.063)]:
                scale = rng.uniform(0.71, 1.02)
                m.place(
                    "shrub",
                    *p((u + v) * 0.5, lateral, base),
                    A + rng.uniform(-0.22, 0.22),
                    scale * 0.75,
                    scale * 0.92,
                    0.455,
                    rng.choice((0xB3C581, 0x98BA78, 0xBCDA9B)),
                )
        solid.cube(*p(b, -12.5, k + 0.022), 0.047, 0.369, 0.46, 0x959988, A, True)
    # Preserve the existing entrance and upper landing at Huiyuan 11.
    # A 2.6 m wide flight along the wall reaches the lowered service lane.
    paving = m.at(X, Z, "slabs")
    paving.floor(transform(box(20.0, -27.32, 80.8, -24.75)), 0.036, 0xD1CFC4, 3.2)
    for j in range(29):
        a = 69.0 + j * 0.336
        b = a + 0.336
        h = LOW + (HIGH - LOW) * (j + 1) / 29
        solid.cube(*p((a + b) * 0.5, -23.445, h - 0.122), 0.336, 0.244, 2.61, 0xB3B3A8, A, True)
        solid.cube(*p(a + 0.036, -23.445, h + 0.009), 0.072, 0.017, 2.56, 0xDCD5B8, A, True)
        for v in (-24.69, -22.2):
            if j % 4 == 0:
                metal.rod(p(a, v, h), p(a, v, h + 0.962), 0.037, 0x5C7379, sides=6)
    for v in (-24.69, -22.2):
        metal.rod(p(69.0, v, LOW + 1.115), p(78.744, v, HIGH + 0.953), 0.05, 0x5C7379)
        edge((69.0, v), (78.744, v), LOW, LOW, 0.082, False)
        blocks.append([outline(transform(box(69.0, v - 0.073, 78.744, v + 0.073))), 1.04, LOW - 0.1])
    # Graded side walls at the mouths, below the camera envelope.
    for u in (-HALF, HALF):
        for v in (-11.62, 11.62):
            blocks.append(
                [outline(transform(box(u - 0.44, v - 0.43, u + 0.44, v + 0.43))), -0.04, -4.997]
            )


def _fixtures(m, data):
    """Keep the existing transform/collider indices. Local plants and poles
    have their actual base heights on the lowered streets.
    """
    rng = Random(2290)
    trees, lamps = data["trees"], data["lamps"]
    # Move specimens out of the footway strip and away from the zebra mouth.
    changes = [
        ((26.02, -13.58), (25.45, -16.55)),
        ((29.33, -13.66), (29.87, -16.55)),
        ((34.92, -12.99), (35.64, -16.55)),
        ((43.79, -13.54), (43.23, -16.55)),
        ((51.57, -13.89), (50.4, -16.68)),
        ((53.39, -26.27), (47.84, -27.19)),
        ((43.5, -26.96), (41.47, -27.17)),
        ((55.82, -8.91), (53.94, -9.08)),
        ((56.68, 4.75), (56.68, 5.92)),
    ]
    changes = [(world(*a), world(*b)) for a, b in changes]

    def move(x, z):
        for a, b in changes:
            if hypot(x - a[0], z - a[1]) < 0.045:
                return b
        return x, z

    def seat(x, z):
        u, v = local(x, z)
        if abs(u) < HALF and abs(v) <= WIDTH:
            return 0.0
        h = elevation(u, v)
        if h is None:
            return 0.0
        if abs(u) <= END and abs(v) <= WIDTH:
            c = -0.062 * max(0.0, u - HALF)
            if abs(v - c) > 6.15 and u < (48.0 if v < 0 else 35.0):
                h += 0.084
        return round(h, 4)

    for name, rows in m.instances.items():
        if name not in ("plane0", "plane1", "osmanthus", "lamp", "bin", "shrub", "bench"):
            continue
        for row in rows:
            x, z = row[0], row[2]
            if not (-1857.0 < x < -1625.0 and 115.0 < z < 300.0):
                continue
            row[0], row[2] = move(x, z)
            row[1] = round(row[1] + seat(row[0], row[2]), 4)
    for rows in (trees, lamps):
        for row in rows:
            if -1857.0 < row[0] < -1625.0 and 115.0 < row[1] < 300.0:
                row[:2] = [round(t, 3) for t in move(*row[:2])]
    # New trees are appended so all existing cylinder indices remain stable.
    # They grow from individual soil wells level with the stone pavements.
    for u, side in [
        (24.0, -1),
        (31.4, -1),
        (39.2, -1),
        (46.0, -1),
        (24.0, 1),
        (31.0, 1),
        (38.8, 1),
        (45.2, 1),
    ]:
        v = side * 8.18 - 0.062 * (u - HALF)
        h = seat(*world(u, v))
        x, z = world(u, v)
        size = rng.uniform(1.16, 1.41)
        m.place(
            "plane1" if side < 0 else "plane0",
            x,
            h,
            z,
            rng.uniform(-pi, pi),
            size * 1.1,
            size,
            size * 1.1,
            0xC0DDA5 if side < 0 else 0xCDDB9F,
        )
        trees.append([round(x, 3), round(z, 3), round(0.25 * size, 3)])
        wall = m.at(x, z)
        wall.cube(x, h + 0.015, z, 1.56, 0.067, 1.52, 0x605846, A, True)
        for z1 in (-0.78, 0.78):
            wall.cube(*p(u, v + z1, h + 0.079), 1.72, 0.104, 0.103, 0xB0AEA0, A, True)
            wall.cube(*p(u + z1, v, h + 0.079), 0.103, 0.104, 1.51, 0xB0AEA0, A, True)
    for u in range(26, 48, 2):
        v = -16.56
        h = elevation(u, v)
        m.place("shrub", *p(u, v, h), rng.random() * pi, 0.74, 0.46, 0.33, 0x8EAE64)
    for key, rows in [("trees", trees), ("lamps", lamps)]:
        bases = {}
        for idx, (x, z, *_) in enumerate(rows):
            if -1857.0 < x < -1625.0 and 115.0 < z < 300.0:
                h = seat(x, z)
                if abs(h) > 0.002:
                    bases[str(idx)] = h
        data.setdefault("fixtureBases", {})[key] = bases


def _banners(m, data):
    solid = m.at(X, Z)
    metal = m.at(X, Z, "metal")
    for u, v in [(46.9, -8.76), (33.89, 7.11)]:
        h = level(u) + 0.095
        x, z = world(u, v)
        metal.rod(p(u, v, h), p(u, v, h + 6.17), 0.079, 0x364047, 0.044, 8)
        data["siteSolids"].append([outline(Point(x, z).buffer(0.093, quad_segs=3)), h + 6.17, h - 0.03])
        for y in (2.785, 5.21):
            metal.rod(p(u, v - 0.923, h + y), p(u, v + 0.923, h + y), 0.025, 0x5D6B79, sides=5)
        for s in (-1, 1):
            middle = v + s * 0.456
            solid.cube(*p(u, middle, h + 4.0), 0.045, 2.39, 0.798, 0x193251, A, True)
            for row, y in enumerate((3.08, 3.12, 3.159, 4.66, 4.7)):
                solid.cube(
                    *p(u + 0.029, middle, h + y), 0.008, 0.018, 0.68 - 0.083 * row, 0x7799AA, A, True
                )
            metal.rod(
                p(u + 0.024, middle, h + 4.94),
                p(u + 0.036, middle, h + 4.94),
                0.113,
                0xBED0D0,
                sides=16,
            )
            metal.rod(
                p(u + 0.037, middle, h + 4.94),
                p(u + 0.041, middle, h + 4.94),
                0.085,
                0x234665,
                sides=16,
            )
            for i in range(8):
                angle = i * pi / 4
                metal.rod(
                    p(u + 0.045, middle, h + 4.94),
                    p(u + 0.045, middle + 0.069 * cos(angle), h + 4.94 + 0.069 * sin(angle)),
                    0.007,
                    0xC8D3CD,
                    sides=4,
                )
            columns = (
                "加快高水平|科技自立自强|引领发展新质生产力"
                if s > 0
                else "踔厉奋发创一流|助力中国式现代化建设"
            )
            x, z = world(u + 0.025, middle)
            data["signs"].append(
                [
                    columns,
                    round(x, 4),
                    round(h + 3.914, 4),
                    round(z, 4),
                    0.724,
                    1.42,
                    round(A - pi / 2, 6),
                    "wenda",
                    "",
                ]
            )


def finish(m, data, drive):
    _fixtures(m, data)
    _edges(m, data)
    _banners(m, data)
    data["roads"].append(
        [2.3, "", "footway", [[round(k, 3) for k in world(*q)] for q in SIDE_ROUTE], "wenda-north-walk"]
    )
    cedar_island.bake(m, data, drive)
