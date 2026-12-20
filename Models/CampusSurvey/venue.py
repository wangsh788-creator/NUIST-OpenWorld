"""Shared architectural details, built in a local right-handed frame (metres).

Frontage coordinates are (right on the elevation, height, out into the street).
Plates, landings and columns describe the same dimensions for art and movement.
"""

from contextlib import contextmanager
from math import sin, cos, atan2, dist, ceil
import gzip
import json
from pathlib import Path
from random import Random

from mesh import Site, Wall, circle, rect

LETTERS = json.loads(gzip.decompress(Path(__file__).with_name("inscriptions.json.gz").read_bytes()))
STONE, SHADE, COPING = 0xDBDAD4, 0xA9A9A4, 0xECEBE6
ALU, GREY, INK = 0xB8C2C6, 0x747E83, 0x303B43
GLASS, SKY = 0x465F71, 0x849CA7
GRANITE, GOLD = 0x696B6E, 0xF1CE84
DECK = 0x727679
SOIL = 0x675042

# Atlas bounds in source pixels. V increases upwards in the Blender/N219 stream.
FINISH = {
    "blue": (0, 0, 1024, 512),
    "mirror": (1024, 0, 1024, 512),
    "doors": (0, 512, 1024, 512),
    "blind": (1024, 512, 512, 512),
    "tiles": (1536, 512, 512, 512),
    "stone": (0, 1024, 512, 512),
    "steps": (512, 1024, 512, 512),
    "hedge": (1024, 1024, 512, 512),
    "flowers": (1536, 1024, 512, 512),
    "membrane": (0, 1536, 1024, 512),
    "mineral": (1024, 1536, 512, 512),
    "grille": (1536, 1536, 512, 512),
}


def texcoords(tile, region=(0, 0, 1, 1)):
    x, y, w, h = FINISH[tile]
    a, b, c, d = region
    if not (0 <= a <= 1 and 0 <= b <= 1 and 0 <= c <= 1 and 0 <= d <= 1):
        raise ValueError((tile, region))
    return [
        ((x + 5 + (w - 10) * u) / 2048, 1 - (y + 5 + (h - 10) * (1 - v)) / 2048)
        for u, v in ((a, b), (c, b), (c, d), (a, d))
    ]


def tint(col, gain):
    return sum(min(255, round(((col >> n) & 255) * gain)) << n for n in (0, 8, 16))


def spans(a, b, n):
    for i in range(n):
        yield a + (b - a) * i / n, a + (b - a) * (i + 1) / n


