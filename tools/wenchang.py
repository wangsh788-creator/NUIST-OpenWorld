"""Wenchang underpasses, south of Wende. East is +x, south +z.
The OSM service ways have layer=-1, as does the footway. The former
drawing ran the service road across Pancheng Xinjie at grade. Use a
survey-relative design with two different deck profiles. Samples below
are the single source for meshes, travel height, collision and routing.
"""

import math, bisect
from math import sin, cos, pi, hypot, atan2
from shapely.geometry import Polygon, LineString, Point
from geometry import xz, pair, plus

CX, CZ, A = -1740.955, 384.16, -0.146019
TREAD = 0.354
RISE = 0.165
FLIGHT = 12 * TREAD
MIDDLE = 1.74
LOW = 0.78
HIGH = 0.69
RAMP = LOW + 2 * FLIGHT + MIDDLE + HIGH
HALF = 10.66
WIDTH = 2.84
SY = -3.26
L = 18.1
R = 39.4
LANE = 4.47
DIP = 4.78
ELEV = 0.046
XING = "1057158537"
STAIR = "1498513300"
REPLACED = {XING, "1057158535", "1057158536", STAIR}


def uv(x, y):
    return xz(CX, CZ, A, x, y)


# Tangents in local metres. A reverse bend opens into a straight
# sightline under the road, and a second turn runs south of Wende.
control = [
    (-66, -0.94, 0.018),
    (-50, -0.56, 0.098),
    (-35, 3.82, 0.485),
    (-23, 9.84, 0.434),
    (-10, 13.65, 0.136),
    (0, 15.13, 0.215),
    (10, 19.36, 0.716),
    (18, 29.4, 1.72),
    (27, 43.45, 1.13),
    (38, 51.56, 0.38),
    (53, 53.0, -0.04),
    (73, 49.0, -0.16),
]


def hermite(x):
    for (a, y0, m0), (b, y1, m1) in zip(control, control[1:]):
        if x <= b + 0.001:
            h = b - a
            t = max(0.0, min((x - a) / h, 1.0))
            return (
                y0
                + (y1 - y0) * t * t * (3 - 2 * t)
                + h * (t * (1 - t) ** 2 * m0 - t * t * (1 - t) * m1)
            )
    return control[-1][1]


# Convert the curve to distance measured from the boulevard. Resample at
# exact portal sections so that curbs and bridge fascia share vertices.
source = []
lengths = []
for i in range(-660, 731):
    q = uv(i * 0.1, hermite(i * 0.1))
    lengths.append(0.0 if not source else lengths[-1] + math.dist(q, source[-1]))
    source.append(q)
lengths = [s - lengths[660] for s in lengths]


def mid(s):
    i = bisect.bisect_right(lengths, s)
    t = (s - lengths[i - 1]) / (lengths[i] - lengths[i - 1])
    return tuple(a + (b - a) * t for a, b in zip(source[i - 1], source[i]))


def path(s, r=0):
    x, z = mid(s)
    a, b = mid(s - 0.23)
    u, v = mid(s + 0.23)
    ang = atan2(v - b, u - a)
    return x - r * sin(ang), z + r * cos(ang), ang


def height(s):
    t = max(0, min(1, (abs(s) - L) / R))
    return ELEV - DIP * (1 - t * t * (3 - 2 * t))


def mark(s, r, h):
    x, z, a = path(s, r)
    return x, h, z


def stair(s, r=0):
    return uv(s, r + SY)


def stairpoint(s, r, h):
    return pair(stair(s, r), h)


def interval(a, b, n):
    return [a + (b - a) * i / n for i in range(n + 1)]


POSITIONS = sorted(
    set(round(v, 4) for v in interval(-L, L, 48) + interval(L, L + R, 56) + interval(-L - R, -L, 56))
)


