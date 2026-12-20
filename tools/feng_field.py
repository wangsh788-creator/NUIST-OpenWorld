"""Fengyun Sports Ground, separate from the main 400 m track.

Site geometry follows aerials and the local map. The solid raised exterior
and the canteen steps follow the campus walkthrough. Rail sections, court
finishes, signs, sports fittings and individual stairs are game-scale details.
"""

from math import pi, cos, sin, asin, atan2, hypot, ceil
from shapely import prepare, contains_xy
from shapely.geometry import Polygon, LineString
from shapely.ops import unary_union
from campus import D, m, pair, outline, po, sign, circle, block, rectangle
from feng_layout import (
    Frame,
    SITE,
    COURTS,
    REPLACED,
    DECK,
    GRADE,
    STAIR_X,
    STAIR_W,
    SOUTH,
    BOTTOM,
    TREADS,
    TREAD,
    EDGES,
    GOAL_Y,
    GOAL_H,
    RING,
    POST,
)

WHITE, PALE, GOLD = 0xFFFCF0, 0xE3ECE9, 0xFFCF65
IRON, STEEL, DARK, MINT = 0x246764, 0xAABDC1, 0x193E49, 0x339081
BRICK, CARMINE, TEAL, BLUE = 0xC75A44, 0xAF4537, 0x397E80, 0x386F8F
SEGMENTS = ("abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgecd", "abc", "abcdefg", "abcdfg")
LINES = dict(
    a=(-1, 2, 1, 2),
    b=(1, 2, 1, 0),
    c=(1, 0, 1, -2),
    d=(-1, -2, 1, -2),
    e=(-1, 0, -1, -2),
    f=(-1, 0, -1, 2),
    g=(-1, 0, 1, 0),
)


def arc(x, v, r, a=0.0, b=2 * pi, n=48):
    return [(x + r * cos(a + (b - a) * i / n), v + r * sin(a + (b - a) * i / n)) for i in range(n + 1)]


class Builder:
    """Horizontal coordinates in the chosen frame. All heights are absolute."""

    def __init__(self, frame, deck=DECK):
        self.deck = deck
        self.xy, self.yaw = frame.xy, frame.yaw
        self.solid, self.metal, self.paint, self.rubber, self.glow = (
            m.at(frame.x, frame.z, k) for k in ("solid", "metal", "paint", "rubber", "glow")
        )

    def point(self, x, v, h):
        return pair(self.xy(x, v), h)

    def rect(self, x, v, w, d):
        return rectangle(*self.xy(x, v), w, d, self.yaw)

    def cube(self, x, v, h, w, d, height, colour, mesh=None):
        (mesh or self.solid).cube(*self.point(x, v, h), w, height, d, colour, self.yaw, True)

    def bar(self, a, b, r=0.04, colour=STEEL, mesh=None, n=6):
        (mesh or self.metal).rod(self.point(*a), self.point(*b), r, colour, sides=n, cap=False)

    def line(self, p, width=0.075, col=WHITE, h=None):
        if h is None:
            h = self.deck + 0.009
        self.paint.stroke([self.xy(*k) for k in p], h, width, col)

    def surface(self, x, v, w, d, col, h=None):
        if h is None:
            h = self.deck - 0.004
        self.rubber.floor(self.rect(x, v, w, d), h, col, 6.8)

    def field(self, kind, x, v, w, d):
        D["fields"].append([kind, outline(self.rect(x, v, w, d))])

    def solid_box(self, x, v, w, d, height, base=DECK):
        block(outline(self.rect(x, v, w, d)), base + height, base)

    def board(self, x, v, h, w, d, text, subtitle="", style="campus", back=False):
        self.cube(x, v, h, w + 0.128, 0.127, d + 0.116, DARK)
        for side in (-1, 1) if back else (-1,):
            X, Z = self.xy(x, v + side * 0.067)
            sign(text, X, h, Z, w, d, self.yaw + (pi if side == 1 else 0), style, subtitle)

    def digits(self, number, x, v, scale, col=WHITE):
        for segment in SEGMENTS[number]:
            a, b, c, d = LINES[segment]
            self.line(
                [(x + a * scale, v + b * scale), (x + c * scale, v + d * scale)],
                0.34 * scale,
                col,
                self.deck + 0.012,
            )


