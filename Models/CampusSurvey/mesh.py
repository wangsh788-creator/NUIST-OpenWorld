"""Small indexed parts for Blender. Local +Y is north, +Z is up, distances in m."""

from math import atan2, cos, sin, pi, dist, hypot
from collections import defaultdict


def frame(ring):
    a, b = max(zip(ring, ring[1:] + ring[:1]), key=lambda edge: dist(*edge))
    yaw = (atan2(b[1] - a[1], b[0] - a[0]) + pi / 4) % pi - pi / 4
    if yaw > pi / 4:
        yaw -= pi / 2
    c, s = cos(yaw), sin(yaw)

    def turn(x, z):
        return (x * c + z * s, x * s - z * c)

    q = [turn(*p) for p in ring]
    u, v = [(min(l) + max(l)) / 2 for l in zip(*q)]
    return turn(u, v), yaw, [(x - u, y - v) for x, y in q]


def rect(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def polar(rad, a):
    return rad * cos(a), rad * sin(a)


def circle(r, n=36):
    return [polar(r, i * 2 * pi / n) for i in range(n)]


class Site:
    def __init__(self, code, name, h, ring, *, centre=None):
        self.code, self.name, self.h = code, name, h
        self.anchor, self.yaw, self.p = frame(ring) if ring else (centre, 0, [])
        self.ring = ring
        self.parts = defaultdict(list)
        self.contacts = []
        self.part = "主体"
        self.panes = []
        if ring:
            self.rx, self.ry = [max(col) for col in zip(*self.p)]

    def face(self, col, *pts):
        self.parts[self.part].append((col, pts))

    def top(self, poly, z, col):
        self.face(col, *((x, y, z) for x, y in poly))

    def solid(self, poly, lo, hi):
        self.contacts.append([poly, hi, lo])

    def prism(self, poly, lo, hi, col, cap=None, bottom=False):
        for a, b in zip(poly, poly[1:] + poly[:1]):
            self.face(col, (*a, lo), (*b, lo), (*b, hi), (*a, hi))
        self.top(poly, hi, cap if cap is not None else col)
        if bottom:
            self.top(poly[::-1], lo, col)

    def box(self, x0, y0, z0, x1, y1, z1, col, cap=None, bottom=False):
        self.prism(rect(x0, y0, x1, y1), z0, z1, col, cap, bottom)

    def ringwall(self, r, R, lo, hi, col, start=0, end=2 * pi, n=36, cap=None):
        for k in range(n):
            a, b = [start + (end - start) * i / n for i in (k, k + 1)]
            a0, b0, a1, b1 = polar(r, a), polar(r, b), polar(R, a), polar(R, b)
            for p, q in [(a1, b1), (b0, a0)]:
                self.face(col, (*p, lo), (*q, lo), (*q, hi), (*p, hi))
            self.top([a1, b1, b0, a0], hi, cap or col)
            if end - start < 2 * pi - 0.001:
                if k == 0:
                    self.face(col, (*a0, lo), (*a1, lo), (*a1, hi), (*a0, hi))
                if k == n - 1:
                    self.face(col, (*b1, lo), (*b0, lo), (*b0, hi), (*b1, hi))

    def trim(self, a, b, width, lo, hi, col, cap=None):
        dx, dy = b[0] - a[0], b[1] - a[1]
        scale = width * 0.5 / hypot(dx, dy)
        u, v = -dy * scale, dx * scale
        p = [(q[0] + d * u, q[1] + d * v) for q, d in [(a, -1), (b, -1), (b, 1), (a, 1)]]
        self.prism(p, lo, hi, col, cap)
        return p

    def tube_x(self, x0, x1, y, z, r, col, n=8):
        def point(i):
            a = i * 2 * pi / n
            return (y + r * cos(a), z + r * sin(a))

        rim = [point(i) for i in range(n)]
        for a, b in zip(rim, rim[1:] + rim[:1]):
            self.face(col, (x0, *a), (x0, *b), (x1, *b), (x1, *a))
        self.face(col, *((x1, *p) for p in rim))
        self.face(col, *((x0, *p) for p in reversed(rim)))


class Wall:
    """Right-handed elevation coordinates (along wall, height, outside)."""

    def __init__(self, site, a, b):
        self.m, self.a = site, a
        self.w = dist(a, b)
        self.c = (b[0] - a[0]) / self.w
        self.s = (b[1] - a[1]) / self.w

    def p(self, u, z, d):
        return (self.a[0] + self.c * u + self.s * d, self.a[1] + self.s * u - self.c * d, z)

    def plane(self, u, v, z, t, col, d=0, *, glowing=False):
        corners = [self.p(i, j, d) for i, j in ((u, z), (v, z), (v, t), (u, t))]
        self.m.face(col, *corners)
        if glowing:
            self.m.panes.append([self.p(i, j, d + 0.009) for i, j in ((u, z), (v, z), (v, t), (u, t))])

    def band(self, u, v, z, t, col, d, cap=None, base=0):
        poly = [self.p(i, 0, j)[:2] for i, j in [(u, d), (v, d), (v, base), (u, base)]]
        self.m.prism(poly, z, t, col, cap, True)
