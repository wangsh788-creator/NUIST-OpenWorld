"""The court bank immediately west of the west track.

The downloaded way labels on the two southern lots are interchanged.
The five green rectangles and the two different rotations of the blue
courts are visible on the university plan and in local aerials 21/22/46.
"""

from math import ceil, pi, radians
from random import Random

from shapely import STRtree, contains_xy, prepare
from shapely.geometry import Point, Polygon
from shapely.ops import unary_union

from survey_frame import Frame, contour, move_fixtures

LOTS = {"1245982405": "volleyball", "1245982406": "tennis"}
FLOOR = 0.114
METAL = 0x245657


def _ink(g, points):
    g.batch("paint").stroke([g.xy(x, z) for x, z in points], FLOOR + 0.007, 0.077, 0xF6F5E7)


def _net(g, span, high, low, color, sag):
    # Catenary approximation for the white top tape and open wire mesh.
    def strand(x, h):
        return x, 0, h - sag * (1 - (x / span) ** 2)

    cols = ceil(span * 12)
    for j in range(cols + 1):
        x = -span + 2 * span * j / cols
        p = [strand(x - 0.006, low), strand(x + 0.006, low), strand(x + 0.006, high), strand(x - 0.006, high)]
        g.quad(*p, color, "paint")
        g.quad(*reversed(p), color, "paint")
    for i in range(12):
        x = -span + span * i / 6
        u = x + span / 6
        for j in range(7):
            y = low + (high - low) * j / 6
            thick = 0.055 if j == 6 else 0.012
            p = [strand(x, y), strand(u, y), strand(u, y + thick), strand(x, y + thick)]
            g.quad(*p, 0xFFFFFF if j == 6 else color, "paint")
            g.quad(*reversed(p), 0xFFFFFF if j == 6 else color, "paint")
    for side in (-1, 1):
        u = side * span
        g.line((u, 0, 0.1), (u, 0, high + 0.12), 0.058, METAL)
        g.box(u, 0, 0.15, 0.145, high + 0.08, high + 0.128, 0xFFEDCC)
        g.barrier(u, 0, 0.155, 0.15, 0, high + 0.12)
    g.barrier(0, 0, 2 * span, 0.054, low - sag, high + 0.055)


def _court(g, sport):
    tennis = sport == "tennis"
    a, b = (5.485, 11.885) if tennis else (4.5, 9.0)
    color = 0x786E86 if tennis else 0x2C8269
    g.slab(0, 0, a * 2, b * 2, FLOOR, color, "rubber")
    g.data["fields"].append([sport, contour(g.rect(0, 0, a * 2, b * 2))])
    _ink(g, [(-a, -b), (a, -b), (a, b), (-a, b), (-a, -b)])
    if tennis:
        for side in (-1, 1):
            x = side * 4.115
            _ink(g, [(x, -b), (x, b)])
            _ink(g, [(-4.115, side * 6.4), (4.115, side * 6.4)])
            _ink(g, [(0, b * side), (0, (b - 0.16) * side)])
        _ink(g, [(0, -6.4), (0, 6.4)])
        _net(g, 6.399, FLOOR + 1.07, FLOOR + 0.20, 0x293D48, 0.156)
    else:
        for v in (-3.0, 0.0, 3.0):
            _ink(g, [(-a, v), (a, v)])
        _net(g, 5.26, FLOOR + 2.43, FLOOR + 1.46, 0x354C4F, 0.034)


def _rail(g, length):
    # Divide into replaceable panels and leave gate openings at each aisle.
    h = 3.65
    n = ceil(length / 3.4)
    for i in range(n + 1):
        u = i * length / n
        g.box(u, 0, 0.094, 0.094, 0.08, h + 0.04, METAL, "metal")
    for y in (0.16, 1.84, h):
        g.box(length / 2, 0, length, 0.059, y - 0.032, y + 0.032, METAL, "metal")
    for direction in (-1, 1):
        for j in range(-11, ceil(length / 0.386)):
            start = j * 0.386
            l, r = max(start, 0), min(start + h - 0.16, length)
            if r <= l:
                continue

            def wire(x, k):
                return (x, 0, (0.16 + x - start if direction == 1 else h - (x - start)) + k)

            p = [wire(l, -0.008), wire(r, -0.008), wire(r, 0.008), wire(l, 0.008)]
            g.quad(*p, 0x39817B, "paint")
            g.quad(*reversed(p), 0x39817B, "paint")
    g.barrier(length / 2, 0, length, 0.108, 0.065, h)