class Venue(Site):
    def __init__(self, *args):
        super().__init__(*args)
        self.layout = {
            "stairs": [],
            "decks": [],
            "paths": [],
            "clear": [],
            "trees": [],
            "lamps": [],
            "courts": [],
        }
        self.surfaces = {}

    @contextmanager
    def section(self, name, material="solid"):
        prev = self.part
        if self.surfaces.setdefault(name, material) != material:
            raise ValueError(name + " has more than one surface type")
        self.part = name
        try:
            yield self
        finally:
            self.part = prev

    def side(self, side, line, mid=0):
        # Unit length gives a centred axis. No need to reverse the elevation
        # when working on an inner courtyard.
        tu, tv = {"S": (1, 0), "N": (-1, 0), "W": (0, -1), "E": (0, 1)}[side]
        a = (line, mid) if tv else (mid, line)
        return Frontage(self, a, (a[0] + tu, a[1] + tv))

    def body(self, x, y, u, v, top, bottom=-0.10):
        assert x < u and y < v and top > bottom
        self.solid(rect(x, y, u, v), bottom, top)

    def volume(self, x, y, u, v, top, col, base=-0.1, cap=DECK, *, wall=True):
        self.box(x, y, base, u, v, top, col, cap, base > 0)
        if wall:
            self.body(x, y, u, v, top, base)

    def rail(self, a, b, r, col, n=6):
        # Closed tubes can slope in any direction, including stair handrails.
        L = dist(a, b)
        if L < 0.0001:
            raise ValueError((a, b))
        x, y, z = [(j - i) / L for i, j in zip(a, b)]
        phi = atan2(y, x)
        p = (-sin(phi), cos(phi), 0)
        q = (-z * cos(phi), -z * sin(phi), x * cos(phi) + y * sin(phi))

        def ring(at):
            return [tuple(t + i * du + j * dv for t, du, dv in zip(at, p, q)) for i, j in circle(r, n)]

        start, end = ring(a), ring(b)
        for i in range(n):
            self.face(col, start[i - 1], start[i], end[i], end[i - 1])
        self.face(col, *reversed(start))
        self.face(col, *end)

    def pillar(self, x, y, lo, hi, r, col, n=12, contact=True):
        poly = [(x + i, y + j) for i, j in circle(r, n)]
        self.prism(poly, lo, hi, col, bottom=lo > 0)
        if contact:
            self.solid(poly, lo, hi)

    def roof(self, l, b, r, t, z, col=DECK, edge=STONE, rise=0.46, lip=0.19, *, grid=0):
        self.box(l, b, z - 0.19, r, t, z, edge, col, True)
        light = (col & 255) > 160
        rows = max(1, round((t - b) / 16))
        cols = max(1, round((r - l) / 30))
        for i, (x, u) in enumerate(spans(l, r, cols)):
            for j, (y, v) in enumerate(spans(b, t, rows)):
                du = 0.047 * ((i + 2 * j) % 3)
                dv = 0.038 * ((j + 3 * i) % 4)
                self.finish(
                    [(*p, z + 0.005) for p in rect(x, y, u, v)],
                    "mineral" if light else "membrane",
                    tint(col, 1.01 if light else 1.14),
                    (du, dv, 1 - du * 0.7, 1 - dv * 0.48),
                )
        # Low drainage channels on the roof side of the parapet.
        for x in (l + lip + 0.055, r - lip - 0.125):
            self.top(rect(x, b + lip, x + 0.07, t - lip), z + 0.012, tint(col, 0.60))
        if rise:
            for x, y, u, v in [
                (l, b, r, b + lip),
                (l, t - lip, r, t),
                (l, b + lip, l + lip, t - lip),
                (r - lip, b + lip, r, t - lip),
            ]:
                self.box(x, y, z, u, v, z + rise, edge, COPING)
                self.body(x, y, u, v, z + rise, z - 0.10)
        if grid:
            for i in range(1, ceil((r - l) / grid)):
                x = l + (r - l) * i / ceil((r - l) / grid)
                self.top(rect(x - 0.026, b + lip, x + 0.026, t - lip), z + 0.007, tint(col, 0.87))
            for i in range(1, ceil((t - b) / grid)):
                y = b + (t - b) * i / ceil((t - b) / grid)
                self.top(rect(l + lip, y - 0.026, r - lip, y + 0.026), z + 0.009, tint(col, 0.88))

    def condenser(self, x, y, z, n=4, *, pitch=1.07):
        r = x + n * pitch
        self.box(x, y, z, r, y + 0.92, z + 0.92, 0xB6BAB7, 0xD6D9D4)
        self.body(x, y, r, y + 0.92, z + 0.94, z - 0.01)
        for j in range(n):
            u = x + (j + 0.5) * pitch
            for rise, col, radius in [
                (0.927, 0x848783, 0.388),
                (0.935, 0x303739, 0.338),
                (0.945, 0x9FA4A1, 0.101),
            ]:
                self.top([(u + a, y + 0.46 + b) for a, b in circle(radius, 12)], z + rise, col)
            for a in (0.24, 0.35, 0.46, 0.57, 0.68):
                self.face(
                    0x767C7D,
                    (u - 0.4, y - 0.01, z + a),
                    (u + 0.4, y - 0.01, z + a),
                    (u + 0.4, y - 0.01, z + a + 0.054),
                    (u - 0.4, y - 0.01, z + a + 0.054),
                )

    def path(self, key, points, width=2.4, kind="footway"):
        self.layout["paths"].append([key, points, width, kind])

    def finish(self, points, tile, col=0xFFFFFF, region=(0, 0, 1, 1), *, lit=False):
        """Supply a UV per loop. Adjacent panes can share one uninterrupted reflection."""
        uv = texcoords(tile, region)
        if lit:
            self.panes.append([*points, col, uv])
            return
        part = self.part[:12] + "饰面"
        self.surfaces[part] = "landmark"
        self.parts[part].append((col, points, uv))

    def landing(self, poly, h, col=0xC3BFB7, lo=-0.03):
        self.prism(poly, lo, h, tint(col, 0.79), col)
        self.layout["stairs"].append([poly, h + 0.005])

    def paving(self, x, y, u, v, h, color, *, bay=0.86):
        # Repeat the nine-by-seven paving pattern in adjoining sections.
        for l, r in spans(x, u, max(1, round((u - x) / (9 * bay)))):
            for b, t in spans(y, v, max(1, round((v - y) / (7 * bay)))):
                self.finish([(*p, h + 0.004) for p in rect(l, b, r, t)], "steps", color)

    def deck(self, l, b, r, t, z, thickness=0.38, col=STONE):
        """High landings allow movement underneath, unlike steps on grade."""
        self.volume(l, b, r, t, z, col, z - thickness, cap=tint(col, 1.046), wall=False)
        # The final tread supports the leading edge. A full-height box right
        # at that seam would catch a walker's radius before their feet lift.
        self.body(l, b, r, t - 0.54, z, z - thickness)
        x = (l + r) / 2
        self.layout["decks"].append([x, b + 0.12, z + 0.004, x, t - 0.12, z + 0.004, r - l - 0.04])

    def court(self, poly, z, col, grid=0):
        self.landing(poly, z, col)
        self.layout["courts"].append(poly)
        self.layout["clear"].append(poly)
        if grid:
            (x, y), (u, v) = poly[0], poly[2]
            for a, _ in list(spans(x, u, ceil((u - x) / grid)))[1:]:
                self.top(rect(a - 0.014, y, a + 0.014, v), z + 0.005, tint(col, 0.82))
            for b, _ in list(spans(y, v, ceil((v - y) / grid)))[1:]:
                self.top(rect(x, b - 0.014, u, b + 0.014), z + 0.007, tint(col, 0.82))