def drives():
    # The public driveways terminate on the surface. The two subterranean
    # links pass below their fences, with a separate rise and separate exits.
    pts = [path(s)[:2] for s in POSITIONS[::4]]
    a = HALF + RAMP
    west = [uv(-63.0, -1.0), pts[0]]
    east = [pts[-1], uv(47.0, 52.75), uv(56.0, 52.45), uv(66.0, 50.11), uv(78.0, 47.2), uv(87.0, 45.94)]
    return [
        ("1057158536", west, 7.94, "", "service"),
        (XING, pts, 8.86, "文畅隧道", "service"),
        ("1057158535", east, 8.88, "", "service"),
        (
            STAIR,
            [stair(-a), stair(-HALF), stair(0), stair(HALF), stair(a)],
            5.58,
            "文畅人行通道",
            "steps",
        ),
        (
            "wenchang-walk-west",
            [uv(-62, -1.0), uv(-53, -5.21), uv(-37, -5.72), stair(-a)],
            4.83,
            "",
            "footway",
        ),
        (
            "wenchang-walk-east",
            [stair(a), uv(23.3, SY), uv(26.3, SY), uv(28.5, -22.0)],
            3.45,
            "",
            "footway",
        ),
        ("wenchang-gate-east", [uv(-3.49, -22.0), uv(21.61, -22.0)], 7.15, "", "service"),
        (
            "wenchang-gate-west",
            [
                uv(-3.49, -22.0),
                uv(-22.0, -22.0),
                uv(-28.1, -18.63),
                uv(-31.3, -12.7),
                uv(-34.4, -10.74),
                uv(-50.0, -10.78),
                uv(-57.8, -9.11),
                uv(-61.83, -6.84),
                uv(-63.0, -1.0),
            ],
            6.78,
            "",
            "service",
        ),
    ]


def profile(city, key, cx, cz, a, half, slope, w, d, points):
    i = len(city.D["tunnels"])
    city.D["tunnels"].append(
        [round(cx, 4), round(cz, 4), round(a, 7), round(half, 4), round(slope, 4), w, d]
    )
    city.D.setdefault("profiles", []).append(
        {"index": i, "type": key, "samples": [[round(k, 6) for k in q] for q in points]}
    )


