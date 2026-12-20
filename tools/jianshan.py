"""Jianshan Garden and the sculpture walk west of the main stadium.

The twelve unequal lights, broken gable, front court and parallel river
wing are taken from the university's public map, places 10085 and 10264.
The freestanding bronzes are original abstract pieces for this scene.
"""

from math import cos, sin, pi, tau, sqrt

from geometry import tint
from survey_frame import Frame, move_fixtures
from central_track import X, Z, YAW

GARDEN = "862959362"
POOL = "1114843838"
REPLACES = {GARDEN: 17.45, POOL: 14.28}
PAPER, INK, ALLOY, CAP = 0xE5E0D8, 0x303E4A, 0x505D68, 0x788893
PANE = (0x344B62, 0x416580, 0x2E4F6E, 0x4F6E84, 0x36596D)
STONE = 0xC1BAA6
BRONZE = 0x81553C


def cover(f, left, right, rear, front, low, high, *, tint_roof=0x354653):
    """Standing-seam zinc. Blue-grey folded edge, underside and barge flashing."""

    def y(x):
        return low + (high - low) * (x - left) / (right - left)

    for a, b in ((0.0, 0.15),):
        f.quad(
            (left, rear, low + b),
            (left, front, low + b),
            (right, front, high + b),
            (right, rear, high + b),
            tint_roof,
            "metal",
        )
        f.quad(
            (right, rear, high + a),
            (right, front, high + a),
            (left, front, low + a),
            (left, rear, low + a),
            INK,
        )
        for v in (rear, front):
            ll, rr = (left, right) if v == front else (right, left)
            f.quad(
                (ll, v, y(ll) - 0.21), (rr, v, y(rr) - 0.21), (rr, v, y(rr) + b), (ll, v, y(ll) + b), ALLOY
            )
            f.line((ll, v, y(ll) + b), (rr, v, y(rr) + b), 0.048, CAP)
    count = max(2, round((right - left) / 0.76))
    for n in range(count + 1):
        x = left + (right - left) * n / count
        f.line((x, rear, y(x) + 0.148), (x, front, y(x) + 0.148), 0.029, 0x536572, sides=4)


def gallery(f, left, right, back, front, levels, lights, *, dark=False, rear_lights=False):
    """A closed exhibition bay, including the sloping top of each narrow reveal."""
    wall = 0x344250 if dark else PAPER
    mid = (left + right) / 2
    depth = front - back
    f.barrier(mid, (front + back) / 2, right - left, depth, -0.15, min(h for _, h in levels), footprint=True)

    def top(x):
        for (a, h), (b, k) in zip(levels, levels[1:]):
            if x <= b + 0.001:
                return h + (k - h) * (x - a) / (b - a)
        return levels[-1][1]

    for index, ((a, h), (b, k)) in enumerate(zip(levels, levels[1:])):
        # A real pitched silhouette on both elevations. A narrow series of
        # contacts gives the free camera a stepped approximation to the roof.
        f.quad((a, front, -0.04), (b, front, -0.04), (b, front, k), (a, front, h), wall)
        f.quad((b, back, -0.04), (a, back, -0.04), (a, back, h), (b, back, k), tint(wall, 0.93))
        for i in range(5):
            lo = a + (b - a) * i / 5
            hi = lo + (b - a) / 5
            f.barrier(
                (lo + hi) / 2,
                (front + back) / 2,
                hi - lo,
                depth,
                min(q for _, q in levels) - 0.18,
                top((lo + hi) / 2) + 0.25,
            )
        l = a - (0.25 if a == left else 0)
        r = b + (0.25 if b == right else 0)
        cover(f, l, r, back - 0.34, front + 0.30, top(l), top(r))
    for x in (left, right):
        h = top(x)
        a, b = (back, front) if x == left else (front, back)
        f.quad((x, a, -0.10), (x, b, -0.10), (x, b, h), (x, a, h), tint(wall, 0.87))
        f.box(x, (front + back) / 2, 0.47, depth + 0.48, h - 0.26, h + 0.18, ALLOY, "metal")
        for v in (front + 0.02, back - 0.01):
            f.box(x, v, 0.35, 0.27, 0, h + 0.06, ALLOY, "metal")
        f.box(x, (front + back) / 2, 0.15, depth, -0.1, 0.52, 0x7C8284)
    for v in (front, back):
        f.box(mid, v, right - left, 0.25, 0.02, 0.54, 0x767F85)
    span = (right - left - 0.64) / lights
    width = min(span * 0.39, 1.35)
    if dark:
        width = span * 0.67
    for i in range(lights):
        x = left + 0.32 + span * (i + 0.5)
        a, b = x - width / 2, x + width / 2
        for v, side in [(front, 1)] + ([(back, -1)] if rear_lights else []):
            lo = 1.31 if not dark else 0.96
            ha = top(a) - 1.14
            hb = top(b) - 1.14
            for d, e, c in [(0.018, 0.154, 0x19242D), (0.045, 0.0, PANE[i % len(PANE)])]:
                q = (
                    (a - e, v + side * d, lo - e),
                    (b + e, v + side * d, lo - e),
                    (b + e, v + side * d, hb + e),
                    (a - e, v + side * d, ha + e),
                )
                f.quad(*(q if side > 0 else reversed(q)), c, "window" if d > 0.02 else "solid")
            for xx, h in ((a, ha), (b, hb)):
                f.box(xx, v + side * 0.064, 0.056, 0.096, lo, h, INK, "metal")
            f.box(x, v + side * 0.072, width + 0.24, 0.21, lo - 0.096, lo + 0.015, CAP)
            f.line((a, v + side * 0.078, ha), (b, v + side * 0.078, hb), 0.04, INK)
            for j in range(1, int((min(ha, hb) - lo) / 1.82) + 1):
                y = lo + j * 1.82
                if y < min(ha, hb) - 0.22:
                    f.box(x, v + side * 0.064, width, 0.055, y, y + 0.038, INK, "metal")
    return f