class Frontage(Wall):
    def facing(self, l, r, lo, hi, d, tile, col=0xFFFFFF, region=(0, 0, 1, 1), *, lit=False):
        self.m.finish(
            [self.p(x, z, d) for x, z in ((l, lo), (r, lo), (r, hi), (l, hi))], tile, col, region, lit=lit
        )

    def xy(self, u, d):
        return self.p(u, 0, d)[:2]

    def poly(self, l, r, back, front):
        if r <= l or front <= back:
            raise ValueError((self.m.name, l, r, back, front))
        return [self.xy(x, d) for x, d in [(l, front), (r, front), (r, back), (l, back)]]

    def wall(self, l, r, lo, hi, back, front):
        self.m.solid(self.poly(l, r, back, front), lo, hi)

    def slab(self, l, r, lo, hi, back, front, col, cap=None, *, solid=False):
        if hi <= lo:
            raise ValueError((self.m.part, lo, hi))
        p = self.poly(l, r, back, front)
        self.m.prism(p, lo, hi, col, cap, True)
        if solid:
            self.m.solid(p, lo, hi)

    def door_anchor(self, u, d, z=2.18):
        self.m.layout["door"] = [*self.xy(u, d), z, atan2(-self.s, self.c)]

    def inscription(self, txt, u, z, d, size, col=GOLD, depth=0.054, *, stretch=1.0):
        record = LETTERS[txt]

        def pos(pt, offset):
            return self.p(u + size * pt[0] * stretch, z + size * pt[1], d + offset)

        with self.m.section("题字 " + txt):
            for tri in record["faces"]:
                self.m.face(col, *(pos(pt, depth) for pt in tri))
            if depth > 0:
                bevel = tint(col, 0.52)
                for loop in record["edges"]:
                    for a, b in zip(loop, loop[1:] + loop[:1]):
                        self.m.face(bevel, pos(a, 0), pos(b, 0), pos(b, depth), pos(a, depth))

    def pane(self, l, r, lo, hi, d, col, light=False):
        # Keep transparent partitions distinct from night-lit, opaque casements.
        if light:
            seed = round(l * 39 + lo * 67) % 13
            a = seed * 0.047
            self.facing(l, r, lo, hi, d, "blind", tint(col, 1.18), (a, 0.02, a + 0.386, 1), lit=True)
        else:
            self.plane(l, r, lo, hi, col, d)

    def lattice(self, l, r, low, top, d, n, breaks, *, frame=ALU, line=0.062, deep=0.06):
        # One vertical fin per division, continuous for the full height.
        for i in range(n + 1):
            u = l + i * (r - l) / n
            self.slab(u - line / 2, u + line / 2, low, top, d, d + deep, frame)
        for z in (low, *breaks, top):
            self.plane(l - line / 2, r + line / 2, z - line / 2, z + line / 2, frame, d + deep + 0.006)

    def window(
        self, l, r, low, top, d, n, *, splits=(0.72,), frame=ALU, color=GLASS, light=True, shadow=True
    ):
        cuts = [low] + [low + (top - low) * t for t in splits] + [top]
        for i, (a, b) in enumerate(spans(l, r, n)):
            for j, (lo, hi) in enumerate(zip(cuts, cuts[1:])):
                hue = tint(
                    color, (0.86 if j == 0 and len(cuts) > 3 else 1) + 0.055 * ((i * 5 + int(l) + j) % 4)
                )
                self.pane(a, b, lo, hi, d, hue, light and j == (1 if len(cuts) > 3 else 0))
        if shadow:
            self.plane(l, r, top - 0.12, top, tint(color, 0.70), d + 0.012)
        self.lattice(l, r, low, top, d + 0.017, n, cuts[1:-1], frame=frame)

    def doors(self, l, r, z, d, n=4, high=3.0, *, clear=False, frame=ALU):
        for i, (a, b) in enumerate(spans(l, r, n)):
            if not clear:
                self.facing(
                    a,
                    b,
                    z,
                    z + high,
                    d,
                    "doors",
                    tint(0xEFEFED, 0.94 + 0.02 * ((i + int(a)) % 5)),
                    (i / n, 0, (i + 1) / n, 1),
                )
                self.facing(
                    a, b, z + 2.38, z + high, d + 0.006, "doors", 0xAEBABB, (i / n, 0.76, (i + 1) / n, 1)
                )
            else:
                with self.m.section("门厅通透玻璃", "glass"):
                    self.plane(a, b, z, z + high, 0x80ADC7, d)
            self.plane(a, b, z + 1.13, z + 1.222, 0x4884AB, d + 0.026)
            self.plane(a, b, z + 1.222, z + 1.24, 0x90C9DA, d + 0.027)
            for j in range(3):
                x = a + (0.26 + 0.24 * j) * (b - a)
                self.plane(x, x + 0.077, z + 1.154, z + 1.18, 0xE9EEEB, d + 0.03)
            x = a + 0.15 if i % 2 else b - 0.15
            self.slab(x - 0.021, x + 0.021, z + 0.62, z + 1.82, d + 0.097, d + 0.139, 0xD8DDD9)
            for y in (0.71, 1.74):
                self.slab(x - 0.02, x + 0.02, z + y, z + y + 0.04, d, d + 0.11, ALU)
        self.lattice(l, r, z, z + high, d + 0.036, n, [z + 2.356], frame=frame, line=0.055, deep=0.046)
        self.slab(l - 0.04, r + 0.04, z, z + 0.06, d, d + 0.11, frame)

    def awning(self, l, r, z, d, length, bays):
        # Laminated glass supported by steel tapered rafters.
        for i in range(bays + 1):
            u = l + (r - l) * i / bays
            half = 0.058
            for x in (u - half, u + half):
                self.m.face(
                    GREY,
                    self.p(x, z - 0.42, d),
                    self.p(x, z - 0.061, d + length),
                    self.p(x, z, d + length),
                    self.p(x, z, d),
                )
            self.slab(u - half - 0.025, u + half + 0.025, z - 0.06, z + 0.04, d, d + length, ALU, COPING)
            self.m.face(
                ALU,
                self.p(u - half, z - 0.42, d),
                self.p(u + half, z - 0.42, d),
                self.p(u + half, z - 0.061, d + length),
                self.p(u - half, z - 0.061, d + length),
            )
            for t in (0.17, 0.84):
                self.slab(
                    u - 0.062,
                    u + 0.062,
                    z + 0.04,
                    z + 0.16,
                    d + length * t - 0.054,
                    d + length * t + 0.054,
                    GREY,
                )
        with self.m.section("门头夹胶顶", "glass"):
            self.m.top(self.poly(l, r, d, d + length), z + 0.13, 0x9CB6C5)
        for k in (0.45, 1.0):
            self.slab(
                l - 0.11,
                r + 0.11,
                z - 0.05,
                z + 0.117,
                d + length * k - 0.06,
                d + length * k + 0.06,
                ALU,
                COPING,
            )
        self.wall(l, r, z - 0.17, z + 0.14, d, d + length)

    def stairs(self, l, r, back, front, z, n, base=0.066, *, color=0xB8B4AD):
        dz = (z - base) / n
        assert 0.086 < dz < 0.24, (dz, n)
        for i, (a, b) in enumerate(spans(back, front, n)):
            level = z - dz * i
            p = self.poly(l, r, a, b)
            self.m.landing(p, level, color, base - 0.041)
            # Keep the flagstone grain in scale, even across the broad auditorium flight.
            for u, v in spans(l, r, max(1, round((r - l) / 8.1))):
                y = (i % 7) / 7
                self.facing(
                    u, v, level - dz, level, b + 0.005, "steps", tint(color, 0.87), (0, y, 1, y + 0.136)
                )
                self.m.finish(
                    [(*pt, level + 0.004) for pt in self.poly(u, v, a, b)],
                    "steps",
                    color,
                    (0, y, 1, y + 0.136),
                )
            self.plane(l, r, level - 0.021, level, 0xE1DED5, b + 0.009)
            self.m.top(self.poly(l, r, b - 0.057, b - 0.033), level + 0.008, tint(color, 0.81))
        self.m.layout["clear"].append(self.poly(l, r, back - 0.09, front + 0.05))

    def rake(self, l, r, d0, d1, h0, h1, base=0.018, *, color=STONE):
        # Sloping stone cheek, topped with a separate overhanging coping.
        for a, b in [(l - 0.031, r + 0.031), (l, r)]:
            low = (h0 - 0.09, h1 - 0.09) if a < l else (base, base)
            high = (h0, h1) if a < l else (h0 - 0.09, h1 - 0.09)
            col = COPING if a < l else color
            v = [
                self.p(x, z, d)
                for x, d, z in [(a, d1, high[1]), (b, d1, high[1]), (b, d0, high[0]), (a, d0, high[0])]
            ]
            w = [
                self.p(x, z, d)
                for x, d, z in [(a, d1, low[1]), (b, d1, low[1]), (b, d0, low[0]), (a, d0, low[0])]
            ]
            self.m.face(col, *v)
            for i in range(4):
                self.m.face(col, w[i - 1], w[i], v[i], v[i - 1])
        for a, b in spans(d0, d1, max(1, ceil(abs(h0 - h1) / 0.39))):
            self.wall(l, r, base, h0 + (h1 - h0) * ((a + b) / 2 - d0) / (d1 - d0), a, b)

    def planter(self, l, r, a, b, h=0.50, base=0.012, *, hedge=0.35, flowers=False):
        self.slab(l, r, base, h, a, b, 0xAAA8A0, STONE, solid=True)
        self.slab(l - 0.049, r + 0.049, h - 0.068, h, a - 0.049, b + 0.049, 0xD0CCC1, COPING)
        self.m.top(self.poly(l + 0.072, r - 0.072, a + 0.072, b - 0.072), h + 0.006, SOIL)
        if hedge <= 0:
            return
        rng = Random(round(l * 100))
        rows = max(1, round((b - a) / (0.76 if flowers else 0.97)))
        count = max(1, round((r - l) / 0.86))
        for y, v in spans(a + 0.087, b - 0.087, rows):
            for x, u in spans(l + 0.085, r - 0.085, count):
                depth = (v + y) * 0.5 + rng.uniform(-0.061, 0.061)
                offset = (u + x) * 0.5 + rng.uniform(-0.044, 0.044)
                cx, cy = self.xy(offset, depth)
                color = (
                    rng.choice((0xD7E4C2, 0xCEE7A5, 0xE7FAC8, 0xB3D3A3))
                    if not flowers
                    else rng.choice((0xFFF0E0, 0xF6E3C4, 0xF1DEBB))
                )
                scrub(
                    self.m,
                    cx,
                    cy,
                    h + 0.004,
                    (u - x) * 0.66,
                    (v - y) * 0.69,
                    hedge * rng.uniform(0.74, 1.19),
                    color,
                    tile="flowers" if flowers and rng.random() < 0.73 else "hedge",
                    angle=atan2(self.s, self.c),
                )


