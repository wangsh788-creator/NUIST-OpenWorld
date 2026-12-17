"""West stand at the Zhongyuan track, from the owner's stand detail, the
track-level panorama (album 03) and plans seen from above (02, 45).

All dimensions are estimates to fit the strip between lane 8 and the road.
d is depth from the track-facing edge, v is distance south along the stand.
The upper passages use decks: the same map location is walkable at grade.
"""

from math import cos, sin, pi, hypot, ceil
from itertools import pairwise
from shapely.geometry import Polygon, Point, LineString
import shapely as sh

from campus import D, m, rectangle, pair, block, circle, sign

FRONT = -47.94
BACK = 8.66
END = 69.84
PODIUM = 9.62
SIDE = 11.89
PORTAL = 39.25
OPEN = 2.27
LOW, MID, HIGH = 1.245, 2.765, 4.285
CONCOURSE, RISE, ROWS, TREAD = 2.64, 0.382, 11, 0.435
TOP = LOW + ROWS * RISE
WHITE, CAP, STONE = 0xEDECE6, 0xF5F1E8, 0xBFC1C2
DARK, ALLOY, SHINE = 0x445053, 0x939E9E, 0xD5DCDA


class Stand:
    def __init__(self, xy, yaw):
        self.xy, self.yaw = xy, yaw
        x, z = xy(FRONT, 0.0)
        self.solid, self.metal, self.cement, self.window, self.glow = (
            m.at(x, z, kind) for kind in ("solid", "metal", "cement", "window", "glow")
        )

    def p(self, d, v, y):
        return pair(self.xy(FRONT - d, v), y)

    def rect(self, a, b, l, r):
        return rectangle(*self.xy(FRONT - (a + b) / 2, (l + r) / 2), abs(b - a), abs(r - l), self.yaw)

    def box(self, d, v, y, depth, length, height, colour, mat=None):
        (mat or self.solid).cube(*self.p(d, v, y), depth, height, length, colour, self.yaw, True)

    def line(self, a, b, width, colour=ALLOY, n=5):
        self.metal.rod(self.p(*a), self.p(*b), width, colour, sides=n, cap=False)

    def wall(self, a, b, l, r, top, base=0.14, original=False):
        shape = self.rect(a, b, l, r)
        pts = [[round(x, 3), round(z, 3)] for x, z in list(shape.exterior.coords)[:-1]]
        if original:
            block(pts, top, base)
        else:
            D.setdefault("siteSolids", []).append([pts, round(top, 4), round(base, 4)])

    def slab(self, a, b, l, r, h, colour, bottom=0.015):
        """A visible riser plus its walking surface. Millimetre overlap
        prevents slipping through a shared edge after float conversion."""
        self.box(
            (a + b) * 0.5, (l + r) * 0.5, (h + bottom) * 0.5, abs(b - a), abs(r - l), h - bottom, colour
        )
        pts = list(self.rect(a, b, l, r).buffer(0.0025, join_style="mitre").exterior.coords)
        D.setdefault("steps", []).append(
            [[[round(x, 3), round(z, 3)] for x, z in pts[:-1]], round(h + 0.008, 4)]
        )

    def slope_barrier(self, a, b, v, h, k):
        # Cap the collision profile to the visible rail, not to a full-height
        # invisible wall at the low end of the flight.
        n = max(1, ceil(abs(k - h) / 0.56))
        for i in range(n):
            self.wall(
                a + (b - a) * i / n,
                a + (b - a) * (i + 1) / n,
                v - 0.076,
                v + 0.076,
                h + (k - h) * (i + 1) / n + 1.072,
            )

    def rail(self, start, finish, pattern=False):
        """Sloped and horizontal stainless balustrades share post spacing.
        Uprights meet the top pipe even on the stair flights."""
        x, v, h = start
        dx, dv, dh = (b - a for a, b in zip(start, finish))
        length = hypot(dx, dv)

        def at(t, offset):
            return x + dx * t, v + dv * t, h + dh * t + offset

        spans = max(1, ceil(length / 2.13))
        for y, radius, col in ((0.157, 0.019, ALLOY), (0.865, 0.018, ALLOY), (1.04, 0.039, SHINE)):
            self.line(at(0, y), at(1, y), radius, col, 7 if y > 1 else 4)
        for i in range(spans + 1):
            t = i / spans
            self.line(at(t, -0.30 if dh and 0 < i < spans else -0.043), at(t, 1.047), 0.033, ALLOY, 6)
            self.line(at(t, -0.016), at(t, 0.104), 0.054, DARK, 6)
            if i == spans:
                break
            count = max(3, round(length / spans / (0.125 if pattern else 0.158)))
            for j in range(1, count):
                f = (i + j / count) / spans
                self.line(at(f, 0.157), at(f, 0.865), 0.012, 0x87918F, 4)
            if pattern and i:
                delta = 0.068 / length
                for k in (-1, 1):
                    self.line(at(t - k * delta, 0.17), at(t + k * delta, 0.86), 0.016, DARK, 4)

    def front(self, s, a, b):
        """Toe wall and flat apron under the outer seats."""
        self.slab(0, 1.425, s * a, s * b, LOW, WHITE)
        v = s * (a + b) / 2
        self.box(0.023, v, LOW - 0.038, 0.106, b - a, 0.072, CAP)
        self.box(0.012, v, 0.112, 0.052, b - a, 0.159, 0xB7B1A7)
        for j in range(1, ceil((b - a) / 4.0)):
            self.box(-0.002, s * (a + 4 * j), 0.665, 0.009, 0.018, 0.935, 0xC2BFB7)
        self.rail((0.06, s * a, LOW), (0.06, s * b, LOW))
        self.wall(-0.035, 0.125, s * a, s * b, LOW + 1.075)

    def access(self, s, foot, direction):
        """Seven steps parallel to the track up to the first concourse."""
        dv = direction * 0.27
        end = foot + 6 * dv
        for i in range(6):
            a = foot + i * dv
            h = 0.055 + (i + 1) * 0.17
            self.slab(0, 1.425, s * a, s * (a + dv), h, 0xBBACA0 if i % 2 else 0xB4AAA0)
            self.box(0.708, s * (a + dv * 0.10), h + 0.003, 1.335, 0.030, 0.008, 0xE8E5D9)
        self.rail((0.06, s * foot, 0.225), (0.06, s * end, LOW))
        self.wall(-0.017, 0.129, s * foot, s * end, LOW + 1.075)
        self.box(1.436, s * (foot + end) / 2, LOW / 2, 0.099, abs(foot - end), LOW, WHITE)
        self.rail((1.465, s * foot, LOW), (1.465, s * end, LOW))
        self.wall(1.395, 1.522, s * foot, s * end, LOW + 1.07)

    def wing(self, s, start, end, aisles):
        # A continuous upper aisle connects the two banks above each opening.
        left, right = s * start, s * end
        self.slab(1.425, CONCOURSE, left, right, LOW, 0xD9D6CE)
        self.wall(1.432, 1.53, left, right, LOW - 0.045)
        d = CONCOURSE
        for i in range(ROWS):
            h = LOW + (i + 1) * RISE
            finish = d + TREAD if i < ROWS - 1 else BACK
            self.slab(d, finish, left, right, h, STONE if i % 2 else 0xBCBFC0)
            self.box(d + 0.008, (left + right) / 2, h - 0.021, 0.036, end - start, 0.041, 0xDCDAD3)
            self.box(d + 0.004, (left + right) / 2, h - 0.069, 0.018, end - start, 0.025, 0xAAAAA6)
            self.cement.floor(self.rect(d + 0.027, finish, left, right), h + 0.003, 0xE0E0DB, 4.55)
            # Half treads on the gangways keep the actual rise below 20 cm.
            for v in aisles:
                self.slab(
                    d - TREAD * 0.5, d, s * v - 0.83, s * v + 0.83, h - 0.5 * RISE, 0xB2B2AD, h - RISE
                )
                self.box(
                    d - TREAD * 0.5 + 0.035, s * v, h - 0.5 * RISE + 0.003, 0.035, 1.6, 0.007, 0xECE9DC
                )
            d = finish
        self.rail((BACK - 0.07, left, TOP), (BACK - 0.07, right, TOP))
        # Formwork joints and projecting coping on the road side.
        self.box(BACK + 0.003, (left + right) / 2, TOP - 0.06, 0.105, end - start, 0.12, CAP)
        self.box(BACK + 0.009, (left + right) / 2, 0.38, 0.055, end - start, 0.62, 0xAEACA4)
        for j in range(1, ceil((end - start) / 3.4)):
            self.box(BACK, s * (start + 3.4 * j), TOP / 2, 0.026, 0.025, TOP - 0.14, 0xAAA9A6)

    def passage(self, s):
        """A through passage at grade AND a separately traversable upper
        gallery. The slab is an overhead obstacle, never a ground step."""
        l, r = s * (PORTAL - OPEN), s * (PORTAL + OPEN)
        f = 4.865
        self.box((BACK + f) / 2, s * PORTAL, (3.09 + TOP) / 2, BACK - f, OPEN * 2, TOP - 3.09, WHITE)
        self.wall(f, BACK, l, r, TOP, 3.09)
        d = (f + BACK) / 2
        a, b = (self.xy(FRONT - d, v) for v in (l, r))
        D.setdefault("siteFloors", []).append(
            [round(x, 4) for x in (*a, TOP + 0.008, *b, TOP + 0.008, BACK - f)]
        )
        self.rail((BACK - 0.07, l, TOP), (BACK - 0.07, r, TOP))
        self.wall(BACK - 0.137, BACK, l, r, TOP + 1.07, TOP - 0.015)
        self.rail((f + 0.058, l, TOP), (f + 0.058, r, TOP))
        self.wall(f - 0.028, f + 0.133, l, r, TOP + 1.07, TOP - 0.015)
        self.box(f, s * PORTAL, TOP - 0.036, 0.11, OPEN * 2, 0.09, CAP)
        for v in (l, r):
            # Extend from the landing wall to the upper crossover. Leave a
            # full-width gap at the top, so both runways remain accessible.
            self.slope_barrier(1.40, CONCOURSE - 0.12, v, LOW, LOW)
            self.slope_barrier(CONCOURSE - 0.12, f + 0.06, v, LOW, TOP)
            self.slope_barrier(f + 0.06, 6.96, v, TOP, TOP)
            self.wall(6.96, BACK, v - 0.076, v + 0.076, TOP - 0.04)
            self.rail((1.441, v, LOW), (CONCOURSE - 0.12, v, LOW))
            self.rail((CONCOURSE - 0.12, v, LOW), (f + 0.06, v, TOP))
            self.rail((f + 0.06, v, TOP), (6.92, v, TOP))
            self.box((BACK + 1.41) / 2, v, 0.36, BACK - 1.41, 0.223, 0.61, 0x8F938E)
            self.box((BACK + f) / 2, v, 1.553, BACK - f, 0.155, 3.106, 0xDFDED3)
            # White reveals rise to meet the high front parapet.
            strips = [(CONCOURSE - 0.12, LOW), (f + 0.06, TOP), (6.935, TOP)]
            for (a0, h0), (b0, h1) in pairwise(strips):
                for side in (-1, 1):
                    q = [
                        self.p(a0, v + side * 0.075, 0.12),
                        self.p(a0, v + side * 0.075, h0),
                        self.p(b0, v + side * 0.075, h1),
                        self.p(b0, v + side * 0.075, 0.12),
                    ]
                    self.solid.quad(*(q if side > 0 else reversed(q)), WHITE)
                self.line((a0, v, h0), (b0, v, h1), 0.087, SHINE, 5)
        for d in (f + 0.78, BACK - 0.73):
            self.box(d, s * PORTAL, 3.043, 0.241, 2.67, 0.091, DARK)
            self.box(d, s * PORTAL, 2.992, 0.159, 2.5, 0.022, 0xFFF5CF, self.glow)
        self.box((BACK + f) / 2, s * PORTAL, 0.057, BACK - f + 0.04, OPEN * 2, 0.03, 0xAAA9A4)

    def side_entrance(self, s):
        """One straight pair of flights with a middle landing beside the dais."""
        l, r = s * PODIUM, s * SIDE
        self.slab(0.0, 1.40, l, r, LOW, WHITE)
        self.rail((0.058, l, LOW), (0.058, r, LOW), True)
        self.wall(0.0, 0.125, l, r, LOW + 1.07)
        for start, base, finish in ((1.40, LOW, 4.24), (4.24, MID, 7.05)):
            for i in range(8):
                a = start + i * 0.22
                b = a + 0.22 if i < 7 else finish
                h = base + (i + 1) * 0.190
                self.slab(a, b, l, r, h, 0xBAB1A7 if i % 2 == 0 else 0xB4ADA5)
                self.box(
                    a + 0.026, (l + r) / 2, h + 0.003, 0.024, SIDE - PODIUM - 0.105, 0.009, 0xECE4D7
                )
            for edge in (l, r):
                # Both ends of each flight turn onto the central terrace.
                self.rail((start, edge, base + 0.166), (start + 1.54, edge, base + 1.532), True)
                self.slope_barrier(start - 0.042, start + 1.59, edge, base + 0.166, base + 1.532)
                if edge == r and base == MID:
                    self.line((start, edge, base + 1.02), (start, edge, base + 1.23), 0.039, SHINE)
                self.box(start - 0.018, edge, base + 0.086, 0.088, 0.097, 0.185, DARK, self.metal)
        self.rail((2.94, r, MID), (4.24, r, MID), True)
        self.rail((5.78, r, HIGH), (7.05, r, HIGH), True)
        self.wall(2.94, 4.24, r - 0.064, r + 0.064, MID + 1.085)
        self.wall(5.78, 7.05, r - 0.064, r + 0.064, HIGH + 1.085)
        self.wall(7.05, BACK, r - 0.064, r + 0.064, TOP + 1.12)
        # Retaining cheek and its brushed coping next to the first flight.
        self.box(2.311, r, 0.665, 1.84, 0.144, 1.315, WHITE)
        self.rail((7.05, r, TOP), (BACK - 0.07, r, TOP))

    def podium(self):
        for d, b, h, col in (
            (0.0, 2.47, LOW, 0xECE9E1),
            (2.47, 4.86, MID, 0xE9E7DE),
            (4.86, 7.05, HIGH, WHITE),
        ):
            self.slab(d, b, -PODIUM, PODIUM, h, col)
            self.box(d + 0.012, 0, h - 0.041, 0.104, 2 * PODIUM, 0.074, CAP)
            self.box(d + 0.006, 0, h - 0.113, 0.035, 2 * PODIUM, 0.019, 0xBCB9AE)
            self.wall(d, d + 0.119, -PODIUM, PODIUM, h - 0.057)
            self.cement.floor(
                self.rect(d + 0.065, b - 0.003, -PODIUM, PODIUM), h + 0.004, 0xE4E1D9, 3.57
            )
            for j in range(-4, 5):
                self.box(d, j * 2.26, h - 0.607, 0.013, 0.013, 0.94, 0xD9D6CD)
        self.box(0.004, 0, 0.168, 0.052, PODIUM * 2, 0.162, 0xCAC7BF)
        for d, h in ((2.47, MID), (4.86, HIGH)):
            self.rail((d + 0.063, -PODIUM, h), (d + 0.063, PODIUM, h), True)
            self.wall(d, d + 0.13, -PODIUM, PODIUM, h + 1.081, h - 0.1)
        # Small ventilation grilles in the whitewashed retaining walls.
        for s in (-1, 1):
            for d, v, h in ((0.0, 8.44, 0.595), (0.0, 0.87, 0.595), (2.47, 8.29, LOW + 0.675)):
                self.box(d - 0.031, s * v, h, 0.077, 1.08, 0.529, CAP)
                self.box(d - 0.071, s * v, h, 0.031, 0.953, 0.412, 0x576263)
                for k in range(6):
                    self.box(
                        d - 0.096,
                        s * v,
                        h + (k - 2.5) * 0.065,
                        0.024,
                        0.928,
                        0.034,
                        0xA4A9A6,
                        self.metal,
                    )
            self.side_entrance(s)

    def booth(self):
        # The flat-roofed room is closed. Its two recessed doors and long
        # ribbon window are separate from the outer vertical security grille.
        a, b = 7.05, BACK
        mid = (a + b) / 2
        width = SIDE * 2
        self.box(mid, 0, (HIGH + 7.81) / 2, b - a, width, 7.81 - HIGH, WHITE)
        self.box(mid, 0, HIGH / 2, b - a, width, HIGH, 0xD0D1C8)
        self.box(mid, 0, 7.849, b - a + 0.75, width + 0.58, 0.145, 0xC5C4BB)
        self.box(mid, 0, 7.961, b - a + 0.81, width + 0.62, 0.085, CAP)
        self.box(mid, 0, 8.05, b - a + 0.34, width + 0.25, 0.084, 0x959B98)
        self.box(mid, 0, 8.115, b - a + 0.38, width + 0.29, 0.067, 0xE7E6DF)
        # Frames and sills. Dark reveal behind the bars prevents light leaks.
        for side in (-1, 1):
            back = side == 1
            face = b if back else a
            level, tall = (6.91, 0.91) if back else (6.135, 1.954)
            self.box(face, 0, level, 0.081, 11.83, tall + 0.175, 0x9B9C93)
            cols = 12
            for k in range(cols):
                v = (k - (cols - 1) / 2) * 0.971
                shade = (0x41575F, 0x36474F, 0x293D44, 0x404E56)[k % 4]
                self.box(face + side * 0.043, v, level, 0.034, 0.948, tall, shade, self.window)
                self.box(
                    face + side * 0.067, v + 0.473, level, 0.065, 0.044, tall + 0.025, ALLOY, self.metal
                )
            for dy in (-tall * 0.5, tall * 0.5, tall * 0.15):
                self.box(face + side * 0.077, 0, level + dy, 0.07, 11.71, 0.061, ALLOY, self.metal)
            self.box(face + side * 0.069, 0, level - tall / 2 - 0.082, 0.188, 11.95, 0.098, CAP)
            self.box(face + side * 0.092, 0, level + tall / 2 + 0.037, 0.193, 11.94, 0.058, DARK)
        for k in range(92):
            v = (k - 45.5) * 0.128
            self.line((a - 0.141, v, 5.14), (a - 0.141, v, 7.142), 0.012, SHINE, 4)
        for y in (5.43, 6.42, 7.023):
            self.line((a - 0.137, -5.9, y), (a - 0.137, 5.9, y), 0.016, ALLOY, 4)
        for s in (-1, 1):
            v = s * 6.972
            self.box(a - 0.008, v, HIGH + 1.425, 0.083, 1.884, 2.85, 0x676E6A)
            self.box(a - 0.056, v, HIGH + 1.403, 0.052, 1.712, 2.786, 0x223036)
            self.box(a - 0.075, v, HIGH + 2.304, 0.114, 1.863, 0.065, ALLOY, self.metal)
            self.box(a - 0.117, v, HIGH + 0.037, 0.249, 1.923, 0.075, 0xA29D94)
            self.box(a - 0.092, v, HIGH + 1.155, 0.085, 0.047, 2.263, 0x8A8E88)
            for k in range(13):
                x = v + (k - 6) * 0.133
                self.line((a - 0.133, x, HIGH + 0.083), (a - 0.133, x, 7.096), 0.014, ALLOY, 4)
                if k == 12:
                    continue
                for j in (0, 1):
                    self.line(
                        (a - 0.144, x, 6.62 + j * 0.461),
                        (a - 0.144, x + 0.133, 7.081 - j * 0.461),
                        0.01,
                        ALLOY,
                        4,
                    )
            for k in (-1, 1):
                self.line(
                    (a - 0.177, v + k * 0.11, HIGH + 0.940),
                    (a - 0.177, v + k * 0.11, HIGH + 1.26),
                    0.016,
                    SHINE,
                )
            for y in (5.164, 6.288, 7.418):
                self.box(a - 0.003, s * 9.923, y, 0.015, 3.891, 0.018, 0xD4D2C9)
        # The road gets the existing POI sign. The field has the round crest.
        self.box(b + 0.04, 0, 3.815, 0.193, 10.185, 1.303, 0x1A3B52)
        self.box(b + 0.056, 0, 4.512, 0.246, 10.314, 0.082, SHINE)
        sign(
            "中苑主田径场",
            *self.p(b + 0.157, 0, 3.815),
            10.11,
            1.203,
            self.yaw + pi / 2,
            "campus",
            "ZHONGYUAN  /  ATHLETICS",
        )

    def build(self):
        # Keep four legacy barrier IDs and seven pole IDs in place, so later
        # transit, tree and facade indices in old damage records stay valid.
        gap = PORTAL - OPEN
        self.wall(BACK - 0.117, BACK, -gap, gap, TOP + 1.062, original=True)
        for s in (-1, 1):
            self.wall(6.98, BACK, s * END - 0.07, s * END + 0.07, TOP + 1.063, original=True)
        self.wall(7.015, BACK + 0.022, -SIDE, SIDE, 8.15, original=True)
        # Keep rainwater pipes off the rear sign, high windows and doors.
        for v in (-61.12, -28.47, -16.28, -9.23, 9.23, 28.47, 61.12):
            h = 7.79 if abs(v) < SIDE else TOP
            d = BACK + 0.091
            self.line((d, v, 0.075), (d, v, h), 0.071, ALLOY, 7)
            self.line((d, v, h - 0.038), (BACK - 0.05, v, h - 0.038), 0.071, ALLOY, 7)
            for y in (0.55, 2.15, h - 0.26):
                self.line((d, v, y), (d, v, y + 0.08), 0.084, DARK, 7)
            circle(*self.xy(FRONT - d, v), 0.076, h)
        # Link the covered passages to the road without painting across it.
        outside = self.rect(BACK - 0.02, BACK + 0.67, -END, END)
        for s in (-1, 1):
            apron = self.rect(BACK - 0.02, BACK + 2.5, s * (PORTAL - OPEN), s * (PORTAL + OPEN))
            outside = outside.union(apron)
        for w, _, kind, pts, _ in D["roads"]:
            if kind not in ("footway", "path", "cycleway", "steps"):
                road = LineString(pts)
                if road.distance(outside) < w / 2 + 0.02:
                    outside = outside.difference(road.buffer(w / 2 + 0.015))
        m.at(*self.xy(FRONT, 0.0), "slabs").floor(outside, 0.059, 0xBAB9B4, 4.3)
        self.podium()
        self.booth()
        crest(self)
        for s in (-1, 1):
            self.wing(s, SIDE, gap, (18.8, 30.5))
            self.wing(s, PORTAL + OPEN, END, (47.75, 57.69, 67.15))
            self.wall(BACK - 0.12, BACK, s * (PORTAL + OPEN), s * END, TOP + 1.062)
            # New arrivals can turn up the short stairs on either side of
            # either opening, or follow the walk straight under the gallery.
            self.passage(s)
            self.access(s, gap, -1)
            self.access(s, PORTAL + OPEN, 1)
            self.front(s, PORTAL + OPEN + 1.62, END)
            # Side path at the dais. Leave a level entrance between flights.
            self.front(s, SIDE, 13.34)
            self.access(s, 14.96, -1)
            self.front(s, 16.79, gap - 1.62)
            self.rail((1.46, s * 14.96, LOW), (1.46, s * 16.79, LOW))
            self.wall(1.392, 1.534, s * 14.96, s * 16.79, LOW + 1.079)
            self.rail((0.059, s * 16.79, LOW), (1.46, s * 16.79, LOW))
            self.wall(0.015, 1.45, s * 16.72, s * 16.862, LOW + 1.079)
            # End posts and sloping handrails follow the concrete profile.
            for (a, h), (b, k) in pairwise(
                ((0.048, LOW), (2.405, LOW), (6.98, TOP), (BACK - 0.07, TOP))
            ):
                self.rail((a, s * END, h), (b, s * END, k))
                if a < 6.98:
                    self.slope_barrier(a, b, s * END, h, k)