def shaft(city):
    seq = [(s, *path(s), height(s)) for s in POSITIONS]
    profile(city, "drive", *path(0), L, R, LANE, DIP, seq)

    def band(r, vs):
        return Polygon([path(s, -r)[:2] for s in vs] + [path(s, r)[:2] for s in reversed(vs)])

    deck = band(LANE + 0.12, [s for s in POSITIONS if abs(s) <= L])
    ditch = band(LANE, POSITIONS)
    assert ditch.is_valid and deck.is_valid
    city.tunholes.append(ditch)
    city.tunTop.append(deck)
    city.po("文畅隧道", *path(0)[:2], "tunnel", path(0)[2] + pi / 2)
    # Cover slab, aggregate walls, joint lines and a matte ceiling.
    rock = city.m.at(CX, CZ, "cement")
    slab = city.m.at(CX, CZ)
    glow = city.m.at(CX, CZ, "glow")
    road = city.m.at(CX, CZ, "tarmac")
    metal = city.m.at(CX, CZ, "metal")
    city.m.at(CX, CZ, "grass").floor(deck, 0.011, 0xBFFFA1, 12.5)
    for i, (s, t) in enumerate(zip(POSITIONS, POSITIONS[1:])):
        covered = abs((s + t) / 2) < L
        h, k = height(s), height(t)
        j = (s + t) * 0.5

        def surface(batch, left, right, up, col, tex=1):
            batch.quad(
                mark(s, left, h + up),
                mark(s, right, h + up),
                mark(t, right, k + up),
                mark(t, left, k + up),
                col,
                (s / tex, left / tex, s / tex, right / tex, t / tex, right / tex, t / tex, left / tex),
            )

        def wall(batch, r, lo, hi, col):
            p = [mark(s, r, lo[0]), mark(s, r, hi[0]), mark(t, r, hi[1]), mark(t, r, lo[1])]
            if r < 0:
                p.reverse()
            batch.quad(
                *p, col, (s / 4, lo[0] / 4, s / 4, hi[0] / 4, t / 4, hi[1] / 4, t / 4, lo[1] / 4)
            )

        surface(road, -LANE, LANE, 0, 0xA9B4BD if covered else 0xE4E5E6, 5.1)
        for r in (-0.123, 0.123):
            surface(slab, r - 0.043, r + 0.043, 0.013, 0xFFC554)
        if covered:
            slab.quad(
                mark(s, -LANE, -0.613),
                mark(t, -LANE, -0.613),
                mark(t, LANE, -0.613),
                mark(s, LANE, -0.613),
                0x707980,
            )
        for side in (-1, 1):
            r = LANE * side
            top = -0.59 if covered else 0.37
            wall(rock, r, (h - 0.04, k - 0.04), (top, top), 0xC4CCD0 if covered else 0xD6D7D3)
            wall(slab, r * 0.997, (h, k), (h + 0.36, k + 0.36), 0x425769)
            wall(slab, r * 0.996, (h + 0.39, k + 0.39), (h + 0.48, k + 0.48), 0x237797)
            if h < -1.46 and k < -1.46:
                for dy, y, col in [(1.08, 0.29, 0x207B98), (1.43, 0.052, 0x7FCADC)]:
                    wall(slab, r * 0.996, (h + dy, k + dy), (h + dy + y, k + dy + y), col)
                if i % 3 == 0:
                    metal.rod(
                        mark(s, r * 0.992, h + 0.23),
                        mark(s, r * 0.992, top - 0.05),
                        0.018,
                        0x708187,
                        sides=4,
                    )
            if not covered:
                for up, rad, colour in [
                    (0.34, 0.138, 0xABBABC),
                    (0.75, 0.026, 0x778F99),
                    (1.17, 0.044, 0x627681),
                ]:
                    metal.rod(mark(s, r, up), mark(t, r, up), rad, colour, sides=5)
                if i % 2 == 0:
                    metal.rod(mark(s, r, 0.33), mark(s, r, 1.193), 0.049, 0x4C6C80, sides=5)
            for offset, width, level, col in [
                (0.29, 0.257, 0.12, 0xABB1B7),
                (0.53, 0.13, 0.016, 0xFAF6E3),
            ]:
                edge = r - side * offset
                surface(slab, edge - width * 0.5, edge + width * 0.5, level, col)
            wall(slab, r - side * 0.418, (h, k), (h + 0.13, k + 0.13), 0x68717A)
            if i % 4 == 0:
                slab.rod(
                    mark(s, r * 0.959, h + 0.28), mark(t, r * 0.959, k + 0.28), 0.052, 0xFFB326, sides=5
                )
            if not covered:
                continue
            metal.rod(
                mark(s, side * 2.64, -0.684), mark(t, side * 2.64, -0.684), 0.089, 0x4D5E6D, sides=5
            )
            if i % 8 < 5:
                glow.rod(
                    mark(s, side * 2.64, -0.767), mark(t, side * 2.64, -0.767), 0.092, 0xFFEFC8, sides=6
                )
            if i % 6 == 0:
                metal.rod(mark(s, r, -0.79), mark(s, r * 0.944, -0.62), 0.12, 0x475766, sides=4)
            # Repeated directional chevron panels in the buried section.
            if i % 8 == 0:
                for dz in (-1.0, 1.0):
                    slab.rod(
                        mark(j, r * 0.974, h + 2.26),
                        mark(j - side * 0.48, r * 0.974, h + 2.26 + dz * 0.31),
                        0.091,
                        0xFFCB44,
                        sides=4,
                    )
    # Entry portals, height band, arrows and lighting.
    for side in (-1.0, 1.0):
        station = side * L
        x, z, yaw = path(station)
        slab.cube(x, -0.21, z, 0.54, 0.846, LANE * 2 + 0.59, 0x6B747B, yaw, True)
        for n in range(-7, 8):
            a, y, b = mark(station + side * 0.288, 0.59 * n, -0.53)
            slab.cube(a, y, b, 0.043, 0.155, 0.594, 0xFFC450 if n % 2 else 0x303941, yaw, True)
        x, z, _ = path(station + side * 0.311)
        city.sign(
            ("中苑" if side == 1 else "东苑") + " · 文畅隧道",
            x,
            -0.087,
            z,
            4.13,
            0.625,
            yaw - side * pi / 2,
            "road",
            "CENTRAL" if side == 1 else "EAST",
        )
        for r in (-LANE, LANE):
            a, y, b = mark(station, r, -2.24)
            slab.cube(a, y, b, 0.74, 5.23, 0.31, 0xB7BEBE, yaw, True)
            glow.rod(
                mark(station + side * 0.409, r, -0.46),
                mark(station + side * 0.409, r, -4.23),
                0.059,
                0xFFECCD,
                sides=6,
            )
        for q in (31.5, 49.9):
            s = q * side
            r = -side * 1.94

            def pt(delta, offset):
                v = s + delta * side
                return mark(v, r + offset, height(v) + 0.029)

            slab.rod(pt(1.0, 0), pt(-1.26, 0), 0.115, 0xFFFFFF, sides=4)
            for t in (-0.61, 0.61):
                slab.rod(pt(0.07, t), pt(-1.26, 0), 0.109, 0xFFFFFF, sides=4)