def keep_clear(footprint):
    # The old OSM polygon stays in the tree generator's mask, then only remove
    # objects in the new perimeter. This keeps the RNG stream stable off site.
    prepare(footprint)

    def keep(x, z):
        return not contains_xy(footprint, round(x, 2), round(z, 2))

    for group, items in m.instances.items():
        if group in ("plane0", "plane1", "osmanthus", "shrub", "lamp", "bench", "bin"):
            items[:] = [a for a in items if keep(a[0], a[2])]
    for kind in ("trees", "lamps"):
        D[kind][:] = [a for a in D[kind] if keep(*a[:2])]


def step(poly, h):
    # Millimetre coordinates and overlapping trailing edges avoid phantom
    # gaps between the oriented stair polygons after runtime float packing.
    pts = [[round(x, 3), round(z, 3)] for x, z in list(poly.exterior.coords)[:-1]]
    D.setdefault("steps", []).append([pts, round(h, 4)])


def stairs(b):
    x = STAIR_X
    width, rise = STAIR_W, (DECK - GRADE) / TREADS
    edge = BOTTOM
    rail = []
    for i in range(TREADS):
        # Two flights of nine risers and one wide resting tread. The top
        # tread also receives a little extra run to clear the solid foundation.
        run = TREAD + (0.78 if i == 8 else 0.34 if i == 17 else 0.0)
        h = GRADE + rise * (i + 1)
        centre = edge + run / 2
        step(b.rect(x, centre + 0.005, width, run + 0.012), h)
        b.cube(x, centre, (h - 0.02) / 2, width, run, h + 0.02, 0xC5C5BE if i % 2 else 0xCCCAC2)
        b.cube(
            x,
            edge + 0.033,
            h + 0.002,
            width - 0.16,
            0.046,
            0.006,
            0xF6CA60 if i in (0, 8, 9, 17) else 0x84959A,
        )
        if i in (0, 4, 8, 9, 13, 17):
            rail.append((edge + 0.07, h))
        if i in (8, 17):
            rail.append((edge + run - 0.07, h))
        for side in (-1, 1):
            u = x + side * (width * 0.5 + 0.083)
            b.cube(u, centre, h * 0.5 + 0.072, 0.213, run, h + 0.15, 0x909D9D)
        edge += run
    assert abs(edge - SOUTH) < 0.00001
    for side in (-1, 1):
        u = x + side * width * 0.5
        for v, h in rail:
            b.bar((u, v, h + 0.07), (u, v, h + 1.035), 0.041, DARK)
        for (v, h), (v1, k) in zip(rail, rail[1:]):
            for dh, r in ((0.52, 0.024), (1.04, 0.048)):
                b.bar((u, v, h + dh), (u, v1, k + dh), r, STEEL)
        # Stepped rail barriers follow the eye height along the climb.
        for i, (start, stop) in enumerate(
            (
                (BOTTOM, BOTTOM + 1.53),
                (BOTTOM + 1.53, BOTTOM + 3.84),
                (BOTTOM + 3.84, BOTTOM + 5.37),
                (BOTTOM + 5.37, SOUTH),
            )
        ):
            b.solid_box(
                u,
                (start + stop) * 0.5,
                0.29,
                stop - start + 0.02,
                GRADE + rise * (5, 9, 14, 18)[i] + 1.08,
                0.0,
            )
    # A small forecourt joins the road shoulder without changing drive width.
    m.at(*b.xy(x, BOTTOM), "slabs").floor(
        b.rect(x, BOTTOM - 1.58, width + 2.2, 3.22), 0.051, 0xD0CFC1, 4.5
    )
    for dx in (-5.8, 5.8):
        b.line([(x + dx, BOTTOM - 2.97), (x + dx, BOTTOM - 0.04)], 0.21, 0x839799, 0.059)