def leaf(m, base, angle, length, width, rise, color):
    x, y, z = base
    a, b = cos(angle), sin(angle)
    u, v = x + 0.43 * length * a, y + 0.43 * length * b
    h = z + 0.66 * rise + width * 0.52
    m.face(
        color,
        base,
        (u + b * width, v - a * width, h),
        (x + length * a, y + length * b, z + rise),
        (u - b * width, v + a * width, h),
    )


def bamboo(m, x, y, z, r):
    """Thin nodal culms and bowed sprays of individual lanceolate leaves."""
    rng = Random(3321)
    with m.section("内院竹丛"):
        for i in range(15):
            a = 2.40 * i
            dx, dy = cos(a), sin(a)
            h = rng.uniform(2.96, 4.51)
            start = rng.uniform(0.05, 0.49) * r
            tip = rng.uniform(0.21, 0.64) * r

            def at(t):
                off = start + t * t * (tip - start)
                return x + dx * off, y + dy * off, z + t * h

            m.rail(at(0), at(1), 0.022, 0x82905B, 5)
            for j in range(1, 11):
                p = j / 11
                m.rail(at(p - 0.004), at(p + 0.0022), 0.025, 0xABAF79, 5)
                if j < 4:
                    continue
                alpha = a + 2.4 * j
                reach = rng.uniform(0.54, 0.93) * (1.45 - p * 0.77)
                u, v, w = at(p)

                def twig(s):
                    return (
                        u + cos(alpha) * reach * s,
                        v + sin(alpha) * reach * s,
                        w + 0.38 * s - 0.24 * s * s,
                    )

                m.rail(twig(0), twig(0.59), 0.011, 0x607542, 4)
                m.rail(twig(0.59), twig(1), 0.007, 0x708647, 4)
                for k in range(23):
                    point = twig(0.11 + 0.88 * k / 22)
                    direction = alpha + (-1 if k % 2 else 1) * rng.uniform(0.23, 1.39)
                    leaf(
                        m,
                        point,
                        direction,
                        rng.uniform(0.138, 0.33),
                        rng.uniform(0.018, 0.042),
                        rng.uniform(-0.21, 0.077),
                        rng.choice((0x689043, 0x5E7B32, 0x92A947, 0x889E41, 0xADBC5C)),
                    )


