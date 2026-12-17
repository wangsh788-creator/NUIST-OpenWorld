"""The planted traffic island between Mingde and Shangxian, looking west.
Keep the whitewashed cedar as an individual branching tree, not three
crossed planes. Scale and planting positions are photo-based estimates.
"""

from math import sin, cos, atan2, pi, hypot
from random import Random

from shapely.geometry import LineString, Point
from geometry import xz, pair, norm, tint

# Middle of the same straight OSM leg as 404874360, west of the T junction.
WEST = (-1946.14, 230.48)
EAST = (-1873.81, 218.4)
A = atan2(EAST[1] - WEST[1], EAST[0] - WEST[0])
X, Z = xz(*EAST, A, -27.43, 0.0)
LENGTH = 16.7
PAINT_CUT = LineString([xz(X, Z, A, s, 0.0) for s in (-LENGTH, LENGTH)]).buffer(0.34, cap_style=2)


def at(u, v=0.0):
    return xz(X, Z, A, u, v)


def pt(u, v, h):
    return pair(at(u, v), h)


def _divide(data, m):
    (road,) = [row for row in data["roads"] if row[4] == "404874360"]
    assert tuple(road[3][-3]) == WEST and tuple(road[3][-2]) == EAST

    def mark(s):
        return [round(k, 4) for k in s]

    # Keep the full width on the original avenue. Each branch carries traffic
    # between the two shared junctions with a full bus-width lane to spare.
    end = road[3][-2:]
    road[3] = road[3][:-2] + [mark(at(-LENGTH))]
    paint = m.at(X, Z, "paint")
    for side, name in ((-1, "north"), (1, "south")):
        points = []
        stripes = []
        for j in range(-22, 23):
            x = LENGTH * j / 22.0
            t = max(0.0, min(1.0, (LENGTH - abs(x)) / (LENGTH - 4.05)))
            q = t * t * (3.0 - 2.0 * t)
            points.append(mark(at(x, side * 3.88 * q)))
            stripes.append(at(x, side * 2.06 * q))
        data["roads"].append([3.9, "", "service", points, "mingde-cedar-" + name])
        paint.stroke(stripes, 0.076, 0.114, 0xE7B65C)
        for j in range(-4, 5):
            x = 1.84 * j
            t = min(1.0, (LENGTH - abs(x)) / (LENGTH - 4.05))
            v = side * 2.06 * t * t * (3.0 - 2.0 * t)
            paint.stroke(
                [at(x - 0.34, v + side * 0.24), at(x + 0.33, v + side * 0.24)], 0.077, 0.092, 0xE8E3D2
            )
    data["roads"].append([road[0], "", "service", [mark(at(LENGTH)), *end], "mingde-east"])


