"""Oufang Garden over the existing mapped pond. Local axes follow the west
facade of Oufang Building. The three reference views constrain the straight bridge,
the zigzag boardwalk and the west and east shorelines. Decorative
details and distances between turns are estimated from the reference photographs.
"""

from math import atan2, ceil, cos, dist, pi, sin, tau
from random import Random
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
from geometry import Batch, pair, rings, tint
from oufang_facade import YAW, local, plan, rect, outline

# The straight northern crossing is separate from the pier to the pavilion.
# Keep the original swim access at (-11.4, 47.0) open on the north bank.
NORTH = -6.65
BRIDGE = [(NORTH, 69.04), (NORTH, 25.65)]
PAV = (4.7, 45.8)
PIER = [
    (28.0, 55.6),
    (22.6, 55.6),
    (22.6, 61.52),
    (15.4, 61.52),
    (15.4, 58.12),
    (10.68, 58.12),
    (10.68, 54.8),
    (7.34, 54.8),
    (7.34, 51.56),
    (PAV[0], 51.56),
    PAV,
]
HEIGHT = 0.202
RED, LACQUER, WALNUT = 0x843A2D, 0x5F332A, 0x543631
TILE, COPING = 0xC6704B, 0xE19363


def point(u, d, h):
    return pair(plan(u, d), h)


def _world(g):
    return Polygon(
        [plan(*p) for p in g.exterior.coords], [[plan(*p) for p in r.coords] for r in g.interiors]
    )


def _rim(row):
    a = local(*row[:2])
    b = local(*row[2:4])
    return all(-12.0 < u < 28.0 and 25.8 < d < 69.0 for u, d in (a, b))


def openings(rails):
    """Shorten three bank spans in place, preserving every original rail ID.
    The remaining short sections are appended with the new pier colliders.
    """
    cut = []
    for row in rails:
        if not _rim(row):
            continue
        a, b = local(*row[:2]), local(*row[2:4])
        if min(a[0], b[0]) < NORTH - 1.26 and max(a[0], b[0]) > NORTH + 1.26:
            axis, v, r = 0, NORTH, 1.26
        elif min(a[0], b[0]) > 26.0 and min(a[1], b[1]) < 54.0 < 57.0 < max(a[1], b[1]):
            axis, v, r = 1, PIER[0][1], 1.11
        else:
            continue
        lo, hi = sorted((a, b), key=lambda q: q[axis])

        def edge(at):
            t = (at - lo[axis]) / (hi[axis] - lo[axis])
            return [round(q, 3) for q in plan(*(x + (y - x) * t for x, y in zip(lo, hi)))]

        parts = [[*edge(lo[axis]), *edge(v - r), row[-1]], [*edge(v + r), *edge(hi[axis]), row[-1]]]
        parts.sort(key=lambda p: dist(p[:2], p[2:4]))
        cut.append(parts[0])
        row[:] = parts[1]
    if len(cut) != 3:
        raise ValueError("Oufang pond banks changed. Check all three landings.")
    return cut


def _block(data, shape, top, bottom=-0.51):
    data["siteSolids"].append([outline(shape), round(top, 4), round(bottom, 4)])