def scrub(m, x, y, z, rx, ry, height, color, tile="hedge", angle=0):
    """A rounded shrub with visibly separate clumps instead of a flat strip."""
    rng = Random(round(x * 128 + y * 159 + z))
    ca, sa = cos(angle), sin(angle)

    def crown(scale, h):
        points = []
        for a, b in circle(scale, 8):
            u, v = a * rx * rng.uniform(0.79, 1.07), b * ry * rng.uniform(0.84, 1.12)
            points.append(
                (x + u * ca - v * sa, y + u * sa + v * ca, z + height * (h + rng.uniform(-0.072, 0.056)))
            )
        return points

    rim = crown(0.76, 0.018)
    for h, r, g in ((0.63, 1, 0.77), (0.969, 0.57, 1.0)):
        top = crown(r, h)
        for k in range(8):
            u = rng.uniform(0.03, 0.53)
            m.finish(
                [rim[k - 1], rim[k], top[k], top[k - 1]],
                tile,
                tint(color, g),
                (u, 0.06, u + 0.401, 0.838),
            )
        rim = top
    core = (x, y, z + height * 1.08)
    for k in range(0, 8, 2):
        m.finish([core, rim[k - 1], rim[k], rim[k + 1]], tile, color, (0.19, 0.1, 0.86, 0.73))
    # Small irregular shoots break up the silhouette in the approach views.
    flowering = tile == "flowers"
    count = 13 if flowering else (30 if height > 1.2 else (4 if ry < 0.5 else 8))
    for i in range(count):
        a = i * 2.4
        q = rng.uniform(0.32, 0.99)
        u, v = cos(a) * rx * q, sin(a) * ry * q
        p = (x + u * ca - v * sa, y + u * sa + v * ca, z + height * (1.064 - 0.44 * q**3))
        j = angle + a
        gain = 1.55 if height > 1.2 else 1
        for side in (-1, 1):
            leaf(
                m,
                p,
                j + side * 0.77,
                gain * rng.uniform(0.089, 0.18),
                gain * 0.043,
                gain * rng.uniform(0.054, 0.14),
                rng.choice((0x779744, 0x517530, 0x9DAF49, 0x5A752B, 0x8B9C37)),
            )
        if not flowering or i % 2:
            continue
        hue = rng.choice((0xDB5772, 0xF16676, 0xDA3C51, 0xE93E56, 0xF39990, 0xFFC1A7))
        centre = (p[0], p[1], p[2] + 0.087)
        for k in range(4):
            leaf(m, centre, j + k * 1.57, 0.079, 0.042, rng.uniform(0.016, 0.08), hue)
        m.top([(p[0] + a, p[1] + b) for a, b in circle(0.026, 5)], p[2] + 0.127, 0xF6C16A)