def _cedar(m):
    rng = Random(90403)
    trunk = m.at(X, Z, "bark")
    solid = m.at(X, Z)
    needles = m.at(X, Z, "branch")

    def axis(h):
        return (0.12 * sin(h * 0.37) + 0.02 * h, 0.117 * sin(h * 0.56) - 0.01 * h)

    levels = [
        (0.36, 0.464),
        (0.85, 0.382),
        (1.93, 0.317),
        (5.6, 0.278),
        (8.5, 0.237),
        (10.75, 0.197),
        (14.46, 0.14),
        (17.5, 0.101),
        (19.72, 0.064),
        (21.18, 0.019),
    ]
    for (h, r), (y, q) in zip(levels, levels[1:]):
        trunk.rod(pt(*axis(h), h - 0.066), pt(*axis(y), y), r, 0x756D5D, q, 13, False)
    solid.rod(pt(*axis(0.38), 0.38), pt(*axis(0.85), 0.872), 0.479, 0xC8C9B9, 0.397, 16, False)
    solid.rod(pt(*axis(0.85), 0.815), pt(*axis(1.93), 1.879), 0.401, 0xE2E1CF, 0.345, 16, False)
    for i in range(11):
        a = i * 2 * pi / 11
        trunk.rod(
            pt(0.11, 0.014, 0.909),
            pt(0.752 * cos(a), 0.734 * sin(a), 0.518),
            0.138,
            0x645947,
            0.065,
            6,
            False,
        )

    def spray(x, z, h, a, width, depth):
        # A flattened fan follows the twig; a second, tilted fringe hangs
        # below the outer tips. Different densities preserve the open tiers.
        tone = tint(
            rng.choice((0x8CAEA0, 0x8AB09C, 0x95B595, 0xA1BDA5, 0x92B191)), rng.uniform(0.83, 1.23)
        )
        for j in (0, 1):
            ang = a + j * 0.93 + rng.uniform(-0.31, 0.31)

            def leaf(u, v):
                k, l = xz(x, z, ang, u * 0.58 * width, v * depth * 0.536)
                y = h + v * depth * (0.125 if not j else 0.382) - u * 0.142 * width
                return pt(k, l, y)

            needles.quad(
                leaf(-1, -1),
                leaf(-1, 1),
                leaf(1, 1),
                leaf(1, -1),
                tone,
                n=norm((0.17 * cos(ang), 1, 0.17 * sin(ang))),
                shade=(tint(tone, 0.73), tone, tint(tone, 1.26), tint(tone, 0.83)),
            )

    for t, (height, span, arms) in enumerate(
        (
            (7.78, 5.87, 4),
            (9.89, 5.73, 5),
            (11.68, 4.14, 4),
            (13.42, 4.84, 5),
            (14.77, 3.31, 4),
            (15.84, 4.43, 6),
            (17.26, 3.04, 5),
            (18.07, 3.48, 5),
            (19.58, 2.42, 4),
            (20.43, 1.57, 4),
        )
    ):
        for j in range(arms):
            a = t * 2.39996 + (j + rng.uniform(-0.16, 0.16)) * 2 * pi / arms
            h = height + rng.uniform(-0.47, 0.44)
            length = span * rng.uniform(0.69, 1.09)
            x, z = axis(h)

            def limb(f):
                u, v = xz(x, z, a, f * length, sin(f * pi) * length * 0.059)
                return u, v, h + length * (0.172 * sin(f * pi) - 0.127 * f * f)

            radius = 0.027 + 0.013 * length
            for k in range(6):
                q = (k + 1) / 6
                trunk.rod(
                    pt(*limb(k / 6)),
                    pt(*limb(q)),
                    radius * (1 - 0.143 * k),
                    0x716E62,
                    radius * (1 - 0.145 * (k + 1)),
                    5,
                    False,
                )
                if k < 2:
                    continue
                u, v, y = limb(q)
                for side in (-1, 1):
                    turn = a + side * rng.uniform(0.48, 1.43)
                    d = (1.32 - q * 0.71) * rng.uniform(0.61, 1.07) * min(1.4, length * 0.41)
                    l, n = xz(u, v, turn, d, 0.0)
                    b = y + rng.uniform(-0.16, 0.31)
                    trunk.rod(pt(u, v, y), pt(l, n, b), radius * 0.268, 0x646051, 0.007, 4, False)
                    spray((u + l) * 0.5, (v + n) * 0.5, 0.5 * (y + b), turn, d * 1.22 + 0.34, 0.84)
                    for direction in (-0.52, 0.41) if k > 3 else (0.41,):
                        xx, zz = xz(l, n, turn + direction, d * 0.32, 0.0)
                        drop = rng.uniform(0.13, 0.58)
                        spray(xx, zz, b - drop, turn + direction, d * 0.62 + 0.271, 0.652)
    for j in range(5):
        spray(*axis(20.88), 20.88 + j * 0.135, j * 1.26, 1.49 - j * 0.163, 0.813)