def _fences(m):
    """Two metre bays. Negative spaces in the stone fret are open on both faces."""
    b = m.prefab("gardenStone")
    for h, w, t, d, col in (
        (0.095, 2.0, 0.14, 0.205, 0xADA89E),
        (0.195, 2.0, 0.058, 0.212, 0xCBC3B6),
        (0.688, 2.0, 0.094, 0.164, 0xBBB4A9),
        (0.936, 2.0, 0.115, 0.153, 0xC1BBAE),
    ):
        b.cube(0.0, h, 0.0, w, t, d, col, base=True)
    for x in (-0.475, 0.475):
        # The central stone tablet is suspended within a stepped cloud fret.
        for s in (-1, 1):
            b.cube(x + s * 0.414, 0.435, 0.0, 0.131, 0.434, 0.127, 0xBBB6AC, base=True)
            for t in (-1, 1):
                b.cube(x + s * 0.306, 0.435 + t * 0.157, 0.0, 0.11, 0.122, 0.127, 0xBBB6AD, base=True)
                b.cube(x + s * 0.149, 0.435 + t * 0.189, 0.0, 0.211, 0.056, 0.127, 0xBCB7AF, base=True)
            b.cube(x + s * 0.224, 0.435, 0.0, 0.1, 0.097, 0.124, 0xB6B1A7, base=True)
        b.cube(x, 0.435, 0.0, 0.35, 0.18, 0.129, 0xBAB4A9, base=True)
        b.cube(x, 0.435, 0.0, 0.107, 0.438, 0.117, 0xBEB9AD, base=True)
        b.cube(x, 0.802, 0.0, 0.099, 0.16, 0.115, 0xA29D93, base=True)
        b.cube(x, 0.798, 0.0, 0.082, 0.124, 0.082, 0xCEC9BB, pi * 0.25, True)
    b = m.prefab("gardenStonePost")
    for y, r, h, col in (
        (0.544, 0.217, 1.09, 0xB4AEA4),
        (0.112, 0.272, 0.222, 0xA7A198),
        (1.011, 0.258, 0.074, 0x9E988E),
        (1.096, 0.226, 0.1, 0xB7AD9D),
        (1.184, 0.266, 0.124, 0xC2BAAC),
        (1.257, 0.216, 0.037, 0xD2CABD),
    ):
        b.cube(0.0, y, 0.0, r, h, r, col, base=True)
    b = m.prefab("gardenWood")
    for y, h, w, col in (
        (0.093, 0.093, 0.082, WALNUT),
        (0.795, 0.076, 0.086, 0x68423A),
        (0.946, 0.077, 0.104, 0x6C483C),
        (0.987, 0.017, 0.109, 0x966252),
    ):
        b.cube(0.0, y, 0.0, 2.0, h, w, col, base=True)
    for i in range(11):
        b.cube((i - 5) * 0.176, 0.442, 0.0, 0.061, 0.658, 0.067, 0x624039 if i % 3 else WALNUT)
    b = m.prefab("gardenWoodPost")
    b.cube(0.0, 0.517, 0.0, 0.136, 1.12, 0.136, LACQUER, base=True)
    b.cube(0.0, 0.077, 0.0, 0.172, 0.183, 0.172, 0x462F29)
    b.cube(0.0, 1.084, 0.0, 0.15, 0.046, 0.15, 0x815047)
    b.cube(0.0, 1.115, 0.0, 0.121, 0.019, 0.121, 0x9E6D57)
    life = m.prefab("gardenRing")
    for i in range(32):

        def q(k):
            return (0.231 * cos(tau * k / 32), 0.84 + 0.231 * sin(tau * k / 32), 0.16)

        life.rod(q(i), q(i + 1), 0.051, 0xFFECD2 if i % 8 in (0, 1) else 0xFE723B, sides=8, cap=False)
    for x in (-0.155, 0.155):
        life.cube(x, 0.934, 0.105, 0.019, 0.171, 0.043, 0xA99277)


def _rail(m, a, b, posts, wood=False, h=0.0):
    length = dist(a, b)
    if length < 0.04:
        return
    yaw = atan2(b[1] - a[1], b[0] - a[0])
    n = max(1, round(length / (1.85 if wood else 2.18)))
    name = "gardenWood" if wood else "gardenStone"
    for j in range(n + 1):

        def at(t):
            return tuple(x + (y - x) * t / n for x, y in zip(a, b))

        x, z = at(j)
        key = (round(x, 2), round(z, 2))
        if key not in posts:
            m.place(name + "Post", x, h, z, yaw)
            posts.add(key)
        if j < n:
            x, z = at(j + 0.5)
            m.place(name, x, h, z, yaw, length / n * 0.5, 1.0, 1.0)


