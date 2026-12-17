"""Zhongyuan main athletics ground. Layout from the pin and aerials 02/45.

The southern part of the campus is +z. Local u points toward the dormitories,
v follows the parallel service streets. Keep the old multi-court site separately.
Dimensions, colours and the grandstand details are game-scale approximations.
"""

from math import sin, cos, pi
import central_stand
from shapely.geometry import Polygon, LineString
from shapely.ops import unary_union
from shapely import contains_xy, prepare
from campus import D, m, xz, pair, outline, po, sign, circle, block, rectangle

X, Z, YAW = -2514.71, 644.74, -0.133
HALF, RADIUS, LANE = 42.195, 36.5, 1.22


def xy(u, v):
    return xz(X, Z, YAW, u, v)


def pos(u, v, h):
    return pair(xy(u, v), h)


def oblong(u, v, width, depth):
    return rectangle(*xy(u, v), width, depth, YAW)


def bake():
    axis = LineString([xy(0, -HALF), xy(0, HALF)])
    track = axis.buffer(47, quad_segs=48)
    deck = oblong(central_stand.FRONT - central_stand.BACK / 2, 0.0, central_stand.BACK, 140.0)
    alley = oblong(51.0, 0.0, 6.8, 113.0)
    entry = oblong(60, 23.5, 20.6, 9.0)
    pace = oblong(-46.24, 0.0, 3.95, 127.6)
    paved = unary_union(
        [
            track.buffer(4),
            deck,
            alley,
            pace,
            entry,
            oblong(-52, 0, 8, 143.6),
            oblong(0, -94.0, 6.0, 13.0),
            oblong(0, 94.0, 6.0, 15.0),
        ]
    )
    clear = unary_union(
        [
            paved.buffer(1.72),
            oblong(-51.5, 0.0, 12, 147),
            oblong(51.0, 0.0, 13, 126),
            oblong(61.0, 23.0, 25.0, 12.0),
        ]
    )
    prepare(clear)

    # Remove only the vegetation in this survey footprint, after generating
    # the city. Changing the RNG stream would move trees elsewhere in old saves.
    def keep(x, z):
        return not contains_xy(clear, round(x, 2), round(z, 2))

    for group, items in m.instances.items():
        if group in ("plane0", "plane1", "osmanthus", "shrub", "lamp", "bench"):
            items[:] = [a for a in items if keep(a[0], a[2])]
    for kind in ("trees", "lamps"):
        D[kind][:] = [a for a in D[kind] if keep(*a[:2])]
    po("中苑主田径场", X, Z, "sport", -0.133)
    D["fields"].append(["track", outline(track)])
    pitch = oblong(0, 0, 68.0, 105.0)
    D["fields"].append(["soccer", outline(pitch)])
    D["westStand"] = outline(deck)
    solid, paint, rubber, steel, gold, glow = [
        m.at(X, Z, kind) for kind in ("solid", "paint", "rubber", "metal", "slabs", "glow")
    ]
    chalk = 0xF4F2DF
    zinc, dark = 0xB8C7C9, 0x25475A

    def box(u, v, h, w, d, height, colour, surface=solid):
        surface.cube(*pos(u, v, h), w, height, d, colour, YAW, True)

    def bar(a, b, r=0.04, colour=zinc, surface=solid, sides=6):
        surface.rod(pos(*a), pos(*b), r, colour, sides=sides, cap=False)

    def stripe(points, width=0.08, colour=chalk, h=0.119):
        paint.stroke([xy(*p) for p in points], h, width, colour)

    def arc(u, v, r, start=0.0, end=2 * pi, n=48):
        return [
            (u + r * cos(start + (end - start) * j / n), v + r * sin(start + (end - start) * j / n))
            for j in range(n + 1)
        ]

    def barrier(u, v, w, d, top, bottom=0.0):
        block(outline(oblong(u, v, w, d)), top, bottom)

    # Keep slightly separated Z layers for track, turf, field lines and timing marks.
    gold.floor(paved, 0.059, 0xD1CBBD, 6.9)
    rubber.floor(track, 0.079, 0xB75246, 6)
    rubber.floor(
        unary_union([oblong(-41.7, 0, 10.6, 122.0), oblong(-41.0, 0, 11.8, 100.0)]),
        0.083,
        0xB84D41,
        6.0,
    )
    for i in range(8):
        inner = RADIUS + i * LANE
        if i % 2 == 0:
            band = axis.buffer(inner + LANE, quad_segs=48).difference(axis.buffer(inner, quad_segs=48))
            rubber.floor(band, 0.089, 0xC45D4E, 7.0)
    for i in range(9):
        radius = RADIUS + LANE * i
        paint.stroke(list(axis.buffer(radius, quad_segs=48).exterior.coords), 0.108, 0.068, chalk)
        stripe([(-radius, -60.7), (-radius, HALF)], 0.062, chalk, 0.111)
        stripe([(-radius, HALF), (-radius, 60.7)], 0.062, chalk, 0.111)
    # Common finish and individually staggered eight-lane starts.
    stripe([(-46.3, HALF), (-36.5, HALF)], 0.142)
    stripe([(-46.3, -57.805), (-36.5, -57.805)], 0.114)
    digit_segments = ["abcedf", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgecd", "abc", "abcdefg"]
    parts = dict(
        a=(-1, -2, 1, -2),
        b=(1, -2, 1, 0),
        c=(1, 0, 1, 2),
        d=(-1, 2, 1, 2),
        e=(-1, 0, -1, 2),
        f=(-1, -2, -1, 0),
        g=(-1, 0, 1, 0),
    )
    for i in range(8):
        r = RADIUS + LANE * i
        t = 2 * pi * (LANE * i - (0.1 if i else 0.0)) / (r + (0.2 if i else 0.3))
        stripe([(-(r + k) * cos(t), HALF + (r + k) * sin(t)) for k in (0.0, LANE)], 0.126)
        for y in (-59.32, HALF - 1.45):
            for key in digit_segments[i + 1]:
                a, b, c, d = parts[key]
                stripe(
                    [(-r - 0.61 - a * 0.268, y - b * 0.356), (-r - 0.61 - c * 0.268, y - d * 0.356)],
                    0.098,
                )
        for v in (-33.0, -22.0, -11.0, 0.0, 11.0, 22.0, 33.0):
            stripe([(r + 0.08, v), (r + 0.31, v)], 0.144, 0xFFDF67)
        stripe([(-r - 0.86, -37.0), (-r - 0.61, -36.3), (-r - 0.36, -37.0)], 0.103, 0xFFDF67)
    # The infield has a red D on one end and two triangular turf islands on
    # the other, visible in the owner's two overhead views of this ground.
    for side in (-1, 1):
        patch = Polygon(
            [
                xy(side * u, v)
                for u, v in (
                    (1.0, 57.0),
                    (1.0, 74.0),
                    (4.0, 76.0),
                    (12.0, 74.0),
                    (21.0, 70.0),
                    (27.0, 63.0),
                )
            ]
        )
        rubber.floor(patch, 0.094, 0x3A7656, 6.0)
    for j in range(16):
        rubber.floor(
            oblong(0, -52.5 + (j + 0.5) * 105.0 / 16.0, 68.0, 105.0 / 16.0 + 0.001),
            0.096,
            0x347455 if j % 2 else 0x3F815D,
            11.0,
        )
    stripe([(-34.0, -52.5), (34.0, -52.5), (34.0, 52.5), (-34.0, 52.5), (-34.0, -52.5)], 0.115)
    stripe([(-34, 0), (34, 0)], 0.11)
    stripe(arc(0, 0, 9.15), 0.112)
    stripe(arc(0, 0, 0.145, n=14), 0.22)
    for side in (-1, 1):
        end = side * 52.5
        for du, dv in ((20.16, 16.5), (9.16, 5.5)):
            stripe([(-du, end), (-du, end - side * dv), (du, end - side * dv), (du, end)], 0.11)
        stripe(arc(0, side * 41.5, 0.15, n=14), 0.23)
        stripe([(u, side * v) for u, v in arc(0, 41.5, 9.15, pi + 0.65, 2 * pi - 0.65)], 0.11)
        for u in (-34, 34):
            bar((u, end, 0.09), (u, end, 1.64), 0.023, 0xF2EAD6)
            box(u - 0.23, end, 1.45, 0.48, 0.035, 0.31, 0xF7BA50)
            circle(*xy(u, end), 0.06, 1.65)
        # Goals, recessed support frame and knotted net.
        for u in (-3.66, 3.66):
            bar((u, end, 0.09), (u, end, 2.55), 0.064, chalk)
            bar((u, end, 2.55), (u, end + side * 0.89, 2.47), 0.049, zinc)
            bar((u, end + side * 0.89, 2.47), (u, end + side * 2.0, 0.11), 0.049, zinc)
            circle(*xy(u, end), 0.08, 2.55)
            for v in range(7):
                bar(
                    (u, end + side * 2.0 * v / 6, 0.12),
                    (u, end + side * 0.89 * v / 6, 2.47),
                    0.012,
                    0xC8D7C3,
                    sides=3,
                )
        for j in range(33):
            u = -3.66 + j * 7.32 / 32.0
            bar((u, end + side * 2.0, 0.12), (u, end + side * 0.89, 2.47), 0.012, 0xCBD7C6, sides=3)
            bar((u, end + side * 0.89, 2.47), (u, end, 2.55), 0.012, 0xCBD7C6, sides=3)
        for j in range(11):
            v = end + side * (2.0 - 1.11 * j / 10.0)
            h = 0.12 + 2.35 * j / 10.0
            bar((-3.66, v, h), (3.66, v, h), 0.012, 0xCBD7C6, sides=3)
        bar((-3.66, end, 2.55), (3.66, end, 2.55), 0.067, chalk)
        barrier(0, end + side * 1.48, 7.32, 0.27, 2.48)
        barrier(0, end, 7.4, 0.12, 2.59, 2.452)
    central_stand.Stand(xy, YAW).build()
    # Warm-up and long-jump strip on the east side.
    rubber.floor(oblong(51.6, -0.3, 5.3, 105.4), 0.085, 0x528E83, 6.1)
    for u in (50.89, 52.32):
        stripe([(u, -44.0), (u, 42.0)], 0.068)
    for s in (-1, 1):
        gold.floor(oblong(51.61, 47.2 * s, 3.56, 8.62), 0.094, 0xECCE8D, 2.8)
        stripe([(50.89, 41.2 * s), (52.32, 41.2 * s)], 0.27)
    # The two access gaps point to the paths in the drone images.
    for s in (-1, 1):
        for v in (-54.5, 54.5):
            u = 47.35 * s
            bar((u, v, 0.06), (u, v, 21.1), 0.19, 0x8198A4, steel, 9)
            circle(*xy(u, v), 0.204, 21.24)
            box(u, v, 20.8, 0.2, 4.6, 2.18, dark)
            for i in range(5):
                for j in range(2):
                    box(
                        u - 0.145 * s,
                        v - 1.77 + i * 0.885,
                        20.27 + j * 0.965,
                        0.085,
                        0.784,
                        0.795,
                        0xFFFAE5,
                        glow,
                    )
    for a, b in ((-61.0, 16.75), (30.5, 60.0)):
        n = round((b - a) / 3)
        for k in range(n + 1):
            v = a + (b - a) * k / n
            bar((55.2, v, 0.05), (55.2, v, 1.32), 0.052, dark)
        for h in (0.24, 0.79, 1.28):
            bar((55.2, a, h), (55.2, b, h), 0.045, dark)
        barrier(55.2, (a + b) * 0.5, 0.138, b - a, 1.32)
    for i in (-1, 1):
        x = 23.5 + 4.9 * i
        box(58.0, x, 1.83, 0.52, 0.53, 3.61, 0xBBCACC)
        barrier(58.0, x, 0.55, 0.55, 3.68)
    box(58.0, 23.5, 3.96, 0.61, 10.38, 1.0, 0x1B3F51)
    sign(
        "中苑主田径场",
        *pos(58.32, 23.5, 3.96),
        10.31,
        0.97,
        YAW - pi / 2,
        "campus",
        "ZHONGYUAN  /  ATHLETICS",
    )
    barrier(58.0, 23.5, 0.61, 10.38, 4.45, 3.46)
    # Path lights leave a clear passage between the two entry posts.
    for v in (-64.0, -30.0, 9.0, 38.0, 60.0):
        x, z = xy(58.0, v)
        m.place("lamp", x, 0.014, z, YAW + pi, 0.96)
        D["lamps"].append([round(x, 2), round(z, 2), round(YAW + pi, 3), 0.96])
    # Ensure the full footprint, goals and towers keep a road-free buffer.
    roads = [
        LineString(pts).buffer(w * 0.5)
        for w, _, k, pts, i in D["roads"]
        if k != "footway" and LineString(pts).distance(axis) < 140.0
    ]
    assert all(road.distance(track) > 0.3 and road.distance(deck) > 0.25 for road in roads)
    assert all(not track.intersects(Polygon(poly)) for name, h, poly, ident, k in D["buildings"])
    print("Zhongyuan athletics:", len(D["trees"]), "trees retained; 8 clear lanes")