def fenced_side(a, b):
    ax, az = SITE.xy(*a)
    bx, bz = SITE.xy(*b)
    length = hypot(bx - ax, bz - az)
    angle = atan2(bz - az, bx - ax)
    run = Builder(Frame(ax, az, -angle * 180 / pi))
    # Perimeter beams and capped panels above a continuous unbroken wall.
    run.solid_box(length * 0.5, 0.0, length + 0.084, 0.29, DECK + 3.42, 0.0)
    for h, depth, thick, col in (
        (0.255, 0.195, 0.45, 0x829292),
        (DECK - 0.155, 0.24, 0.18, 0x899A9C),
        (DECK + 0.041, 0.30, 0.203, 0xCAC9BF),
    ):
        run.cube(length * 0.5, 0.0, h, length, depth, thick, col)
    panels = ceil(length / 3.15)
    for j in range(panels + 1):
        u = length * j / panels
        if j % 2 == 0 and j < panels:
            run.cube(u, 0.0, 1.60, 0.158, 0.166, 2.94, 0x98A5A5)
        run.cube(u, 0.0, DECK + 1.745, 0.097, 0.097, 3.3, IRON, run.metal)
        run.cube(u, 0.0, DECK + 0.237, 0.13, 0.13, 0.224, DARK)
    for height, r in ((0.23, 0.031), (1.68, 0.026), (3.35, 0.042)):
        run.bar((0, 0, DECK + height), (length, 0, DECK + height), r, IRON)
    # Diamond wire uses cut ribbons in one batch rather than thousands of
    # cylinders. The mesh stays open from either side of the touchline.
    mesh = run.paint
    low, high = DECK + 0.23, DECK + 3.35
    delta = high - low
    for sign_x in (-1, 1):
        for i in range(-10, ceil(length / 0.332) + 1):
            start = i * 0.332
            u, v = max(0.0, start), min(length, start + delta)
            if v - u < 0.018:
                continue

            def wire(x, offset):
                y = low + x - start if sign_x == 1 else high - x + start
                return run.point(x, 0.0, y + offset)

            p = [wire(u, -0.007), wire(v, -0.007), wire(v, 0.007), wire(u, 0.007)]
            mesh.quad(*p, 0x477671)
            mesh.quad(*reversed(p), 0x477671)


def terrace(b):
    site = Polygon([b.xy(*p) for p in EDGES])
    stair = b.rect(STAIR_X, BOTTOM + 2.22, STAIR_W + 2.3, 11.53)
    keep_clear(unary_union([site.buffer(1.66), stair.buffer(1.42)]))
    step(site, DECK)
    block(outline(site), DECK - 0.02, 0.0)
    # Three metres of concrete at Qinyuan, no passage below the deck.
    m.at(*SITE.xy(0, 0), "cement").walls(site, -0.14, DECK - 0.024, 0xB7BCB9, 4.7)
    m.at(*SITE.xy(0, 0), "slabs").floor(site, DECK - 0.025, 0xBABDB4, 5.4)
    for a, c in zip(EDGES, EDGES[1:] + EDGES[:1]):
        if a[1] == SOUTH and c[1] == SOUTH:
            fenced_side(a, (STAIR_X + STAIR_W / 2, SOUTH))
            fenced_side((STAIR_X - STAIR_W / 2, SOUTH), c)
        else:
            fenced_side(a, c)
    stairs(b)
    for side in (-1, 1):
        x = STAIR_X + side * 10.2
        b.board(x, SOUTH - 0.159, 1.66, 6.32, 1.21, "风云赛场", "FENGYUN SPORTS GROUND")
        b.cube(x, SOUTH - 0.196, 2.375, 6.52, 0.168, 0.074, DARK)
        b.cube(x, SOUTH - 0.231, 2.325, 6.19, 0.099, 0.03, 0xFFE7B0, b.glow)
    x, z = b.xy(STAIR_X, -110.0)
    po("风云赛场", x, z, "sport", SITE.yaw)
    x, z = COURTS[2].xy(0.0, -6.0)
    po("风云赛场篮球场", x, z, "sport", COURTS[2].yaw)