def _banks(m, data):
    for key in ("riverBank", "riverBankPost", "riverBridge", "riverBridgePost", "riverPier"):

        def keep(row):
            u, d = local(row[0], row[2])
            return not (-12.0 < u < 28.0 and 25.8 < d < 69.0)

        rows = m.instances[key]
        rows[:] = [r for r in rows if keep(r)]
    pieces = openings(data["waterRails"])
    for r in pieces:
        _block(data, LineString([r[:2], r[2:4]]).buffer(0.087, cap_style=3), 1.14)
    posts = set()
    for r in data["waterRails"] + pieces:
        if not _rim(r):
            continue
        a, b = r[:2], r[2:4]
        u, d = local((a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5)
        _rail(m, a, b, posts, wood=32.0 < d < 64.0 and (u < -10 or u > 24.0))
    for u, d, angle in ((9.44, 26.73, 0.0), (1.12, 67.47, pi)):
        m.place("gardenRing", *point(u, d, 0.0), YAW + angle)


def _deck(m, data, path, r, pavilion=False):
    # One union yields a continuous deck and true inside corners. Rail spans
    # on the two short end faces are omitted so the landing stays open.
    bounds = LineString(path).buffer(r, cap_style=2, join_style=2)
    ends = [Point(path[0])]
    if pavilion:
        u, d = PAV
        bounds = bounds.union(box(u - 2.91, d - 2.91, u + 2.91, d + 2.91))
    else:
        ends.append(Point(path[-1]))
    solid = m.at(*plan(*path[0]))
    world = _world(bounds)
    solid.floor(world, HEIGHT - 0.049, 0x3D2A28)
    solid.walls(world, HEIGHT - 0.159, HEIGHT - 0.048, 0x48322B)
    # Group boards by the run of the timber. A dark recessed backing remains
    # visible between them. The support piles extend below the waterline.
    rng = Random(19311)
    sections = []
    for i, (a, b) in enumerate(zip(path, path[1:])):
        ext0 = 0 if i == 0 else r
        ext1 = 0 if i == len(path) - 2 else r
        x, y = a
        u, v = b
        L = dist(a, b)
        dx, dy = (u - x) / L, (v - y) / L
        start = (x - dx * ext0, y - dy * ext0)
        end = (u + dx * ext1, v + dy * ext1)
        sections.append((start, end, r))
        n = ceil(L / 2.84)
        for j in range(n):
            t = (j + 0.25) / n
            for sign in (-1, 1):
                p = (x + dx * L * t + sign * dy * (r - 0.26), y + dy * L * t - sign * dx * (r - 0.26))
                solid.rod(point(*p, -1.62), point(*p, HEIGHT - 0.145), 0.137, 0x93897C, 0.13, 8, False)
    if pavilion:
        u, d = PAV
        sections.append(((u - 2.91, d), (u + 2.91, d), 2.91))
        for x in (-2.57, 0.0, 2.57):
            for y in (-2.57, 0.0, 2.57):
                solid.rod(
                    point(u + x, d + y, -1.52),
                    point(u + x, d + y, HEIGHT - 0.135),
                    0.148,
                    0x81776B,
                    0.14,
                    9,
                    False,
                )
    covered = Polygon()
    for a, b, half in reversed(sections):
        # City::ground expands the end caps by .15 m and the width by .03 m.
        # Trim those margins to avoid creating an invisible dry ledge.
        dx, dy = ((y - x) / dist(a, b) for x, y in zip(a, b))
        start = plan(a[0] + dx * 0.15, a[1] + dy * 0.15)
        end = plan(b[0] - dx * 0.15, b[1] - dy * 0.15)
        data["siteFloors"].append([*start, HEIGHT, *end, HEIGHT, 2 * half - 0.06])
        panel = LineString([a, b]).buffer(half, cap_style=2)
        fresh = panel.difference(covered)
        covered = covered.union(panel)
        for shape in rings(fresh):
            l, t, e, q = shape.bounds
            n = max(1, round((e - l if dx else q - t) / 0.154))
            for j in range(n):
                x1, x2 = (l + (e - l) * k / n for k in (j, j + 1)) if dx else (l, e)
                y1, y2 = (t + (q - t) * k / n for k in (j, j + 1)) if dy else (t, q)
                if min(x2 - x1, y2 - y1) < 0.016:
                    continue
                col = tint(0x8D594B, rng.uniform(0.84, 1.12))
                solid.cube(
                    *point((x1 + x2) / 2, (y1 + y2) / 2, HEIGHT - 0.031),
                    x2 - x1 - (0.007 if dx else 0),
                    0.046,
                    y2 - y1 - (0.007 if dy else 0),
                    col,
                    YAW,
                )
    posts = set()
    coords = list(bounds.exterior.coords)
    for a, b in zip(coords, coords[1:]):
        if any(e.distance(LineString([a, b])) < 0.01 for e in ends):
            continue
        start, end = plan(*a), plan(*b)
        _rail(m, start, end, posts, True, HEIGHT - 0.013)
        _block(data, LineString([start, end]).buffer(0.067, cap_style=3), HEIGHT + 1.027)


def _pavilion(m, data):
    u, d = PAV
    b = m.at(*plan(u, d))

    def here(x, z, h):
        return point(u + x, d + z, h)

    for x in (-1.72, 1.72):
        for z in (-1.72, 1.72):
            _block(data, Point(plan(u + x, d + z)).buffer(0.186, quad_segs=3), 3.18, HEIGHT - 0.03)
            for low, top, r, r2, col in (
                (0.19, 0.287, 0.223, 0.223, 0xA49D94),
                (0.287, 0.405, 0.208, 0.15, 0xC2B5A1),
                (0.405, 0.498, 0.171, 0.168, 0x73503C),
                (0.498, 2.89, 0.145, 0.133, RED),
                (2.89, 3.03, 0.173, 0.193, 0x934435),
            ):
                b.rod(here(x, z, low), here(x, z, top), r, col, r2, 14)
    rng = Random(3719)
    for j, (nx, nz) in enumerate(((1, 0), (0, 1), (-1, 0), (0, -1))):

        def xy(x, z):
            return nx * z - nz * x, nz * z + nx * x

        def at(x, z, h):
            return here(*xy(x, z), h)

        def beam(x, z, h, length, width, thick, col):
            b.cube(*at(x, z, h), length, thick, width, col, YAW + (j + 1) * pi * 0.5, True)

        if nz != 1:
            # Rail-backed timber seats on three sides. The west side opens
            # onto the last turn of the boardwalk.
            for i in range(4):
                beam(0.0, 1.363 + 0.111 * i, 0.641, 3.25, 0.102, 0.059, 0x935942)
            for x in (-1.31, 0.0, 1.31):
                beam(x, 1.53, 0.405, 0.121, 0.332, 0.414, LACQUER)
                beam(x, 1.748, 0.916, 0.076, 0.088, 0.542, LACQUER)
            beam(0.0, 1.74, 1.17, 3.23, 0.113, 0.092, RED)
            for i in range(15):
                beam(0.195 * (i - 7), 1.74, 0.889, 0.044, 0.045, 0.482, WALNUT)
            p, q = (plan(u + x, d + z) for x, z in (xy(-1.625, 1.55), xy(1.625, 1.55)))
            _block(data, LineString((p, q)).buffer(0.257, cap_style=2), 1.215, 0.192)
        beam(0.0, 1.72, 2.56, 3.24, 0.092, 0.083, 0x734731)
        beam(0.0, 1.72, 2.906, 4.26, 0.226, 0.18, LACQUER)
        beam(0.0, 1.72, 3.058, 4.75, 0.161, 0.124, 0x914234)
        for i in range(11):
            x = (i - 5) * 0.292
            beam(x, 1.72, 2.701, 0.035, 0.066, 0.232, RED)
            for sign in (-1, 1):
                beam(x + sign * 0.069, 1.72, 2.693 + sign * 0.035, 0.116, 0.064, 0.035, 0x975835)
                beam(x + sign * 0.11, 1.72, 2.693 + sign * 0.078, 0.034, 0.065, 0.094, 0x744132)
        for s in (-1, 1):
            beam(s * 1.72, 1.84, 2.92, 0.306, 0.569, 0.175, RED)
            beam(s * 1.72, 1.91, 3.047, 0.491, 0.923, 0.122, 0xA25032)
            b.rod(at(s * 1.72, 1.75, 2.59), at(s * 1.72, 2.27, 3.031), 0.083, RED, 0.119, 6, False)

        # A concave roof with a second sweep up to each hip. The clay
        # rolls, end discs and rounded ridge follow the same surface.
        def roof(k, r, lift=0.0):
            h = 3.214 + 1.59 * (1 - r) ** 2.05 + 0.306 * abs(k) ** 5 * r * r
            return at(2.83 * r * k, 2.83 * r, h + lift)

        rows, tiles = 8, 32
        for t in range(tiles):
            k, l = (2 * i / tiles - 1 for i in (t, t + 1))
            tile = tint(TILE, rng.uniform(0.87, 1.09))
            for i in range(rows):
                a, beta = (0.035 + 0.965 * q / rows for q in (i, i + 1))
                b.quad(roof(k, a), roof(l, a), roof(l, beta), roof(k, beta), tile)
                b.quad(
                    roof(k, beta, -0.136),
                    roof(l, beta, -0.136),
                    roof(l, a, -0.136),
                    roof(k, a, -0.136),
                    WALNUT,
                )
                if t:
                    b.rod(
                        roof(k, a, 0.014),
                        roof(k, beta, 0.014),
                        0.009 + a * 0.039,
                        COPING,
                        0.009 + beta * 0.039,
                        6,
                        False,
                    )
            b.quad(roof(k, 1.0), roof(l, 1.0), roof(l, 1.0, -0.136), roof(k, 1.0, -0.136), 0x97543B)
            b.rod(
                roof(k, 0.979, -0.022),
                at(2.865 * k, 2.865, 3.195 + 0.306 * abs(k) ** 5),
                0.058,
                0xBC6946,
                0.071,
                9,
            )
            if t % 2:
                b.rod(roof(k, 0.51, -0.122), roof(k, 1.0, -0.135), 0.036, 0x7B342B, 0.053, 6)
        tips = [roof(-1, 0.97, 0.108), at(-2.933, 2.933, 3.704), at(-3.022, 3.022, 3.876)]
        for i in range(rows):
            a, beta = (q / rows for q in (i, i + 1))
            b.rod(roof(-1, a, 0.096), roof(-1, beta, 0.096), 0.095, 0xD38157, 0.099, 9, False)
            b.rod(roof(-1, a, -0.03), roof(-1, beta, -0.03), 0.108, 0xA85A3B, 0.109, 8, False)
        for a, end in zip(tips, tips[1:]):
            b.rod(a, end, 0.086, 0xDC8451, 0.065, 9)
        b.rod(roof(-1, 0.915, 0.117), at(-2.62, 2.62, 3.747), 0.092, 0xCF7955, 0.018, 8)
    crown = (
        (4.697, 0.204),
        (4.806, 0.226),
        (4.883, 0.122),
        (4.963, 0.067),
        (5.061, 0.118),
        (5.268, 0.109),
        (5.349, 0.064),
        (5.387, 0.017),
    )
    for (h, r), (top, r2) in zip(crown, crown[1:]):
        b.rod(here(0, 0, h), here(0, 0, top), r, 0xD78557, r2, 14, False)
    _block(data, rect(u - 2.78, u + 2.78, d - 2.78, d + 2.78), 3.93, 3.056)
    _block(data, rect(u - 1.74, u + 1.74, d - 1.74, d + 1.74), 4.691, 3.91)


def _garden_walls(m, data):
    # A single reusable whitewashed bay. The window is a true opening in
    # the plaster, with a recessed fret, an octagonal reveal and a stone rim.
    w = 4.055
    h = 1.817
    b = m.prefab("gardenWall")

    def ring(size):
        return [(size * cos((i + 0.5) * pi / 4), h + size * sin((i + 0.5) * pi / 4)) for i in range(8)]

    cut = ring(0.558)
    plane = Batch()
    plane.floor(box(-w * 0.5, 0.67, w * 0.5, 2.415).difference(Polygon(cut)))
    for s in (-1, 1):
        for i in range(0, len(plane.i), 3):
            q = [(s * 0.161, plane.p[3 * k + 2], plane.p[3 * k]) for k in plane.i[i : i + 3]]
            b.tri(*(q if s > 0 else q[::-1]), 0xE9E1CE)

    def span(loop, a, bx, tone):
        for (z, y), (zz, yy) in zip(loop, loop[1:] + loop[:1]):
            b.quad((a, y, z), (bx, y, z), (bx, yy, zz), (a, yy, zz), tone)

    span(cut, 0.193, -0.193, 0x706B61)
    span(ring(0.617), -0.189, 0.189, 0x877F73)
    for s in (-1, 1):
        outer = ring(0.617)
        for i in range(8):
            z, y = cut[i]
            zz, yy = outer[i]
            end = (i + 1) % 8
            q = [
                (s * 0.189, y, z),
                (s * 0.189, yy, zz),
                (s * 0.189, outer[end][1], outer[end][0]),
                (s * 0.189, cut[end][1], cut[end][0]),
            ]
            b.quad(*(q if s < 0 else q[::-1]), 0x786F65)
        b.quad(
            (-0.161, 0.67, s * w * 0.5),
            (0.161, 0.67, s * w * 0.5),
            (0.161, 2.415, s * w * 0.5),
            (-0.161, 2.415, s * w * 0.5),
            0xDFD5C1,
            n=(0.0, 0.0, float(s)),
        )
    # Rotating a single angular motif by quarter turns gives a continuous
    # central knot. The voids on both sides reveal the foliage beyond.
    for k in range(4):
        x, y = round(cos(k * pi * 0.5)), round(sin(k * pi * 0.5))

        def bar(z1, h1, z2, h2):
            z = 0.5 * (z1 + z2)
            q = 0.5 * (h1 + h2)
            dz = abs(z1 - z2) + 0.023
            dh = abs(h1 - h2) + 0.023
            b.cube(
                0.0,
                h + z * y + q * x,
                z * x - q * y,
                0.072,
                dh if x else dz,
                dz if x else dh,
                0x776E61,
                base=True,
            )

        for row in (
            (-0.081, 0.081, 0.081, 0.081),
            (0.081, 0.081, 0.081, 0.265),
            (0.081, 0.176, 0.247, 0.176),
            (0.247, 0.176, 0.247, 0.401),
            (0.247, 0.401, -0.236, 0.401),
            (0.0, 0.401, 0.0, 0.516),
            (0.123, 0.401, 0.123, 0.519),
            (-0.123, 0.401, -0.123, 0.519),
            (0.161, 0.296, 0.247, 0.296),
            (-0.081, 0.257, 0.079, 0.257),
            (-0.081, 0.257, -0.081, 0.167),
            (-0.182, 0.274, -0.182, 0.404),
            (-0.232, 0.401, -0.232, 0.299),
            (-0.308, 0.289, -0.308, 0.436),
            (-0.308, 0.297, -0.18, 0.297),
            (-0.179, 0.26, -0.074, 0.26),
            (0.159, 0.296, 0.159, 0.402),
            (0.079, 0.257, 0.196, 0.257),
            (0.196, 0.256, 0.196, 0.177),
        ):
            bar(*row)
    for y, r, tone, thick in (
        (0.325, 0.391, 0x796C5E, 0.684),
        (0.654, 0.446, 0x574F47, 0.103),
        (0.735, 0.395, 0x83776A, 0.057),
        (2.394, 0.397, 0x72685A, 0.071),
        (2.451, 0.482, 0x615B50, 0.062),
        (2.518, 0.664, 0x46423E, 0.081),
        (2.737, 0.161, 0x554E47, 0.123),
        (2.834, 0.131, 0x8E8375, 0.081),
    ):
        b.cube(0.0, y, 0.0, r, thick, w, tone, base=True)
    for i in range(8):
        y = 0.037 + 0.077 * i
        b.cube(0.0, y, 0.0, 0.399, 0.008, w, 0x998D7D)
        for j in range(13):
            z = w * ((j + 0.23 + (i % 2) * 0.5) / 13 - 0.5)
            b.cube(0.0, y - 0.037, z, 0.397, 0.069, 0.01, 0x928776)
    for i in range(20):
        z = w * ((i + 0.5) / 20 - 0.5)
        for s in (-1, 1):
            b.rod((0.0, 2.712, z), (s * 0.345, 2.558, z), 0.061, 0x59534C, 0.072, 8)
            b.rod((s * 0.32, 2.569, z), (s * 0.37, 2.553, z), 0.076, 0x46423E, 0.076, 9)
            b.rod((s * 0.36, 2.559, z), (s * 0.38, 2.547, z), 0.047, 0x645E55, 0.051, 8)
            b.cube(s * 0.156, 2.569, z, 0.297, 0.054, 0.204, 0x4A4640)
    for u, start, count in ((-23.75, 39.0, 4), (29.31, 34.2, 4)):
        for j in range(count):
            m.place("gardenWall", *point(u, start + w * (j + 0.5), 0.0), YAW)
        _block(data, rect(u - 0.202, u + 0.202, start, start + count * w), 2.868, -0.035)


def _rockery(m, data):
    # Eroded garden stones on a pale rectangular plinth in the pond, plus
    # the outcrop at the far abutment of the straight crossing.
    rng = Random(839)
    b = m.at(*plan(*PAV))

    def rock(u, d, w, tall, y):
        last = []
        n = 10
        vec = [rng.uniform(0.74, 1.2) for _ in range(n)]
        lean = rng.uniform(-0.21, 0.21)
        for k, r in enumerate((0.83, 1.0, 0.79, 0.9, 0.68, 0.36, 0.08)):
            v = k / 6
            ring = []
            for j in range(n):
                theta = (j + rng.uniform(-0.23, 0.23)) * tau / n
                size = w * r * vec[j] * rng.uniform(0.77, 1.17)
                ring.append(
                    point(
                        u + lean * v + size * cos(theta),
                        d + 0.78 * size * sin(theta),
                        y + tall * (v + rng.uniform(-0.041, 0.036)),
                    )
                )
            if last:
                for j in range(n):
                    tone = tint(0x857C72, rng.uniform(0.61, 1.14))
                    b.tri(last[j - 1], ring[j - 1], ring[j], tone)
                    b.tri(last[j - 1], ring[j], last[j], tint(tone, rng.uniform(0.87, 1.15)))
            last = ring
        for j in range(2, n):
            b.tri(last[0], last[j], last[j - 1], 0xA2998D)

    for u, d in ((9.9, 43.43), (-9.0, 29.12)):
        if u > 0:
            b.cube(*point(u, d, -0.325), 2.18, 0.553, 1.72, 0x8B8478, YAW)
            for s in (-1, 1):
                b.cube(*point(u + s * 1.02, d, -0.025), 0.128, 0.17, 1.74, 0xAEA593, YAW)
                b.cube(*point(u, d + s * 0.81, -0.025), 2.12, 0.176, 0.103, 0xB9AF9F, YAW)
        for x, z, r, t in (
            (0.0, 0.0, 0.43, 1.31),
            (-0.54, 0.173, 0.24, 0.57),
            (0.47, -0.062, 0.27, 0.73),
            (0.35, 0.293, 0.22, 0.411),
            (-0.151, -0.37, 0.286, 0.328),
        ):
            rock(u + x, d + z, r, t * (1.32 if u < 0 else 1.0), -0.058 if u > 0 else -0.624)
        _block(data, rect(u - 1.09, u + 1.09, d - 0.86, d + 0.86), 1.18, -1.4)
    for k in range(17):
        x = rng.uniform(-10.11, -8.62)
        z = rng.uniform(27.28, 30.12)
        r = rng.uniform(0.31, 0.58)
        rock(x, z, r, rng.uniform(0.76, 1.72), -0.61)
    _block(data, rect(-10.56, -8.21, 26.87, 30.31), 1.09, -1.4)
    # Small, low float in the clear water to the north of the pier.
    b.rod(point(-2.58, 56.32, -0.53), point(-2.58, 56.32, -0.306), 0.191, 0x334657, 0.185, 12)
    b.rod(point(-2.58, 56.32, -0.317), point(-2.58, 56.32, -0.273), 0.187, 0x65787C, 0.161, 12)


def _garden(m, data, drive, pond):
    rng = Random(20261217)

    def path(points, r):
        return LineString([plan(u, d) for u, d in points]).buffer(r, quad_segs=5)

    # Connect both ends of the northern bridge to existing paving. Leave
    # the gaps between the garden paths grassed, as in the view from the north.
    ways = unary_union(
        [
            rect(-10.91, 26.54, 16.97, 28.4),
            rect(-11.65, 27.73, 66.0, 71.55),
            path(
                [
                    (-27.3, 35.68),
                    (-19.0, 35.28),
                    (-16.63, 34.52),
                    (-15.34, 31.2),
                    (-15.63, 27.71),
                    (-12.0, 23.11),
                    (-9.6, 22.48),
                ],
                0.911,
            ),
            path(
                [(-15.81, 32.56), (-16.82, 39.7), (-16.01, 45.12), (-14.39, 47.05), (-11.89, 47.04)],
                0.91,
            ),
            path(
                [
                    (-14.39, 47.05),
                    (-15.0, 53.36),
                    (-18.0, 61.28),
                    (-15.24, 64.9),
                    (-12.04, 66.13),
                    (-10.6, 69.25),
                ],
                0.856,
            ),
            path([(30.1, 71.2), (30.1, 55.6), (26.3, 55.6)], 1.18),
        ]
    )
    patch = ways.difference(pond).difference(
        drive.intersection(rect(-31.0, 37.0, 13.0, 78.0)).buffer(0.03)
    )
    beds = unary_union(
        [
            rect(a, b, 21.7, 23.33)
            for a, b in ((-10.84, -8.66), (-4.57, 1.63), (3.64, 6.7), (10.83, 17.91), (19.14, 25.7))
        ]
    )
    pavers = m.at(*plan(*PAV), "paving")
    pavers.floor(patch.difference(beds), 0.041, 0xE4D5BE, 4.8)
    pavers.floor(patch.difference(beds).difference(patch.buffer(-0.126)), 0.045, 0xBCB097, 3.5)
    turf = m.at(*plan(*PAV), "grass")
    turf.floor(beds, 0.037, 0x82946C, 2.74)
    b = m.at(*plan(*PAV))
    for shape in rings(beds):
        l, t, r, q = shape.bounds
        for j in range(round(shape.area * 4.1)):
            u = rng.uniform(l, r)
            v = rng.uniform(t, q)
            if not shape.contains(Point(u, v)):
                continue
            m.place("shrub", u, 0.043, v, rng.random() * tau, 0.439, 0.32, 0.43, 0x7F925E)
    # Irregular rows of mature pollarded planes. A limewash sleeve follows
    # the trunk's original bends instead of a floating vertical cylinder.
    data["lotusTrees"] = []

    def tree(u, d, r):
        x, z = plan(u, d)
        # Appended after the existing tree and lamp IDs in navigation.py.
        data["lotusTrees"].append([round(x, 3), round(z, 3), round(r, 3), 3.65, 0.0])

    wash = m.prefab("planeGarden")
    wash.rod((0.0, -0.109, 0.0), (0.035, 0.446, 0.02), 0.531, 0xD8D3C6, 0.417, 11, False)
    wash.rod((0.032, 0.386, 0.02), (0.068, 1.235, -0.027), 0.412, 0xDEDBCC, 0.359, 11, False)
    # The seasonal leaf clusters sit on the plane model's seed-bearing twigs.
    sprigs = m.batches.get(("planeOufang", "solid", "", "", 0))
    if sprigs:
        buds = Random(1518)
        for i in range(len(sprigs.c) // 4):
            if bytes(sprigs.c[i * 4 : i * 4 + 3]) != b"\xa1\x5f\x29":
                continue
            x, y, z = sprigs.p[3 * i : 3 * i + 3]
            for j in range(3):
                yaw = buds.random() * tau
                dx, dz = cos(yaw), sin(yaw)
                span = buds.uniform(0.089, 0.18)
                wash.tri(
                    (x, y, z),
                    (x + dx * span + 0.051 * dz, y - 0.086, z + dz * span - 0.051 * dx),
                    (x + dx * span - 0.052 * dz, y - 0.053, z + dz * span + 0.052 * dx),
                    buds.choice((0x885533, 0xAF6438, 0xC3833D, 0xB78540)),
                )
    for j, (u, d, size) in enumerate(
        (
            (-9.45, 22.3, 1.05),
            (-3.25, 22.5, 1.08),
            (5.23, 22.53, 1.15),
            (11.27, 22.47, 1.22),
            (16.84, 22.61, 1.14),
            (21.48, 22.53, 1.16),
            (25.2, 22.63, 1.07),
            (-10.34, 69.38, 0.96),
            (-2.5, 69.72, 1.13),
            (2.81, 69.53, 1.13),
            (12.64, 69.36, 1.18),
            (18.6, 69.55, 1.05),
            (23.82, 69.5, 1.06),
            (-20.25, 36.99, 0.88),
            (-15.01, 58.13, 0.87),
            (29.71, 30.81, 0.89),
        )
    ):
        yaw = YAW + rng.uniform(-pi, pi)
        high = size * rng.uniform(1.0, 1.18)
        for key in ("planeOufang", "planeGarden"):
            m.place(key, *point(u, d, 0.012), yaw, size, high, size)
        tree(u, d, 0.367 * size)
    for u, d, s in (
        (28.16, 32.49, 0.83),
        (28.14, 36.88, 1.0),
        (28.43, 41.1, 1.17),
        (28.32, 46.13, 1.0),
        (28.25, 50.62, 0.96),
        (28.2, 60.02, 0.93),
        (-19.42, 42.0, 0.93),
        (-19.03, 50.37, 1.28),
        (-17.91, 56.81, 1.12),
        (-18.15, 29.56, 0.86),
        (-15.08, 22.57, 0.88),
    ):
        m.place("osmanthus", *point(u, d, 0.0), rng.random() * tau, s)
        tree(u, d, 0.152 * s)
    for u, a, z, sy in (
        (27.91, 31.0, 51.5, 1.7),
        (-13.39, 33.2, 44.11, 0.73),
        (-19.74, 39.51, 52.46, 1.28),
        (28.02, 59.19, 64.43, 0.69),
    ):
        for i in range(round(2.4 * (z - a))):
            m.place(
                "shrub",
                *point(u + rng.uniform(-0.36, 0.36), rng.uniform(a, z), 0.032),
                rng.random() * tau,
                0.81,
                sy * rng.uniform(0.67, 1.08),
                0.94,
                rng.choice((0x869353, 0xA0A367, 0x88A275)),
            )
    turf.floor(rect(-25.1, -23.87, 38.88, 55.32), 0.046, 0x789856, 2.84)
    for d in (40.88, 44.77, 49.02, 53.18):
        b.rod(point(-24.46, d, 0.04), point(-24.21, d, 0.16), 0.098, 0x4C4540, 0.088, 9)
        b.rod(point(-24.25, d, 0.15), point(-24.19, d, 0.18), 0.079, 0xC7B596, 0.078, 9)
    # Small black garden lantern in the north lawn and a bed of broad
    # banana leaves at the end of the screen.
    u, d = -20.43, 31.98
    b.cube(*point(u, d, 1.41), 0.131, 2.85, 0.132, 0x32363C, YAW)
    b.cube(*point(u, d, 3.376), 0.316, 1.131, 0.316, 0x353943, YAW)
    for i in range(4):
        x, z = cos(i * pi / 2), sin(i * pi / 2)
        for j in range(-2, 3):
            b.cube(
                *point(u + x * 0.162 + z * 0.047 * j, d + z * 0.162 - x * 0.047 * j, 3.39),
                0.017,
                1.019,
                0.025,
                0xB8B1A2,
                YAW + i * pi / 2,
            )
    _block(data, rect(u - 0.107, u + 0.107, d - 0.11, d + 0.11), 3.94, -0.02)
    for i in range(17):
        angle = tau * i / 17
        dx, dz = cos(angle), sin(angle)
        length = rng.uniform(1.26, 2.35)
        height = rng.uniform(1.62, 3.74)
        tone = rng.choice((0x435838, 0x6A784E, 0x4C6945))

        def blade(t, w=0):
            side = w * sin(t * pi) * 0.29
            return point(
                -24.21 - abs(dx) * length * t - dz * side,
                45.24 + dz * length * t + dx * side,
                height * (1.0 - (1.0 - t * 1.36) ** 2) - 0.05 * abs(w),
            )

        for j in range(6):
            a, c = j / 6, (j + 1) / 6
            b.rod(blade(a), blade(c), 0.022, 0x7C8750, 0.017, 5, False)
            if j:
                for side in (-1, 1):
                    b.quad(
                        blade(a),
                        blade(c),
                        blade(c, side),
                        blade(a, side),
                        tint(tone, 1.0 + 0.09 * side),
                    )


def bake(m, data, drive):
    (pond,) = (Polygon(p) for p in data["water"] if Polygon(p).contains(Point(-2000.5, 143.06)))
    if not 1510.0 < pond.area < 1550.0:
        raise ValueError("Recheck the Oufang Garden shoreline before rebuilding the boardwalk")
    _fences(m)
    _banks(m, data)
    _deck(m, data, BRIDGE, 1.21)
    _deck(m, data, PIER, 1.06, True)
    _pavilion(m, data)
    _garden_walls(m, data)
    _rockery(m, data)
    _garden(m, data, drive, pond)

    # Keep the extra footways out of waterside.layout's original landings
    # and the surface-road generator. They join the graph in navigation.bake.
    def walk(width, name, points):
        return [width, "", "footway", [list(plan(*v)) for v in points], name]

    # Keep navigation vertices clear of the step edge, including when
    # the road graph and deck caps round to opposite sides in float32.
    data["lotusPaths"] = [
        walk(
            1.97,
            "lotus-north",
            [(NORTH, 75.04), (NORTH, BRIDGE[0][1] - 0.28), (NORTH, BRIDGE[1][1] + 0.28), (NORTH, 13.2)],
        ),
        walk(1.72, "lotus-pier", [(30.1, 73.8), (30.1, 55.6), (PIER[0][0] - 0.28, 55.6), *PIER[1:]]),
    ]
    print("Oufang Garden: two timber paths on", round(pond.area, 1), "m2 of mapped water")