def _bed(m, data):
    tree = m.at(X, Z)
    metal = m.at(X, Z, "metal")
    stone = m.at(X, Z, "cement")
    circular = LineString([at(-1.36), at(1.36)])

    def ring(radius):
        return circular.buffer(radius, quad_segs=14)

    for y, h, r, col in [
        (0.012, 0.196, 1.746, 0x777470),
        (0.185, 0.514, 1.659, 0x73564E),
        (0.503, 0.652, 1.714, 0x9A8579),
        (0.642, 0.681, 1.543, 0x635949),
    ]:
        patch = ring(r)
        stone.walls(patch, y, h, col)
        stone.floor(patch, h, col)
    rim = ring(1.669).exterior
    slots = 64
    for j in range(slots):

        def pos(i):
            q = rim.interpolate(i / slots, normalized=True)
            return q.x, q.y

        a, b = pos(j), pos(j + 1)
        x, z = (0.5 * (x + y) for x, y in zip(a, b))
        yaw = atan2(b[1] - a[1], b[0] - a[0])
        if j % 2 == 0:
            for h in (0.271, 0.471):
                tree.cube(x, h, z, 0.18, 0.053, 0.026, 0xE3D3AC, yaw, True)
        tree.cube(x, 0.654, z, 0.235, 0.021, 0.134, 0xC8B3A2 if j % 2 else 0x9D8679, yaw, True)
        x, z = 0.75 * x + 0.25 * X, 0.75 * z + 0.25 * Z
        if j % 2 == 0:
            m.place("shrub", x, 0.617, z, yaw, 0.326, 0.481, 0.398, 0x9FBE63 if j % 6 else 0xC5C16B)
    data.setdefault("siteSolids", []).append(
        [[[round(x, 4), round(z, 4)] for x, z in list(ring(1.742).exterior.coords)[:-1]], 0.687, -0.08]
    )
    # Collision follows the trunk even when jumping over the stone curb.
    data["siteSolids"].append(
        [
            [
                [round(x, 4), round(z, 4)]
                for x, z in list(Point(at(0.12, 0.0)).buffer(0.334, quad_segs=5).exterior.coords)[:-1]
            ],
            7.5,
            0.58,
        ]
    )
    for side in (-1, 1):
        u = 2.832 * side
        metal.rod(pt(u, 0.0, 0.538), pt(u, 0.0, 1.49), 0.047, 0x727C7D, sides=8)
        tree.rod(pt(u, 0.0, 1.428), pt(u + 0.06 * side, 0.0, 1.428), 0.372, 0xD6DBCF, sides=32)
        tree.rod(
            pt(u + 0.058 * side, 0.0, 1.428),
            pt(u + 0.076 * side, 0.0, 1.428),
            0.339,
            0x20528C,
            sides=32,
        )

        def mark(a, r):
            return pt(u + 0.088 * side, r * cos(a), 1.428 + r * sin(a))

        for j in range(3):
            a = 2 * pi * j / 3
            for k in range(6):
                tree.rod(
                    mark(a + k * 0.222, 0.202),
                    mark(a + (k + 1) * 0.222, 0.202),
                    0.021,
                    0xE6E6DF,
                    sides=5,
                )
            tree.tri(mark(a + 1.72, 0.188), mark(a + 1.206, 0.128), mark(a + 1.284, 0.284), 0xEEF0E4)
            tree.tri(mark(a + 1.72, 0.188), mark(a + 1.284, 0.284), mark(a + 1.206, 0.128), 0xEEF0E4)


def _verges(m, data):
    """Whitewashed pollards above low planting, with open views to the doors."""
    from river_facades import _street_plane

    rng = Random(21917)
    for j, group in enumerate(("planeMingde0", "planeMingde1")):
        _street_plane(m, group, 4019 + j)
        b = m.prefab(group, "solid")
        b.rod((0.0, -0.029, 0.0), (0.013, 0.34, 0.009), 0.256, 0xDBDACB, 0.176, 8, False)
        b.rod((0.013, 0.321, 0.009), (-0.026, 0.848, 0.011), 0.178, 0xE6E4D5, 0.152, 8, False)
    for key in ("plane0", "plane1"):
        rows = m.instances.get(key, [])
        keep = []
        for row in rows:
            x, z = row[0] - X, row[2] - Z
            u, v = x * cos(A) + z * sin(A), -x * sin(A) + z * cos(A)
            if not (-49.0 < u < 16.0 and 7.25 < v < 12.0):
                keep.append(row)
                continue
            group = "planeMingde" + str(rng.randrange(2))
            row[3] = round(A + rng.uniform(-0.27, 0.27), 4)
            row[4:7] = [1.29, round(rng.uniform(1.65, 2.12), 3), 1.33]
            m.instances[group].append(row)
        rows[:] = keep
    for u in (-42.5, -34.6, -23.2, -5.58, 3.48, 12.63):
        # The north side is the entrance of Mingde. Leave its stair and
        # canopy pad open; the rest of this strip is a narrow sidewalk.
        if -21.0 < u < 7.0:
            continue
        x, z = at(u, -6.74)
        if any(hypot(x - a, z - b) < 2.2 for a, b, *_ in data["trees"] + data["lamps"]):
            continue
        m.place("planeMingde1", x, 0.0, z, A + pi, 1.33, 1.83, 1.26)
        data["trees"].append([round(x, 3), round(z, 3), 0.24])
    for j in range(88):
        u = -48.0 + j * 0.763
        if -23.0 < u < -17.0 or -5.0 < u < 1.25 or 8.0 < u < 11.3:
            continue
        v = 8.62 + rng.uniform(-0.32, 0.29)
        m.place(
            "shrub",
            *pt(u, v, 0.008),
            rng.random() * pi,
            0.55,
            rng.uniform(0.41, 0.71),
            0.61,
            rng.choice((0xBBC085, 0xC9D187, 0xA4C878, 0x9FBB76)),
        )


def bake(m, data, drive):
    _divide(data, m)
    _bed(m, data)
    _cedar(m)
    _verges(m, data)