def balustrade(m, start, end, z, top, *, glass=False, pitch=1.6, rise=1.02):
    """Stainless handrail and verticals on a level or inclined flight."""
    x, y = start
    u, v = end
    n = ceil(dist(start, end) / pitch)

    def at(k, h):
        return (x + (u - x) * k, y + (v - y) * k, z + (top - z) * k + h)

    for k in range(n + 1):
        m.rail(at(k / n, -0.035), at(k / n, rise), 0.035, ALU)
        if glass and k < n:
            with m.section("玻璃栏板", "glass"):
                m.face(
                    0x9FC1D0,
                    at(k / n, 0.113),
                    at((k + 1) / n, 0.113),
                    at((k + 1) / n, rise - 0.074),
                    at(k / n, rise - 0.074),
                )
    for h in (0.1, rise) if glass else (0.31, 0.62, rise):
        m.rail(at(0, h), at(1, h), 0.044 if h == rise else 0.017, ALU)


def shrub(m, x, y, z, r, h, color, phase=0):
    scrub(m, x, y, z, r, r, h, 0xCAE7B8 if color == 0x536D36 else 0xE2FABB, angle=phase)


def cycad(m, x, y, z):
    m.pillar(x, y, z, z + 0.48, 0.38, 0x45403B)
    m.pillar(x, y, z + 0.46, z + 0.56, 0.41, 0x655D51, contact=False)
    m.pillar(x, y, z + 0.54, z + 0.88, 0.135, 0x735944, contact=False)
    for i, (u, v) in enumerate(circle(1, 15)):
        pitch = 0.30 + 0.22 * (i % 3)
        reach = 0.86 - 0.13 * (i % 3)
        points = [
            (x, y, z + 0.81),
            (x + 0.31 * u, y + 0.31 * v, z + 0.83 + pitch),
            (x + 0.62 * u, y + 0.62 * v, z + 0.81 + pitch),
            (x + reach * u, y + reach * v, z + 0.66 + pitch * 0.78),
        ]
        for k, (a, b) in enumerate(zip(points, points[1:])):
            for d in (-1, 1):
                light = (0x486830, 0x648637, 0x547346)[i % 3]
                m.face(
                    tint(light, 1.12 if d == 1 else 0.85),
                    a,
                    (a[0] - v * 0.095 * d, a[1] + u * 0.095 * d, a[2] - 0.068),
                    (b[0] - v * 0.061 * d, b[1] + u * 0.061 * d, b[2] - 0.028),
                    b,
                )


def planter_ring(m, x, y, z, r, *, tree=False):
    gold = 0xC39E5A
    m.pillar(x, y, z, z + 0.41, r, gold, 32)
    m.pillar(x, y, z + 0.41, z + 0.47, r + 0.035, 0xDAB875, 32, False)
    m.pillar(x, y, z + 0.47, z + 0.484, r - 0.11, 0xE3D8C3, 32, False)
    for i, (u, v) in enumerate(circle(r * 0.52, 6)):
        shrub(
            m, x + u, y + v, z + 0.48, 0.36 * r, 0.39 + 0.075 * (i % 3), 0x536D36 if i % 2 else 0x70933E
        )
    if tree:
        bamboo(m, x, y, z + 0.48, r)
    else:
        shrub(m, x, y, z + 0.49, 0.61 * r, 0.69, 0x507539)