def crest(stand):
    """Raised blue-and-white roundel, including curved lettering and year.
    Sketch the clouds in the plane of the plate, then tessellate each face."""
    from fontTools.ttLib import TTFont
    from metro_front import Outlines

    navy, ivory = 0x25477D, 0xF9F7ED
    d, h, radius = 4.748, HIGH + 0.714, 0.843

    def point(x, y, z):
        # From the infield looking west, north (-v) is the viewer's right.
        return stand.p(d - z, -x, h + y)

    def paint(shape, z, colour):
        for tri in sh.constrained_delaunay_triangles(shape).geoms:
            if tri.area < 1.0e-8:
                continue
            pts = list(sh.orient_polygons(tri).exterior.coords)[:-1]
            stand.solid.tri(*(point(x, y, z) for x, y in pts), colour)

    def legend(word, face, size, tracking, z, colour, arc=0.0, y=0.0):
        cmap = face.getBestCmap()
        chars = face.getGlyphSet()
        advance = face["head"].unitsPerEm
        scale = size / advance
        outlines = []
        width = 0.0
        for char in word:
            glyph = chars[cmap[ord(char)]]
            pen = Outlines(chars)
            glyph.draw(pen)
            poly = Polygon()
            for part in pen.paths:
                poly = poly.symmetric_difference(part)
            outlines.append((poly.simplify(advance * 0.009), width))
            width += glyph.width * scale + tracking
        width -= tracking
        for poly, start in outlines:

            def project(p):
                x = p[0] * scale + start - width / 2
                yy = (p[1] - 0.375 * advance) * scale
                if not arc:
                    return x, yy + y
                return (arc + yy) * sin(x / arc), (arc + yy) * cos(x / arc)

            for part in sh.get_parts(poly):
                if isinstance(part, Polygon) and not part.is_empty:
                    paths = [
                        [project(p) for p in ring.coords] for ring in (part.exterior, *part.interiors)
                    ]
                    paint(Polygon(paths[0], paths[1:]).buffer(0.0), z, colour)

    disk = Point(0, 0).buffer(radius, quad_segs=20)
    stand.metal.rod(stand.p(d + 0.159, 0, h), stand.p(d, 0, h), radius, DARK, sides=80, cap=False)
    # The back of the rim is seen from the balcony. Give its cap planar
    # normals, independent of the metallic side wall.
    for a, b in pairwise(disk.exterior.coords):
        stand.solid.tri(point(0, 0, -0.159), point(*a, -0.159), point(*b, -0.159), DARK)
    paint(disk, 0.004, navy)
    paint(disk.buffer(-0.018), 0.009, ivory)
    shape = sh.union_all(
        [
            Point(x, y).buffer(r, quad_segs=14)
            for x, y, r in [
                (0, -0.08, 0.522),
                (-0.297, 0.057, 0.293),
                (0.32, 0.092, 0.276),
                (-0.167, 0.313, 0.261),
                (0.089, 0.303, 0.279),
                (0.305, 0.256, 0.209),
            ]
        ]
    )
    paint(shape, 0.013, navy)
    # Twin wind ribbons, with tapered tips.
    for idx, pts in enumerate(
        (
            [
                (-0.50, 0.287),
                (-0.435, 0.255),
                (-0.385, 0.18),
                (-0.398, 0.083),
                (-0.502, 0.00),
                (-0.513, -0.074),
                (-0.452, -0.138),
                (-0.309, -0.184),
                (-0.189, -0.155),
                (-0.024, -0.037),
                (0.064, -0.018),
                (0.164, -0.043),
                (0.276, -0.124),
                (0.374, -0.134),
                (0.444, -0.082),
            ],
            [
                (-0.544, -0.137),
                (-0.505, -0.223),
                (-0.43, -0.255),
                (-0.309, -0.265),
                (-0.179, -0.218),
                (-0.008, -0.091),
                (0.110, -0.092),
                (0.243, -0.159),
                (0.334, -0.16),
            ],
            [
                (-0.211, 0.077),
                (-0.113, 0.163),
                (0.015, 0.202),
                (0.144, 0.19),
                (0.227, 0.14),
                (0.281, 0.066),
            ],
        )
    ):
        pts = list(pts)
        for _ in range(3):
            pts = (
                [pts[0]]
                + [
                    (x * (1 - t) + a * t, y * (1 - t) + b * t)
                    for (x, y), (a, b) in pairwise(pts)
                    for t in (0.25, 0.75)
                ]
                + [pts[-1]]
            )
        path = LineString(pts)
        left, right = [], []
        for j in range(85):
            p = path.interpolate(j / 84, normalized=True)
            before = path.interpolate(max(0, j - 1) / 84, normalized=True)
            after = path.interpolate(min(84, j + 1) / 84, normalized=True)
            scale = (0.002 + (0.037, 0.013, 0.019)[idx] * sin(pi * j / 84) ** 0.64) / before.distance(
                after
            )
            dx, dy = scale * (after.y - before.y), scale * (before.x - after.x)
            left.append((p.x + dx, p.y + dy))
            right.append((p.x - dx, p.y - dy))
        paint(Polygon(left + right[::-1]).buffer(0).simplify(0.0015), 0.019, ivory)
    with TTFont("C:/Windows/Fonts/msyhbd.ttc", fontNumber=0, lazy=True) as zh:
        legend("南京信息工程大学", zh, 0.129, 0.036, 0.014, navy, arc=0.698)
    with TTFont("C:/Windows/Fonts/arialbd.ttf", lazy=True) as en:
        legend("1960", en, 0.113, 0.002, 0.021, ivory, y=-0.297)
        legend(
            "NANJING UNIVERSITY OF INFORMATION SCIENCE & TECHNOLOGY",
            en,
            0.049,
            0.0026,
            0.014,
            navy,
            arc=-0.699,
        )