def hoop(b, side, number):
    """Same rim, target and pad datum as the indoor court. Compact post
    behind the baseline leaves space for the opposite stand on the east arm.
    """
    blue, cobalt, face, orange = 0x1E5C72, 0x287A90, 0xBCD9DE, 0xF05626

    def box(x, y, h, w, d, height, col, mesh=None):
        b.cube(x, side * y, b.deck + h, w, d, height, col, mesh)

    def bar(a, c, r, col, mesh=None, n=6):
        b.bar((a[0], side * a[1], b.deck + a[2]), (c[0], side * c[1], b.deck + c[2]), r, col, mesh, n)

    def obstacle(w, y1, y2, h0, h1):
        if b.deck != DECK:
            return  # Ground-level contacts are appended after the old save slots.
        b.solid_box(0.0, side * (y1 + y2) / 2, 2 * w, y2 - y1, h1 - h0, DECK + h0)

    # Anchored foot, steel mast, wraparound pads and protective cuffs.
    box(0, POST, 0.08, 0.74, 0.54, 0.16, 0x85989A)
    box(0, POST, 1.87, 0.252, 0.255, 3.42, blue, b.metal)
    box(0, POST, 1.15, 0.472, 0.39, 1.98, cobalt)
    box(0, POST, 2.14, 0.466, 0.382, 0.062, blue)
    for x in (-0.207, 0.207):
        box(x, POST - 0.198, 1.15, 0.035, 0.012, 1.83, 0x63AEB7)
        for y in (POST - 0.218, POST + 0.218):
            box(x * 1.42, y, 0.175, 0.052, 0.052, 0.03, STEEL, b.metal)
    for h in (0.37, 1.93):
        box(0, POST, h, 0.48, 0.403, 0.052, blue)
    # Short cantilever, diagonal truss and board lugs.
    box(0, 13.76, 3.362, 0.217, 1.74, 0.258, blue, b.metal)
    for x in (-0.094, 0.094):
        bar((x, POST, 2.33), (x, 13.27, 3.28), 0.048, blue)
        for h in (3.01, 3.81):
            bar((x, 13.67, 3.39), (x * 6.8, 12.922, h), 0.028, cobalt)
    # Match the board and rim boxes used in CourtPlay::frame.
    box(0, 12.867, 3.413, 1.80, 0.076, 1.05, face)
    for s in (-1, 1):
        box(0.875 * s, 12.867, 3.413, 0.05, 0.083, 1.052, WHITE)
        box(0.731 * s, 12.918, 3.413, 0.052, 0.036, 0.98, blue, b.metal)
        box(0.273 * s, 12.823, 3.253, 0.044, 0.014, 0.45, WHITE)
        box(0, 12.867, 3.413 + 0.504 * s, 1.804, 0.087, 0.046, WHITE)
        box(0, 12.823, 3.253 + 0.203 * s, 0.59, 0.014, 0.044, WHITE)
    box(0, 12.869, 2.894, 1.808, 0.099, 0.065, blue)
    box(0, 12.758, 3.031, 0.173, 0.29, 0.062, orange, b.metal)
    # Double-sided court number, visible from the entrance and the playing area.
    box(0, 12.88, 3.97, 0.125, 0.104, 0.085, blue, b.metal)
    box(0, 12.88, 4.235, 0.68, 0.18, 0.474, DARK)
    for face_y in (12.784, 12.976):
        flip = 1 if (face_y - 12.88) * side < 0 else -1
        for dx, num in ((-0.141, number // 10), (0.141, number % 10)):
            for seg in SEGMENTS[num]:
                x, y, x1, y1 = LINES[seg]
                box(
                    flip * (dx + 0.041 * (x + x1)),
                    face_y,
                    4.235 + 0.041 * (y + y1),
                    0.027 + 0.082 * abs(x - x1),
                    0.012,
                    0.027 + 0.082 * abs(y - y1),
                    GOLD,
                )
    obstacle(0.37, 14.36, 14.90, 0.0, 0.16)
    obstacle(0.236, 14.435, 14.825, 0.16, 3.58)
    obstacle(0.37, 12.89, 14.63, 3.218, 3.535)
    obstacle(0.9, 12.829, 12.905, 2.888, 3.938)
    obstacle(0.34, 12.79, 12.97, 3.998, 4.472)

    # Ring centreline is exactly 232.5 mm from the scoring axis. The white
    # braided net tapers then hangs vertically below the last row of knots.
    def knot(t, r, drop):
        return r * cos(t), GOAL_Y + r * sin(t), GOAL_H - DECK - drop

    for j in range(36):
        bar(
            knot(j * pi / 18, RING, 0.0), knot((j + 1) * pi / 18, RING, 0.0), 0.0115, orange, b.metal, 6
        )
    for i in range(12):
        a = i * pi / 6
        for turn in (-1, 1):
            top = knot(a, RING, 0.012)
            mid = knot(a + turn * pi / 12, 0.186, 0.176)
            bot = knot(a + turn * pi / 6, 0.145, 0.344)
            bar(top, mid, 0.0058, WHITE, b.solid, 4)
            bar(mid, bot, 0.0058, WHITE, b.solid, 4)
        bar(knot(a, 0.145, 0.344), knot(a, 0.143, 0.426), 0.0058, WHITE, b.solid, 4)
        bar(knot(a, 0.143, 0.426), knot(a + pi / 6, 0.143, 0.426), 0.0058, WHITE, b.solid, 4)


def basketball(index, frame, deck=DECK, *, west=False):
    b = Builder(frame, deck)
    b.field("basketball", 0.0, 0.0, 15.0, 28.0)
    b.surface(0.0, 0.0, 16.95, 29.62, 0xC25B48 if west else BLUE, deck - 0.015)
    b.surface(0.0, 0.0, 15.0, 28.0, 0x376C93 if west else BRICK)
    b.line([(-7.5, -14.0), (7.5, -14.0), (7.5, 14.0), (-7.5, 14.0), (-7.5, -14.0)])
    b.line([(-7.5, 0.0), (7.5, 0.0)])
    b.rubber.floor(Polygon([b.xy(*p) for p in arc(0.0, 0.0, 1.8)]), deck + 0.001, 0x3677A0 if west else CARMINE, 7.0)
    b.line(arc(0.0, 0.0, 1.8))
    # The painted break and corner are identical to the three-point test.
    start = asin(6.6 / 6.75)
    for side in (-1, 1):
        s = float(side)
        b.surface(0.0, 11.1 * s, 4.9, 5.8, BRICK if west else TEAL, deck + 0.001)
        b.line([(-2.45, 14.0 * s), (-2.45, 8.2 * s), (2.45, 8.2 * s), (2.45, 14.0 * s)])
        b.line(
            [(x, (GOAL_Y - y) * s) for x, y in arc(0.0, 0.0, 6.75, pi / 2 - start, pi / 2 + start, 52)],
            0.052,
        )
        b.line([(x, (GOAL_Y - y) * s) for x, y in arc(0.0, 0.0, 1.25, 0.0, pi, 24)], 0.061)
        b.line([(x, (8.2 - y) * s) for x, y in arc(0.0, 0.0, 1.8, 0.0, pi, 24)])
        for j in range(8):
            b.line(
                [(x, (8.2 + y) * s) for x, y in arc(0.0, 0.0, 1.8, j * pi / 8, (j + 0.54) * pi / 8, 3)],
                0.055,
            )
        for sign_x in (-1, 1):
            x = 6.6 * sign_x
            b.line([(x, 14.0 * s), (x, (GOAL_Y - 6.75 * cos(start)) * s)], 0.052)
            b.line([(1.25 * sign_x, 12.425 * s), (1.25 * sign_x, 12.80 * s)], 0.061)
            b.line([(7.5 * sign_x, 5.67 * s), (7.32 * sign_x, 5.67 * s)])
            for y in (12.25, 11.4, 10.55, 9.70, 8.85):
                b.line([(2.45 * sign_x, s * y), (2.62 * sign_x, s * y)], 0.055)
        hoop(b, side, index + 1)
    # A painted position number at both sidelines helps identify the two
    # perpendicular rows from above without a per-frame widget.
    for x in (-7.974, 7.974):
        if index >= 9:
            b.digits((index + 1) // 10, x - 0.209, 0.0, 0.142)
            b.digits((index + 1) % 10, x + 0.209, 0.0, 0.142)
        else:
            b.digits(index + 1, x, 0.0, 0.204)


def sprint_lanes(b):
    x, v = -38.95, -10.06
    b.field("athletics", x, v, 11.35, 105.58)
    b.surface(x, v, 11.35, 105.58, CARMINE, DECK - 0.016)
    for k in range(9):
        u = x + (k - 4) * 1.22
        b.line([(u, -62.83), (u, 42.7)], 0.06)
        if k == 8:
            break
        b.surface(u + 0.61, v, 1.22, 105.58, 0xC95644 if k % 2 else 0xBD4D40)
        for h in (-61.58, 41.4):
            b.digits(8 - k, u + 0.61, h, 0.259)
        for h in (-45.0, -35.0, -25.0, -15.0, -5.0, 5.0, 15.0, 25.0):
            b.line([(u + 0.06, h), (u + 0.26, h)], 0.105, GOLD)
        b.line([(u + 0.38, -52.6), (u + 0.61, -51.94), (u + 0.84, -52.6)], 0.08, GOLD)
    for h in (-60.0, 40.0):
        b.line([(x - 4.88, h), (x + 4.88, h)], 0.121)
        for k in range(16):
            for j in (0, 1):
                if (j + k) % 2:
                    b.paint.floor(
                        b.rect(x - 4.88 + 0.305 + k * 0.61, h + 0.148 * (j + 1), 0.61, 0.144),
                        DECK + 0.008,
                        WHITE,
                    )


def football():
    b = Builder(Frame(*SITE.xy(-0.45, 0.33), 8.67))
    x, v = 27.42, 36.85
    b.field("soccer", 0.0, 0.0, 2 * x, 2 * v)
    b.surface(0.0, 0.0, 2 * x + 4.72, 2 * v + 3.7, 0x418865, DECK - 0.016)
    for j in range(14):
        b.surface(0.0, v * (-1.0 + (2 * j + 1) / 14.0), 2 * x, v / 7.0, 0x519453 if j % 2 else 0x639E58)
    b.line([(-x, -v), (x, -v), (x, v), (-x, v), (-x, -v)], 0.116)
    b.line([(-x, 0.0), (x, 0.0)], 0.116)
    b.line(arc(0.0, 0.0, 9.15, n=72), 0.116)
    b.paint.floor(Polygon([b.xy(*p) for p in arc(0.0, 0.0, 0.18, n=14)]), DECK + 0.012, WHITE)
    for s in (-1, 1):
        for w, d in ((9.16, 5.5), (20.16, 16.5)):
            b.line([(-w, s * v), (-w, s * (v - d)), (w, s * (v - d)), (w, s * v)], 0.112)
        sweep = asin(5.5 / 9.15)
        b.line([(u, s * (v - 11.0 - k)) for u, k in arc(0.0, 0.0, 9.15, sweep, pi - sweep, 28)], 0.112)
        b.paint.floor(
            Polygon([b.xy(*p) for p in arc(0.0, s * (v - 11.0), 0.16, n=14)]), DECK + 0.01, WHITE
        )
        for dx in (-1, 1):
            b.line([(dx * (x - u), s * (v - k)) for u, k in arc(0.0, 0.0, 1.0, 0.0, pi / 2, 12)], 0.109)
            b.bar((dx * x, s * v, DECK), (dx * x, s * v, DECK + 1.47), 0.024, WHITE)
            b.paint.quad(
                b.point(dx * x, s * v, DECK + 1.45),
                b.point(dx * (x - 0.44), s * v, DECK + 1.41),
                b.point(dx * (x - 0.44), s * v, DECK + 1.11),
                b.point(dx * x, s * v, DECK + 1.15),
                GOLD,
            )
            circle(*b.xy(dx * x, s * v), 0.033, DECK + 1.46, DECK)

        def net(u, depth, h):
            return (u, s * (v + depth), DECK + h)

        for u in (-3.66, 3.66):
            b.bar(net(u, 0.0, 0.0), net(u, 0.0, 2.44), 0.061, WHITE, b.solid, 8)
            b.bar(net(u, 0.0, 2.44), net(u, 0.56, 2.44), 0.047, PALE, b.solid)
            b.bar(net(u, 0.56, 2.44), net(u, 1.56, 0.04), 0.037, PALE, b.solid)
            b.bar(net(u, 0.0, 0.04), net(u, 1.56, 0.04), 0.037, PALE, b.solid)
            b.solid_box(u, s * (v + 0.78), 0.115, 1.67, 2.49)
            for j in range(1, 10):
                h = j * 2.44 / 10
                b.bar(net(u, 0.0, h), net(u, 1.56 - h / 2.44, h), 0.007, PALE, b.paint, 4)
        b.bar(net(-3.66, 0.0, 2.44), net(3.66, 0.0, 2.44), 0.061, WHITE, b.solid, 8)
        b.bar(net(-3.66, 1.56, 0.04), net(3.66, 1.56, 0.04), 0.036, PALE, b.solid)
        b.solid_box(0.0, s * (v + 1.28), 7.32, 0.09, 2.44)
        b.solid_box(0.0, s * v, 7.32, 0.126, 0.124, DECK + 2.378)
        for j in range(1, 31):
            u = -3.66 + j * 7.32 / 31
            b.bar(net(u, 1.56, 0.04), net(u, 0.56, 2.44), 0.007, PALE, b.paint, 4)
            b.bar(net(u, 0.56, 2.44), net(u, 0.0, 2.44), 0.007, PALE, b.paint, 4)
        for j in range(1, 11):
            h = j * 2.44 / 10
            b.bar(
                net(-3.66, 1.56 - h / 2.44, h), net(3.66, 1.56 - h / 2.44, h), 0.007, PALE, b.paint, 4
            )


def volleyball(b, x, v, sand=False):
    w, h = (4.0, 8.0) if sand else (4.5, 9.0)
    colour = 0x224F79 if sand else WHITE
    b.field("beachvolleyball" if sand else "volleyball", x, v, 2 * w, 2 * h)
    b.surface(x, v, 2 * w + 3.46, 2 * h + 2.8, 0xB19A79 if sand else TEAL, DECK - 0.015)
    b.surface(
        x,
        v,
        2 * w + (2.72 if sand else 0.0),
        2 * h + (2.06 if sand else 0.0),
        0xE4CFA0 if sand else 0xDB895A,
    )
    b.line(
        [(x - w, v - h), (x + w, v - h), (x + w, v + h), (x - w, v + h), (x - w, v - h)], 0.071, colour
    )
    if not sand:
        for dy in (-3.0, 0.0, 3.0):
            b.line([(x - w, v + dy), (x + w, v + dy)], 0.061)
    for s in (-1, 1):
        u = x + s * (w + 0.72)
        b.bar((u, v, DECK), (u, v, DECK + 2.56), 0.049, STEEL)
        b.bar((u, v, DECK), (u, v, DECK + 1.84), 0.093, BLUE, b.solid, 8)
        circle(*b.xy(u, v), 0.096, DECK + 2.56, DECK)
        for i in range(5):
            h = DECK + 2.38 + i * 0.158
            b.bar(
                (x + s * w, v, h),
                (x + s * w, v, h + 0.158),
                0.013,
                WHITE if i % 2 else BRICK,
                b.solid,
                4,
            )
    for j in range(8):
        y = DECK + 1.43 + j / 7
        edge = j in (0, 7)
        b.bar(
            (x - w - 0.72, v, y),
            (x + w + 0.72, v, y),
            0.026 if edge else 0.006,
            WHITE if edge else DARK,
            b.solid if edge else b.paint,
            4,
        )
    for j in range(49):
        u = x - w - 0.21 + j * (w + 0.21) / 24
        b.bar((u, v, DECK + 1.43), (u, v, DECK + 2.43), 0.007, DARK, b.paint, 4)
    b.solid_box(x, v, 2 * w + 1.42, 0.052, 1.06, DECK + 1.4)


def east_side(b):
    # A low, wheel-friendly apron. Keep the full 2.5 m perimeter walk clear.
    x, north = 41.6, 17.0
    centre = LineString([b.xy(x, north - 12.6), b.xy(x, north + 12.6)])
    b.rubber.floor(centre.buffer(9.3, quad_segs=24), DECK - 0.011, 0x448788, 7.0)
    b.rubber.floor(centre.buffer(5.5, quad_segs=24), DECK - 0.004, 0x599497, 7.0)
    for rad in (5.56, 7.31, 9.05):
        b.paint.stroke(
            list(centre.buffer(rad, quad_segs=24).exterior.coords), DECK + 0.009, 0.075, PALE
        )
    for s in (-1, 1):
        b.line([(x + s * 5.56, north), (x + s * 9.05, north)], 0.131)
        for j in range(5):
            y = north - 10.0 + j * 5.0
            b.line(
                [
                    (x + s * 6.0, y - 0.55 * s),
                    (x + s * 6.45, y + 0.47 * s),
                    (x + s * 6.9, y - 0.55 * s),
                ],
                0.101,
                GOLD,
            )
    # Low parallel bars, overhead ladders and paired pull-up bars.
    b.surface(37.0, -36.0, 15.0, 54.0, 0x47918A, DECK - 0.006)
    for i in range(4):
        v = -15.0 - i * 12.6
        b.line([(30.5, v - 5.0), (43.3, v - 5.0)], 0.071, PALE)
        for dx in (-0.32, 0.32):
            x = 33.0 + dx
            for k in (-1, 1):
                b.bar((x, v + 1.37 * k, DECK), (x, v + 1.37 * k, DECK + 1.19), 0.05, BLUE)
            b.bar((x, v - 1.46, DECK + 1.19), (x, v + 1.46, DECK + 1.19), 0.033, GOLD)
            b.solid_box(x, v, 0.115, 2.89, 1.23)
        for k in (-1, 1):
            for x in (38.0, 39.16):
                b.bar((x, v + 1.52 * k, DECK), (x, v + 1.52 * k, DECK + 2.34), 0.064, BLUE)
                circle(*b.xy(x, v + 1.52 * k), 0.066, DECK + 2.34, DECK)
            b.bar((38.0, v + 1.52 * k, DECK + 2.27), (39.16, v + 1.52 * k, DECK + 2.27), 0.033, GOLD)
        for x in (38.0, 39.16):
            b.bar((x, v - 1.55, DECK + 2.285), (x, v + 1.55, DECK + 2.285), 0.043, BLUE)
        if i % 2 == 0:
            for k in range(1, 8):
                b.bar(
                    (38.0, v - 1.52 + k * 0.38, DECK + 2.27),
                    (39.16, v - 1.52 + k * 0.38, DECK + 2.27),
                    0.027,
                    GOLD,
                )


def fittings(b):
    for u, v, dx, dv in (
        (-46.31, -91.0, 1.0, 0.24),
        (-46.83, -31.0, 1.0, 0.0),
        (-45.82, 35.0, 1.0, -0.22),
        (-18.0, 45.0, 0.0, -1.0),
        (24.0, 44.0, -0.12, -1.0),
        (55.0, 22.0, -1.0, -0.24),
        (65.21, -18.0, -1.0, 0.0),
        (65.28, -54.0, -1.0, 0.0),
        (65.18, -91.0, -1.0, 0.2),
        (-24.6, -67.0, 0.0, -1.0),
        (11.18, -66.73, 0.0, -1.0),
        (46.95, -66.53, 0.0, -1.0),
    ):
        x, z = b.xy(u, v)
        tx, tz = b.xy(u + dx, v + dv)
        mast = Builder(Frame(x, z, atan2(tx - x, tz - z) * 180 / pi))
        mast.cube(0.0, 0.0, DECK + 0.23, 0.5, 0.5, 0.46, 0x919E9D)
        mast.metal.rod(
            mast.point(0.0, 0.0, DECK + 0.39),
            mast.point(0.0, 0.0, DECK + 10.75),
            0.129,
            STEEL,
            0.074,
            8,
        )
        mast.cube(0.0, 0.0, DECK + 10.48, 2.31, 0.134, 0.116, DARK)
        for j in (-1, 0, 1):
            x1 = 0.764 * j
            mast.cube(x1, 0.0, DECK + 10.5, 0.68, 0.253, 0.56, DARK)
            mast.cube(x1, -0.143, DECK + 10.5, 0.582, 0.046, 0.451, 0xFFF3D7, mast.glow)
            mast.cube(x1, -0.11, DECK + 10.821, 0.722, 0.431, 0.056, STEEL)
        circle(x, z, 0.23, DECK + 10.86, DECK)
    # A slim sports-ground nameplate laid flush along the Qinyuan wall.
    p, q = EDGES[3:5]
    x, z = b.xy(p[0] + (q[0] - p[0]) * 0.41, p[1] + (q[1] - p[1]) * 0.41)
    a = atan2(q[0] - p[0], p[1] - q[1])
    edge = Builder(Frame(x, z, -(b.yaw - pi / 2 - a) * 180 / pi))
    edge.board(0.0, -0.155, 1.68, 6.3, 1.17, "风云赛场", "FENGYUN SPORTS GROUND")
    for x, v, w, h, text, en in (
        (0.0, 44.9, 9.66, 1.88, "风云赛场", "FENGYUN SPORTS GROUND"),
        (-20.0, -63.62, 5.15, 1.08, "直跑道  ←   排球场", "SPRINT   /   VOLLEYBALL"),
        (7.1, -63.62, 5.15, 1.08, "足球场  ↑   轮滑场  →", "FOOTBALL   /   SKATING"),
    ):
        for side in (-1, 1):
            u = x + side * (w * 0.5 - 0.34)
            b.bar((u, v, DECK), (u, v, DECK + 2.16), 0.067, DARK)
            circle(*b.xy(u, v), 0.08, DECK + 2.16, DECK)
        b.board(x, v, DECK + 1.86, w, h, text, en)
        b.solid_box(x, v, w + 0.11, 0.142, h + 0.11, DECK + 1.805 - h * 0.5)
    for u, v in (
        (-20.0, 42.8),
        (-15.6, 42.8),
        (16.0, 42.8),
        (20.0, 42.8),
        (34.0, -62.2),
        (39.0, -62.2),
        (-13.0, -62.1),
        (24.0, -62.1),
    ):
        x, z = b.xy(u, v)
        m.place("bench", x, DECK, z, b.yaw)
        b.solid_box(u, v, 2.05, 0.59, 0.93)


def bake():
    b = Builder(SITE)
    terrace(b)
    for index, frame in enumerate(COURTS):
        basketball(index, frame)
    sprint_lanes(b)
    football()
    volleyball(b, 6.30, -48.74)
    volleyball(b, 19.75, -48.68)
    volleyball(b, -17.3, -49.35, True)
    east_side(b)
    fittings(b)