def link(f, left, right, back, front, height=7.65, *, open_walk=False):
    mid = (left + right) / 2
    width = right - left
    # A lit, covered passage is continuous with the waterside courtyard.
    f.slab(mid, (front + back) / 2, width, front - back, 0.084, 0xCCC7BE)
    f.box(mid, (front + back) / 2, width, front - back, height, height + 0.085, 0x7296A6, "metal")
    f.barrier(mid, (front + back) / 2, width, front - back, height - 0.16, height + 0.15)
    for i in range(5):
        f.box(
            left + i * width / 4,
            (back + front) / 2,
            0.113,
            front - back,
            height - 0.14,
            height + 0.16,
            INK,
            "metal",
        )
    for k in range(int((front - back) / 2) + 1):
        f.box(mid, front - k * 2, width, 0.125, height - 0.145, height + 0.14, ALLOY, "metal")
    for v in (front, back):
        for j in range(5):
            u = left + width * j / 4
            lo = 3.6 if j == 2 and open_walk else 0.035
            f.box(u, v, 0.13, 0.16, lo, height, INK, "metal")
            if lo < 1:
                f.barrier(u, v, 0.13, 0.16, -0.1, height)
            if j == 4:
                continue
            floor = 3.62 if j in (1, 2) and open_walk else 0.02
            d = width / 4
            f.quad((u, v, floor), (u + d, v, floor), (u + d, v, height), (u, v, height), 0x577C8C, "window")
            if floor < 1:
                f.barrier(u + d / 2, v, d, 0.13, -0.1, height)
        for y in (3.55, 4.63, 6.32):
            f.box(mid, v, width, 0.24, y, y + 0.101, ALLOY, "metal")
        f.barrier(mid, v, width, 0.18, 3.55, height)
    if open_walk:
        f.box(mid, front + 1.47, width + 0.7, 3.51, 3.7, 3.80, 0x6090A3, "metal", block=True)
        for k in range(7):
            u = left + width * k / 6
            f.line((u, front, 4.63), (u, front + 3.16, 3.77), 0.022, ALLOY)
            f.box(u, front + 1.39, 0.078, 3.58, 3.65, 3.81, INK)
        f.box(mid, front + 3.24, width + 0.8, 0.18, 3.63, 3.86, 0xAA7548, "metal")
        f.box(mid, front + 0.20, 5.9, 0.24, 4.02, 5.40, INK)
        f.sign("见山园", mid, front + 0.34, 4.71, 5.83, 1.36, sub="JIANSHAN GARDEN")
        f.pin("见山园", mid, front + 9.2)
        for x in (left + 0.24, right - 0.24):
            f.box(x, (back + front) / 2, 0.44, front - back - 1.3, 0.03, 1.39, 0xA0947C)
            f.barrier(x, (back + front) / 2, 0.46, front - back - 1.3, -0.1, 1.39)
            for v in range(round(back) + 2, round(front) - 1, 3):
                f.box(x, v, 0.58, 1.45, 2.05, 2.24, 0xFFE5A3, "glow")