def stairs(city):
    gap = city.rectangle(*stair(0), 2 * (HALF + RAMP), 2 * WIDTH, A)
    deck = city.rectangle(*stair(0), 2 * HALF, 2 * (WIDTH + 0.22), A)
    city.tunholes.append(gap)
    city.tunTop.append(deck)
    wall = city.m.at(CX, CZ, "solid")
    trim = city.m.at(CX, CZ)
    stone = city.m.at(CX, CZ, "slabs")
    rail = city.m.at(CX, CZ, "metal")
    glow = city.m.at(CX, CZ, "glow")
    t = stairpoint
    zero = ELEV - 24 * RISE
    city.po("文畅人行通道", *stair(0), "tunnel", A + pi / 2)
    # Store the risers explicitly. Each interval owns the height immediately
    # to its right. The horizontal rectangles are also the rendered treads.
    runs = [(HALF, HALF + LOW, zero, False)]
    for j in range(2):
        start = HALF + LOW + j * (FLIGHT + MIDDLE)
        for i in range(12):
            runs.append(
                (start + i * TREAD, start + (i + 1) * TREAD, zero + (1 + i + 12 * j) * RISE, True)
            )
        runs.append(
            (
                start + FLIGHT,
                start + FLIGHT + (MIDDLE if j == 0 else HIGH),
                zero + 12 * (j + 1) * RISE,
                False,
            )
        )
    sections = (
        [(-b, -a, h) for a, b, h, k in runs[::-1]]
        + [(-HALF, HALF, zero)]
        + [(a, b, h) for a, b, h, k in runs]
    )
    samples = [(a, *stair(a), A, h) for a, b, h in sections]
    samples.append((HALF + RAMP, *stair(HALF + RAMP), A, ELEV))
    profile(city, "stairs", *stair(0), A, HALF, RAMP, WIDTH, 24 * RISE, samples)

    def cube(obj, s, r, y, w, d, h, col):
        x, z = stair(s, r)
        obj.cube(x, y, z, w, h, d, col, A, True)

    cube(trim, 0, 0, -0.261, 2 * HALF, 2 * WIDTH + 0.5, 0.51, 0x798791)
    city.m.at(CX, CZ, "grass").floor(deck, 0.011, 0xBFFFA1, 12.5)
    # Warm tiles and a continuous blue wall datum along the corridor.
    stone.floor(deck, zero, 0xD3CBBF, 2.13)
    for r in (-1, 1):
        cube(trim, 0, r * 1.92, zero + 0.002, 2 * HALF, 0.283, 0.016, 0x6B8490)
        cube(trim, 0, r * 0.063, zero + 0.009, 2 * HALF, 0.052, 0.01, 0xDFBD76)
        cube(wall, 0, r * (WIDTH + 0.115), (zero - 0.29) * 0.5, 2 * HALF, 0.26, -zero - 0.09, 0xE1E3DF)
        cube(trim, 0, r * (WIDTH - 0.025), zero + 0.24, 2 * HALF, 0.068, 0.5, 0x445B69)
        cube(trim, 0, r * (WIDTH - 0.02), zero + 1.423, 2 * HALF, 0.07, 0.241, 0x176785)
        cube(trim, 0, r * (WIDTH - 0.023), zero + 1.627, 2 * HALF, 0.07, 0.052, 0x52B4B7)
        for k in range(-7, 8):
            cube(rail, k * 1.42, r * (WIDTH - 0.035), zero * 0.5, 0.042, 0.036, -zero - 0.03, 0x829CA7)
        for k in (-7.55, -2.6, 2.6, 7.55):
            cube(trim, k, r * (WIDTH - 0.104), zero + 2.14, 2.32, 0.112, 0.881, 0x293B4B)
            u, v = stair(k, r * (WIDTH - 0.183))
            city.sign(
                "往中苑" if r == 1 else "往东苑",
                u,
                zero + 2.14,
                v,
                2.21,
                0.748,
                A + (pi if r == 1 else 0),
                "road",
                "CENTRAL CAMPUS" if r == 1 else "EAST CAMPUS",
            )
    for k in range(-4, 5):
        cube(rail, k * 2.4, 0, -0.519, 0.348, 4.9, 0.136, 0x304552)
        cube(glow, k * 2.4, 0, -0.598, 0.182, 4.41, 0.033, 0xFFF3D5)
    for sign in [-1.0, 1.0]:
        for i, (a, b, h, step) in enumerate(runs):
            y = (a + b) * 0.5 * sign
            l = b - a
            p = city.rectangle(*stair(y), l + 0.001, 2 * WIDTH, A)
            stone.floor(p, h, 0xD0CEC8 if step else 0xAAA99D, 1.954)
            if step:
                cube(trim, sign * a, 0, h - 0.084, 0.018, WIDTH * 2, 0.168, 0x93999B)
                cube(trim, sign * (a + 0.046), 0, h + 0.008, 0.051, WIDTH * 2 - 0.32, 0.012, 0x404D54)
                cube(trim, sign * (a + 0.098), 0, h + 0.01, 0.029, WIDTH * 2 - 0.32, 0.012, 0xF3E7C2)
            else:
                for d in (-0.089, 0.089):
                    cube(trim, y + d, 0, h + 0.005, 0.127, WIDTH * 2 - 0.48, 0.018, 0xEABE6F)
            for side in (-1, 1):
                r = side * (WIDTH + 0.114)
                cube(wall, y, r, (h + 0.4) * 0.5, l + 0.002, 0.32, 0.55 - h, 0xD7D7D3)
                cube(trim, y, r, 0.425, l + 0.012, 0.385, 0.152, 0x526A79)
                if step:
                    cube(trim, y, r - side * 0.183, h + 0.148, l + 0.001, 0.055, 0.315, 0x39647B)
        for side in (-1, 1):
            r = (WIDTH - 0.196) * side
            for j in (0, 1):
                a = HALF + LOW + j * (FLIGHT + MIDDLE)
                h = zero + j * 12 * RISE
                for dh in (0.935, 0.63):
                    rail.rod(
                        t(a * sign, r, h + dh),
                        t((a + FLIGHT) * sign, r, h + 12 * RISE + dh),
                        0.039,
                        0xBBC2C5,
                        sides=7,
                    )
                    rail.rod(
                        t((a + FLIGHT) * sign, r, h + 12 * RISE + dh),
                        t((a + FLIGHT + (MIDDLE if j == 0 else 0.431)) * sign, r, h + 12 * RISE + dh),
                        0.039,
                        0xBBC2C5,
                        sides=7,
                    )
                for k in (0, 3, 6, 9, 12):
                    p = (a + k * TREAD) * sign
                    rail.rod(
                        t(p, r, h + k * RISE), t(p, r, h + k * RISE + 0.941), 0.038, 0x718591, sides=6
                    )
            for i in range(9):
                p = sign * (HALF + RAMP * i / 8.0)
                cube(rail, p, side * (WIDTH + 0.105), 0.795, 0.066, 0.067, 0.713, 0x326676)
            for dh in (0.681, 1.11):
                rail.rod(
                    t(sign * HALF, side * (WIDTH + 0.105), dh),
                    t(sign * (HALF + RAMP), side * (WIDTH + 0.105), dh),
                    0.041,
                    0x245667,
                    sides=6,
                )
        # A continuous standing-seam rain canopy and illuminated blade signs.
        for k in range(5):
            s = sign * (HALF + RAMP * k / 4.0)
            for r in (-WIDTH - 0.12, WIDTH + 0.12):
                cube(rail, s, r, 1.68, 0.158, 0.179, 2.616, 0x426075)
                cube(trim, s, r, 2.77, 0.265, 0.274, 0.373, 0xD1DCDD)
                cube(rail, s, r, 3.0, 0.86, 0.332, 0.117, 0x568496)
            cube(rail, s, 0, 3.158, 0.162, 2 * WIDTH + 0.93, 0.178, 0xE2E5E4)
            cube(glow, s, 0, 3.037, 0.083, 3.97, 0.065, 0xFFF3D5)
        for k in range(-6, 7):
            r = k * 0.521
            cube(
                trim,
                sign * (HALF + RAMP * 0.5),
                r,
                3.37 - abs(r) * 0.05,
                RAMP + 1.02,
                0.526,
                0.135,
                0x53788D if k % 3 == 0 else 0x759DAB,
            )
            cube(
                trim,
                sign * (HALF + RAMP * 0.5),
                r - 0.253,
                3.446 - abs(r) * 0.05,
                RAMP + 1.02,
                0.043,
                0.086,
                0xA6C2C9,
            )
        s = sign * (HALF + RAMP + 0.429)
        cube(trim, s, 0, 2.871, 0.21, 6.86, 0.833, 0x164A68)
        cube(glow, s + sign * 0.11, 0, 3.215, 0.04, 6.78, 0.047, 0x8CE3DF)
        x, z = stair(s + sign * 0.124)
        city.sign(
            "文畅通道 · 行人楼梯",
            x,
            2.852,
            z,
            4.04,
            0.599,
            A - sign * pi / 2,
            "road",
            "WENCHANG   /   PEDESTRIANS",
        )
        s = sign * (HALF + 0.148)
        cube(trim, s, 0, -0.334, 0.315, WIDTH * 2 + 0.34, 0.732, 0x174863)
        x, z = stair(s + 0.171 * sign)
        city.sign(
            "中苑" if sign > 0 else "东苑",
            x,
            -0.328,
            z,
            2.37,
            0.546,
            A - sign * pi / 2,
            "road",
            "CENTRAL" if sign > 0 else "EAST",
        )


def bake(city):
    stairs(city)
    shaft(city)