def _courts(g):
    data = g.data
    data["fields"][:] = [
        row for row in data["fields"] if row[0] not in LOTS.values() or Polygon(row[1]).area < 1000
    ]
    g.slab(0, 0, 74.0, 83.0, 0.095, 0x7CB5CC, "rubber")
    g.slab(-0.33, -61.1, 75.0, 31.0, 0.095, 0x37668F, "rubber")
    for i in range(5):
        _court(g.wing(14.75 * (i - 2) - 0.33, -61.1), "volleyball")
    for x in (-18.5, 18.5):
        for z in (-30.15, -7.45):
            _court(g.wing(x, z, pi / 2), "tennis")
    for i in range(4):
        _court(g.wing(18.5 * (i - 1.5), 23.68), "tennis")
    for side in (-1, 1):
        for z, l in [(-41.4, 43.9), (6.0, 35.4)]:
            _rail(g.wing(side * 36.9, z, pi / 2), l)
        for z in (-41.4, 41.4):
            _rail(g.wing(-36.9 if side < 0 else 1.77, z), 35.13)
        for z in (-37.0, -17.0, 1.0, 19.0, 37.0):
            x = side * 36.45
            g.line((x, z, 0.1), (x, z, 7.32), 0.091, 0x296063)
            g.barrier(x, z, 0.2, 0.2, 0, 7.32)
            g.box(x - side * 0.2, z, 0.7, 1.16, 7.29, 7.47, 0x2D6663, "metal")
            g.box(x - side * 0.25, z, 0.56, 0.94, 7.235, 7.29, 0xDCE6DD)
    for label, u, v in [("西苑排球场", 30.0, -48.7), ("西苑网球场", 33.4, 4.35)]:
        g.pin(label, u, v, pi / 2, "sport")


def _shops(g):
    # Two bands of small units facing a common pedestrian lane.
    name = "西苑文创街区"
    for side in (-1, 1):
        row = g.wing(0, side * 7.52, pi if side > 0 else 0)
        for j in range(3):
            x = (j - 1) * 6.66
            eave = (4.73, 3.62, 4.19)[j]
            end = side > 0 and j == 2
            color = (0xD8C8AA, 0xDDE3DA, 0x9BB3C4)[j]
            row.mass(x, 0, 6.61, 6.2, -0.12, eave, color)
            row.box(x, 0, 6.65, 6.42, eave, eave + 0.18, 0x36485B)
            row.box(x, 3.16, 6.35, 0.23, 0.05, 0.39, 0x5F6364)
            row.pane(x - 0.82, 3.13, 4.05, 0.46, 2.75, 0x416680, metal=0x243450, bars=2)
            row.pane(x + 2.13, 3.12, 1.51, 0.17, 2.75, 0x28506D, metal=0x243450)
            row.box(x, 3.64, 6.4, 1.25, 2.94, 3.1, 0x285275 if j != 1 else 0xD98748, block=True)
            row.box(x, 4.235, 6.4, 0.086, 2.82, 3.1, 0x264058)
            for t in range(-3, 4):
                row.box(x + t * 0.92, 4.3, 0.54, 0.06, 2.84, 3.02, 0xF3DEB6)
            if j == 0:
                row.box(x, 3.14, 5.89, 0.13, 3.36, 4.61, 0x2A4260)
                row.sign(name, x, 3.22, 3.985, 5.77, 1.19)
            if j == 1 or end:
                row.box(x - 0.69, 0, 2.13, 2.64, eave + 0.18, eave + 0.73, 0xA7B0AB)
                for dz in range(-2, 3):
                    row.box(x - 0.69, dz * 0.46, 1.99, 0.18, eave + 0.73, eave + 0.78, 0x657A7C)
    g.slab(0, 0, 27.0, 27.0, 0.075, 0xC8C3B3)
    for side in (-1, 1):
        g.slab(0, side * 2.01, 27.0, 0.27, 0.092, 0x7C817B)
    board = g.wing(10.13, -7.51, -pi / 2)
    board.pane(0, 0, 4.41, 0.53, 2.68, 0x40526C, bars=4)
    board.box(0, 0.15, 5.67, 0.23, 2.94, 4.065, 0x1D4355)
    board.sign(name, 0, 0.28, 3.51, 5.54, 1.09)
    g.pin(name, 12.32, 0.0, -pi / 2)
    g.register("school-west-market", name, 4.96)