def bronze(f, x, z, variant, scale, a):
    """Twisted and split ribbons on stone pads. Each curve has a closed section."""
    q = f.wing(x, z, a)
    w = 1.93 * scale
    q.box(0, 0, w + 0.19, w + 0.19, 0.02, 0.27, 0xA7A28E)
    q.box(0, 0, w, w, 0.26, 0.57, 0xD8D1C1)
    q.box(0, w * 0.5, 0.52, 0.05, 0.286, 0.488, 0x846643, "metal")
    q.barrier(0, 0, w + 0.19, w + 0.19, -0.1, 0.575)
    q.barrier(0, 0, w * 0.68, w * 0.66, 0.57, 0.57 + 2.18 * scale)

    def ribbon(t, band):
        if variant == 0:
            u = (t - 0.5) * 1.67
            return (
                0.48 * sin(1.20 * tau * t + band * pi),
                0.29 * cos(pi * t) + band * 0.18,
                2.65 * t,
                0.12 + 0.13 * sin(t * pi),
                u + band * 2.0,
            )
        if variant == 1:
            return (
                0.64 * cos(t * tau) + band * 0.15,
                0.25 * sin(t * tau + band * pi),
                1.095 + 1.07 * sin(t * tau),
                0.15 + 0.08 * cos(tau * t),
                tau * t,
            )
        if variant == 2:
            return (
                (t - 0.5) * 1.24,
                0.34 * sin(t * pi + band * pi),
                (t**0.79) * (1.89 + band * 0.73),
                0.37 - 0.26 * t,
                pi * t + band * pi / 3,
            )
        return (
            0.58 * sin(t * tau + band * 2.11),
            0.45 * cos(t * tau + band * 2.11),
            2.56 * t,
            0.09 + 0.09 * sin(pi * t),
            t * pi,
        )

    for band in range(2 + (variant == 3)):
        loops = []
        for k in range(24):
            t = k / 23
            u, v, y, r, a = ribbon(t, band)
            loop = [
                (
                    scale * (u + r * cos(j * tau / 6) * cos(a) - 0.095 * sin(j * tau / 6) * sin(a)),
                    scale * (v + r * cos(j * tau / 6) * sin(a) + 0.095 * sin(j * tau / 6) * cos(a)),
                    0.57 + scale * (y + 0.062 * cos(j * tau / 6)),
                )
                for j in range(6)
            ]
            loops.append(loop)
        patina = (0xE9E6DA, 0x476758, 0xDCDCCF, BRONZE)[variant]
        for k, (first, second) in enumerate(zip(loops, loops[1:])):
            for j in range(6):
                b = (j + 1) % 6
                q.quad(
                    first[j],
                    first[b],
                    second[b],
                    second[j],
                    tint(patina, 0.8 + 0.05 * ((j + k // 4) % 5)),
                    "metal",
                )
        for loop in (loops[0], list(reversed(loops[-1]))):
            for i in range(1, 5):
                q.batch("metal").tri(*(q.pos(*loop[k]) for k in (0, i, i + 1)), patina)


def forecourt(f):
    # Front faces east, towards both access gaps in the back of the bleachers.
    f.slab(1.0, 14.45, 86.5, 29.7, 0.073, 0x54965B, "rubber")
    # Three lawns between the gallery and the grandstand, separated by the
    # entrance axis and the narrower walk to the north.
    f.slab(4.75, 15.7, 2.23, 18.67, 0.088, 0xC1C2B7)
    for l, r in [(-31.20, 3.61), (5.90, 19.48), (24.84, 43.22)]:
        for v in (6.54, 24.86):
            f.box((l+r)/2, v, r-l, 0.18, 0.069, 0.116, 0xCFCFBE)
        for x in (l, r):
            f.box(x, 15.7, 0.19, 18.49, 0.069, 0.117, 0xCECFC3)
            for k in range(6):
                depth = 7.13 + k * 0.78
                inside = x + (0.52 if x == l else -0.52)
                f.pack.place("shrub", *f.pos(inside, depth, 0.086), k*0.73, 0.49, 0.36, 0.5)
    for x in [-33.25, 45.25]:
        f.path("garden-stand-" + str(x), [(x, 41.3), (x, 4.3), (x, -22)], 3.92)
    f.path("garden-gates", [(-33.25, 26.65), (45.25, 26.65)], 3.35)
    f.path("garden-front", [(-33.25, 4.55), (45.25, 4.55)], 3.72)
    f.path("garden-entry", [(22.15, 26.65), (22.15, -36.5)], 5.24, height=0.093, color=0x9F9F97)
    f.path("garden-hall", [(22.15, -36.5), (-33.25, -36.5), (-33.25, -17.5)], 3.2)
    f.path("garden-riverwalk", [(45.25, -22), (45.25, -68), (-33.25, -68), (-33.25, -22)], 3.1, height=0.081)
    f.slab(22.15, 1.65, 9.23, 10.6, 0.103)
    for i in range(6):
        f.box(22.15, 7 + 3.65 * i, 5.22, 0.044, 0.097, 0.105, 0xD7D9CE)
    for i, (x, v, s) in enumerate(
        [
            (-25, 10, 1.12),
            (-19, 19, 1.24),
            (-11, 10, 0.88),
            (-5, 21, 1.25),
            (0.0, 13, 0.92),
            (9, 10, 1.21),
            (16.5, 16, 0.93),
            (30, 11, 1.28),
            (38, 15, 0.99),
            (30.7, 22, 1.08),
        ]
    ):
        bronze(f, x, v, i % 4, s, i * 0.69)
        f.slab(x, v, 3.55, 3.55, 0.076, 0xBCB7A5)
    # Individual stone pavers branch off the main accessible path.
    for poly in [
        [(-29.0, 23.0), (-15, 15.0), (-7, 16.0), (4.0, 18.0), (13.0, 20.0), (19.0, 17.0)],
        [(28.0, 9.0), (35.0, 11.0), (34.0, 18.0), (40.0, 23.0)],
    ]:
        for a, b in zip(poly, poly[1:]):
            n = round(sqrt((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) / 1.0)
            for k in range(n):
                f.box(
                    a[0] + (b[0] - a[0]) * k / n,
                    a[1] + (b[1] - a[1]) * k / n,
                    0.77,
                    0.73,
                    0.075,
                    0.116,
                    0xD0C9B9,
                )
    f.box(-7.9, 23.92, 6.62, 0.49, 0, 1.38, 0x746F66, block=True)
    f.box(-7.9, 23.92, 6.72, 0.55, 1.35, 1.47, 0xACAB9D)
    f.sign("见山园雕塑群", -7.9, 24.17, 0.79, 6.24, 1.07, sub="SCULPTURE WALK")
    f.pin("见山园雕塑群", -7.9, 27.74, kind="spot")
    # Low planting leaves the gallery silhouette visible from the track.
    for a, b in [(-30, -21), (-16, 14), (28, 40)]:
        for k in range(a, b):
            f.pack.place("shrub", *f.pos(k, 1.25, 0.10), k * 0.35, 0.61, 0.52, 0.58)
    for x in [-28, -13, 2, 13, 33, 40]:
        f.box(x, 6.84, 0.155, 0.155, 0.05, 0.812, 0x343B40, "metal", block=True)
        f.box(x, 6.84, 0.16, 0.16, 0.65, 0.781, 0xF1D099, "glow")
    for x in [-28, 2, 37]:
        f.pack.place("bench", *f.pos(x, 24, 0.098), f.yaw, 0.97)
        f.barrier(x, 24, 1.96, 0.61, 0.03, 0.95)
    for x in [-30.4, 13.2, 34.8]:
        f.tree(x, 2.12, 0.08, x, 0.56, 0.49)


def garden(pack, data, slots):
    f = Frame(pack, data, X, Z, YAW).wing(-96, 6, -pi / 2)
    gallery(f, -18.5, 18.5, -30.0, 0.0, [(-18.5, 8.7), (9.0, 17.3), (18.5, 8.74)], 12)
    gallery(f, 25.8, 42.1, -26.0, 0.42, [(25.8, 10.55), (42.1, 7.43)], 5)
    link(f, 18.5, 25.8, -27.4, -1.42, open_walk=True)
    gallery(f, -31, -20.5, -28.69, 1.38, [(-31, 7.1), (-20.5, 7.95)], 4, dark=True)
    link(f, -20.5, -18.5, -28.5, -0.2, 7.3)
    gallery(f, -28.0, 37.0, -61.0, -40.0, [(-28, 6.72), (21, 14.14), (37, 7.61)], 19, rear_lights=True)
    link(f, -28.0, -23.0, -40.0, -28.68, 6.52)
    # South-facing narrow rhythm on the short gallery.
    south = f.wing(-31.0, -13.52, pi / 2)
    for j in range(12):
        south.pane(
            -13.72 + j * 2.48,
            0,
            1.61,
            0.86,
            6.41,
            PANE[(j // 2) % 5],
            split=False,
            bars=0,
            metal=INK,
            deep=True,
        )
    for i in range(3):
        f.wing(-28.0, -50.5, pi / 2).pane((i - 1) * 6.46, 0, 3.84, 1.15, 4.87, 0x497088)
    for x in [-18.88, -19.04, -19.32, -19.6, -19.9, -20.12, -20.35]:
        f.box(x, -0.04, 0.13, 0.41, 0.02, 7.54, INK, "metal")
    for x in (-31.07, -18.52, 18.54, 25.72, 42.17):
        f.line((x, 0.25, 0.1), (x, 0.25, 7.41), 0.09, 0x30383B)
    # Plan keeps the notch and courtyard visible on the handheld map.
    plan = f.polygon(
        [
            (-31, 1.38),
            (-20.5, 1.38),
            (-20.5, -0.2),
            (-18.5, -0.2),
            (-18.5, 0),
            (18.5, 0),
            (18.5, -1.42),
            (25.8, -1.42),
            (25.8, 0.42),
            (42.1, 0.42),
            (42.1, -26),
            (25.8, -26),
            (25.8, -27.4),
            (18.5, -27.4),
            (18.5, -30),
            (-18.5, -30),
            (-18.5, -28.5),
            (-23, -28.5),
            (-23, -40),
            (37, -40),
            (37, -61),
            (-28, -61),
            (-28, -28.69),
            (-31, -28.69),
        ]
    )
    forecourt(f)
    f.register(GARDEN, "见山园", 17.45, slots[GARDEN], plan=plan)
    return f


def bake(pack, data, slots, roads):
    from central_detail import clear_items
    from shapely.ops import unary_union

    c = Frame(pack, data, X, Z, YAW)
    clear = c.rect(-115, 4, 99, 88)
    clear_items(pack, clear)
    # Keep the open sight line from the back of the west stand.
    mask = unary_union(
        [clear.buffer(0.7), roads.buffer(0.72)] + [c.rect(-130, 95, 49, 91), c.rect(-67, 119, 88, 54)]
    )
    sites = [c.xy(x, z) for x in range(-162, -75, 4) for z in (-44, -50, -55, -60, 56, 60, 64, 68)]
    move_fixtures(pack, data, clear, mask, sites, "Jianshan")
    garden(pack, data, slots)
    south_campus(c, slots, roads)


def natatorium(c, slots):
    # The public plan shows the ocean laboratory as a separate, lower
    # building to the north. The old outline combined those two roofs.
    f = c.site(-126.3, 153.0)
    f.mass(0, 0, 42, 63.4, -0.11, 10.28, 0x294354)
    f.box(0, 0, 42.4, 63.8, 0.02, 1.13, 0xBEBAAC)

    def rise(x):
        return 14.05 - 3.67 * (x / 21.5) ** 2

    for k in range(28):
        l = -21.72 + 43.44 * k / 28
        r = l + 43.44 / 28
        h, g = rise(l), rise(r)
        f.quad((l, -32.45, h), (l, 32.45, h), (r, 32.45, g), (r, -32.45, g), 0xD4D9D9, "metal")
        f.line((l, -32.45, h + 0.014), (l, 32.45, h + 0.014), 0.026, 0x939EAD)
        f.barrier((l + r) / 2, 0, r - l, 64.8, 10.15, (g + h) * 0.5)
        for v in (32.05, -32.05):
            a, b = (l, r) if v > 0 else (r, l)
            f.quad((a, v, 9.98), (b, v, 9.98), (b, v, rise(b)), (a, v, rise(a)), 0xBBC6D1)
            f.line((a, v + 0.21, rise(a)), (b, v + 0.21, rise(b)), 0.108, 0xECEFEA)
    # 4 by 19 skylights grouped into a single long monitor.
    f.box(0, 0, 8.15, 46.25, 13.95, 14.16, 0xA1AEB7, "metal")
    for col in range(4):
        x = (col - 1.5) * 1.96
        for row in range(19):
            z = (row - 9) * 2.4
            f.box(
                x, z, 1.87, 2.28, 14.13, 14.27, [0x658CA3, 0x668FAE, 0x7597B2][(row + col // 2) % 3], "metal"
            )
    for side in [-1, 1]:
        # 30 opening side windows per curtain wall and smaller fixed panes.
        wing = f.wing(side * 21.0, 0, -side * pi / 2)
        for k in range(30):
            x = (k - 14.5) * 2.11
            for j in range(3):
                h = 1.24 + 2.9 * j
                col = [0x376A88, 0x457B93, 0x427093, 0x446C81][(k // 4 + j) % 4]
                wing.pane(x, 0, 2.07, h, h + 2.84, col, split=j == 2, bars=0, metal=0x93AAB4)
            wing.box(x - 1.05, 0.05, 0.09, 0.18, 1.04, 10.32, 0xD3D7D5, "metal")
        wing.box(0, 0, 64.88, 1.23, 10.0, 10.48, 0xD5DADD)
    for side in [-1, 1]:
        wing = f.wing(0, 31.7 * side, 0 if side > 0 else pi)
        for k in range(-9, 10):
            x = k * 2.19
            for j in range(2):
                if not j and side > 0 and abs(k) < 3:
                    continue
                wing.pane(x, 0.01, 2.1, 1.13 + 4.46 * j, 5.45 + 4.46 * j, 0x3C697D, split=True, bars=0)
            wing.box(x - 1.08, 0.1, 0.10, 0.22, 1.1, 10.18, 0xD1D9DB, "metal")
        wing.box(0, 0.14, 43.4, 0.66, 9.87, 10.27, 0xE4E2DD)
    f.door(0, 31.72, "水云方", width=8, sub="SWIMMING POOL")
    f.pin("游泳馆", 6.55, 36.9)
    f.slab(0, 37, 42.4, 10.6, 0.075)
    front = f.wing(21.1, 4.43, -pi / 2)
    front.door(0, 0, "游泳馆", width=6.75, sub="SHUIYUNFANG")
    front.path("swim-entry", [(0, 2.1), (0, 9), (27.92, 9), (27.92, 11.3)], 4.95)
    f.slab(26.62, -1.3, 11.32, 61, 0.072, 0xCCC6BA)
    for j in range(8):
        f.box(26.63, -24 + 2.79 * j, 4.75, 0.095, 0.074, 0.084, 0xEFE9DB, "paint")
    f.register(POOL, "游泳馆", 14.28, slots[POOL])
    q = c.site(-129.95, 100.33)
    q.mass(0, 0, 32.5, 15.02, -0.04, 9.64, 0xE3DFD3)
    q.box(0, 0, 32.93, 15.58, 9.47, 9.91, 0xC4BFB5)
    q.box(0, 0, 31.98, 14.69, 9.91, 9.95, 0xABADA8)
    q.box(-5.81, 1.20, 6.49, 5.53, 9.95, 11.98, 0xEBE6D7, block=True)
    q.box(-5.81, 1.20, 6.94, 5.96, 11.91, 12.14, 0x998E81)
    for side in [-1, 1]:
        front = q.wing(0, side * 7.52, 0 if side == 1 else pi)
        for i in range(-4, 5):
            if abs(i) > 1 or side < 0:
                for j in range(2):
                    front.pane(i * 3.62, 0.0, 2.6, 1.16 + j * 4.32, 3.65 + j * 4.32, 0x34536B)
            else:
                front.pane(i * 3.62, 0, 3.5, 4.17, 8.51, 0x335A73, deep=True, bars=2)
        end = q.wing(side * 16.25, 0, -side * pi / 2)
        for j in range(2):
            for i in range(3):
                end.pane((i - 1) * 4.11, 0.0, 2.61, 1.12 + j * 4.32, 3.62 + j * 4.32, 0x476776)
    q.door(0, 7.52, "海洋科学实验楼", width=7.23)
    q.path("ocean-laboratory", [(0, 10.89), (0, 15.03), (32.5, 15.03), (34, 28.8)], 3.03)
    q.register("school-10236", "海洋科学实验楼", 12.14)
    return f, q


def experiment_labs(c):
    # Two separate laboratories behind the south bend.
    pair = []
    for ordinal, code, name, z, width, depth, floors in [
        (0, "10080", "微波楼", 98.7, 30.6, 14.8, 2),
        (1, "10238", "电磁楼", 129.42, 32.74, 18.11, 3),
    ]:
        f = c.site(-38.8, z)
        pair.append(f)
        w, d = width / 2, depth / 2
        h = 3.74 * floors + 0.4
        f.mass(0, 0, width, depth, -0.1, h, 0xE2E0D8)
        f.box(0, 0, width + 0.41, depth + 0.42, 0.02, 0.62, 0x9C9E99)
        f.box(0, 0, width + 0.85, depth + 0.87, h - 0.21, h + 0.23, 0xC4C3BB)
        f.box(0, 0, width - 0.34, depth - 0.34, h + 0.24, h + 0.27, 0x98A2A1)
        for side in [-1, 1]:
            front = f.wing(0, d * side, 0 if side == 1 else pi)
            end = f.wing(w * side, 0, -pi * 0.5 * side)
            for i in range(floors):
                y = 0.98 + 3.74 * i
                front.box(0, -0.05, width + 0.19, 0.48, y + 2.45, y + 2.65, 0xBEBCAC)
                for j in range(-4, 5):
                    if abs(j) <= 1 and side == 1:
                        continue
                    x = j * width / 9
                    front.pane(x, 0.024, 2.34, y, y + 1.99, 0x314C63, deep=True)
                    if (j + i) % 4 == 0:
                        front.box(x + 0.50, 0.23, 1.02, 0.51, y - 0.57, y - 0.02, 0xB2B8B6)
                        for y0 in [0.12, 0.24, 0.36]:
                            front.box(x + 0.50, 0.5, 0.88, 0.07, y - 0.50 + y0, y - 0.465 + y0, 0x7B8587)
                for j in (-1, 0, 1):
                    if j or ordinal:
                        end.pane(j * 4.33, 0.061, 2.59, y, y + 2.06, 0x465C6A, deep=True)
            for j in [-1.0, 1.0]:
                front.line((j * (w - 0.19), 0.18, 0.09), (j * (w - 0.19), 0.18, h), 0.085, ALLOY)
        f.box(0, d + 0.4, 9.77, 0.91, 0.04, h + 0.33, 0xD0CBC0, block=True)
        f.door(0, d + 0.93, name, width=4.24)
        for i in range(1, floors):
            f.pane(0, d + 0.88, 6.55, 3.74 * i + 1.44, 3.74 * i + 3.15, 0x3C5E75, bars=5)
        if ordinal == 0:
            # Gable runs north-south on the smaller laboratory.
            for s in [-1.0, 1.0]:
                a, b = (0, w + 0.44) if s == 1 else (-w - 0.44, 0)
                l, r = (h + 3.07, h + 0.28) if s == 1 else (h + 0.28, h + 3.07)
                cover(f, a, b, -d - 0.56, d + 0.56, l, r, tint_roof=0xA05448)
            for s in (-1, 1):
                f.batch().tri(
                    f.pos(-w * s, s * d, h), f.pos(w * s, s * d, h), f.pos(0, s * d, h + 3.06), PAPER
                )
            f.barrier(0, 0, width * 0.68, depth, h, h + 2.34)
        else:
            f.box(4.9, -1.0, 7.9, 5.1, h + 0.2, h + 3.07, PAPER, block=True)
            for i in [-10, -7, -4]:
                f.box(i, -2, 2.16, 2.34, h + 0.25, h + 1.51, 0x7E919B)
                f.line((i, -2, h + 1.32), (i, -2, h + 1.58), 0.84, INK, sides=12)
            f.line((8.0, 4.0, h), (8.0, 4.0, h + 6.11), 0.042, 0x89959D)
        f.register("school-" + code, name, h + 3.24)
        f.path("lab-" + code, [(0, d + 3.96), (-19.7, d + 3.96), (-23.7, d - 2)], 3.1)
    return pair


def dorms(c):
    # Two seven-storey bars follow Longshan North Road, joined only on the
    # upper levels. The gap at grade is a playable pedestrian connection.
    f = c.site(-11.2, 172.31, -0.389)
    blocks = []
    for s, code, name in [(-1, "10333", "沁园42栋"), (1, "10334", "沁园43栋")]:
        q = f.site(43.26 * s, 0.0)
        blocks.append(q)
        q.mass(0, 0, 75.1, 18.7, -0.07, 23.51, 0xD8D6CF)
        q.box(0, 0, 75.54, 19.08, 0.02, 1.39, 0x953D30)
        q.box(0, 0, 75.72, 19.22, 23.34, 23.85, 0xEBECE6)
        q.box(0, 0, 74.61, 18.03, 23.81, 23.912, 0xC8C8BD)
        q.box(-26 * s, -0.9, 9.9, 7.45, 23.84, 26.62, 0xF3F2E7, block=True)
        q.box(-26 * s, -0.9, 10.39, 7.88, 26.52, 26.97, 0xC0BCB3)
        q.box(33.49 * s, 0, 8.66, 19.22, 0.09, 23.52, 0xA33E32)
        for level in range(7):
            h = level * 3.27
            end = q.wing(37.82 * s, 0.0, -s * pi / 2)
            for j in (0,):
                end.pane(j, 0.01, 1.22, h + 1.15, h + 2.48, 0x2B4F6F, split=False, bars=0, metal=INK)
        for side in [-1, 1]:
            front = q.wing(0, 9.35 * side, 0 if side > 0 else pi)
            outer = side * s
            for level in range(7):
                y = 0.37 + level * 3.27
                for k in (0, 1):
                    front.pane(
                        outer * (31.62 + k * 3.41),
                        0.294,
                        2.14,
                        y + 0.77,
                        y + 2.28,
                        0x335675,
                        split=False,
                        metal=INK,
                        deep=True,
                    )
                front.box(-outer * 4.12, 0.36, 66.62, 1.29, y - 0.31, y - 0.05, 0xEAEBE7)
                for j in range(17):
                    x = (j * 3.87 - 35.26) * outer
                    if not level and abs(x) < 5.8:
                        continue
                    front.pane(
                        x, 0.016, 3.14, y + 0.43, y + 2.62, PANE[(j // 3 + level) % 5], bars=2, metal=0xBBC2C0
                    )
                    front.box(x, 0.941, 3.72, 0.12, y + 0.01, y + 0.71, 0xDDDFDD)
                    front.box(x, 0.946, 3.74, 0.11, y + 1.09, y + 1.17, 0x36485C, "metal")
                    for n in range(5):
                        front.box(
                            x - 1.50 + n * 0.75, 0.947, 0.044, 0.072, y + 0.71, y + 1.09, 0x596372, "metal"
                        )
                if level == 3:
                    front.box(outer * 13.11, 0.82, 3.21, 0.44, y + 0.86, y + 2.07, INK)
                    front.sign(name, outer * 13.11, 1.057, y + 1.47, 3.05, 1.01)
            for j in range(18):
                x = (j * 3.87 - 37.195) * outer
                front.box(x, 0.5, 0.221, 1.015, 0, 23.35, 0xD3D2C9, block=True)
            front.box(-outer * 4.12, 0.39, 66.7, 1.27, 23.12, 23.47, 0xECEBE6)
        q.door(0, 10.38, name, width=6.42)
        q.box(0, -10.31, 8.28, 2.32, 0.06, 3.6, 0x324957, block=True)
        q.box(0, -11.34, 9.23, 3.31, 3.63, 3.93, 0x83949C, "metal", block=True)
        q.pin(name, 0, 12.46)
        q.register("school-" + code, name, 26.97)
    for z in [-1.0, 4.05]:
        f.box(0, z, 11.5, 2.86, 10.21, 10.66, 0xA04A39, block=True)
        for side in (-1, 1):
            f.box(0, z + 1.32 * side, 11.5, 0.19, 10.58, 11.75, 0xB25540)
            f.box(0, z + 1.32 * side, 11.5, 0.20, 11.72, 11.87, 0xD9CCB6)
    f.path("south-gates", [(-86, 12.46), (84, 12.46), (86, -14.8), (-86, -14.8), (-86, 12.46)], 3.21)
    f.path("qinyuan-arcade", [(0, 12.46), (0, -21.3), (-19.5, -23.5)], 4.12, height=0.09)
    f.path("qinyuan-stands", [(42.7, -14.8), (42.7, -22.35)], 3.22)
    return [f, *blocks]


def south_campus(c, slots, roads):
    from shapely.ops import unary_union
    from shapely.geometry import Polygon

    swimming, ocean = natatorium(c, slots)
    wings = [swimming, ocean, *experiment_labs(c), *dorms(c)]
    buildings = unary_union([Polygon(p) for q in wings for p, hi, lo in q.physical if lo < 3.8])
    walks = unary_union([p for q in wings for p in q.paths])
    reserve = unary_union([buildings.buffer(1.56), walks.buffer(0.91), c.rect(-99, 157, 14.8, 65)])
    mask = unary_union(
        [
            reserve.buffer(1.2),
            roads.buffer(1.1),
            c.rect(-2, 0, 114, 179),
            c.rect(-134, 89, 45, 9),
            c.rect(-150, 151, 4, 88),
        ]
    )
    candidates = [c.xy(x, z) for x in range(-161, -67, 4) for z in range(59, 199, 4)]
    candidates += [c.xy(x, z) for x in range(-94, 72, 4) for z in range(98, 161, 4) if z < 139 - 0.416 * x]
    move_fixtures(c.pack, c.data, reserve, mask, candidates, "Pool, labs and residences")