def _pavilion(g):
    # Roofed room beside the tennis fence. Neither published plan names it.
    g.mass(0, 0, 9.6, 29.5, -0.12, 4.68, 0xE2E0CD)
    g.box(0, 0, 10.91, 30.6, 4.68, 5.01, 0x737974, block=True)
    for i in range(-3, 4):
        g.box(0, i * 4.21, 10.8, 0.083, 5.01, 5.07, 0x9C9F96)
        f = g.wing(4.8, i * 4.21, -pi / 2)
        f.pane(0, 0.014, 3.23, 0.19 if i == 0 else 1.18, 3.36, 0x436674, bars=2, deep=True)
        f.box(1.94, 0.18, 0.22, 0.4, 0.035, 4.68, 0xC9C8B8, block=True)
    g.slab(5.86, 0, 2.83, 30.72, 0.076, 0xC4C8BE)
    g.register("school-west-annex", "", 5.07)


def bake(pack, data, roads):
    g = Frame(pack, data, -2983.38, 670.99, -radians(28.85))
    _courts(g)
    data["siteSolids"].extend(g.physical)
    _shops(g.site(54, -59))
    _pavilion(g.site(-48, 19))
    # Paths meet the service road and the existing footbridge to the stadium.
    for key, pts, width in [
        ("shops", [(41.0, -59.0), (66.32, -59.0), (81.0, -59.0)], 3.39),
        ("court", [(32.0, 4.33), (41.0, 4.33), (70.0, 4.34)], 3.27),
        ("west-edge", [(41.0, -72.0), (41.0, -59.0), (41.0, -43.68), (41.0, 4.33), (41.0, 46.0)], 2.56),
        ("west-net", [(30.0, -48.7), (41.0, -48.7)], 2.53),
        ("tennis", [(41.0, 4.33), (0.0, 4.33), (-41.0, 4.33), (-41.0, 19.0)], 2.47),
        ("west-lights", [(0.0, -43.68), (41.0, -43.68)], 2.33),
        ("stands", [(0.0, 4.33), (0.0, 46.0), (5.0, 72.0), (5.0, 89.0)], 2.66),
        ("bank", [(-54.0, 46.0), (0.0, 46.0), (41.0, 46.0), (56.0, 51.0), (62.0, 51.0)], 3.14),
    ]:
        # Keep the court-coloured walk visible inside the perimeter net.
        g.path("access-west-" + key, pts, width, height=0.084 if key != "bank" else 0.086)
    edge = unary_union(
        [g.rect(0.0, -16.7, 79.0, 124.0), g.rect(-48, 19, 16, 35), g.rect(54, -59, 30.1, 28.0), *g.paths]
    )
    limit = g.rect(0, -32, 174, 232)
    clear = edge.buffer(0.48)
    mask = unary_union(
        [
            clear.buffer(1.65),
            roads.intersection(limit).buffer(1.31),
            g.rect(0, -110, 111, 73),
            *(Polygon(p).buffer(2.91) for _, _, p, *_ in data["buildings"] if Polygon(p).intersects(limit)),
            *(Point(x, z).buffer(3.7) for n, x, z, *_ in data["pois"] if limit.contains(Point(x, z))),
        ]
    )
    verges = [g.xy(x, z) for x in range(-60, 58, 3) for z in range(-127, 74, 3)]
    move_fixtures(pack, data, clear, mask, verges, "West sports block")
    _plant(g, mask)


def _plant(g, mask):
    rnd = Random(15128)
    prepare(mask)
    existing = STRtree([Point(*r[:2]) for typ in ("trees", "lamps", "surveyTrees") for r in g.data[typ]])
    used = []
    for u in (-60, -56, 46, 51, 57):
        for v in range(-126, 76, 5):
            a, b = u + rnd.uniform(-1, 1), v + rnd.uniform(-1, 1)
            pt = Point(*g.xy(a, b))
            if contains_xy(mask, pt.x, pt.y) or len(existing.query(pt, predicate="dwithin", distance=2.97)):
                continue
            if any(pt.distance(p) < 3.67 for p in used):
                continue
            used.append(pt)
            size = rnd.uniform(0.67, 1.22)
            g.tree(a, b, 0.045, rnd.random() * pi, size, size, rnd.choice((0xDCE6AD, 0xA3BF91, 0xDFCA84)))
    # Pink ornamental grass beside the southern tennis fence, either side of the walk.
    for x0, x1 in [(-32, -4), (4, 34)]:
        for _ in range(92):
            u, v = rnd.uniform(x0, x1), rnd.uniform(50, 57)
            x, z = g.xy(u, v)
            if not contains_xy(mask, x, z):
                g.pack.place(
                    "shrub",
                    x,
                    0.06,
                    z,
                    rnd.uniform(0, 6),
                    0.87,
                    0.56,
                    0.86,
                    rnd.choice((0xE7899D, 0xEC97B5, 0xD1978A)),
                )
