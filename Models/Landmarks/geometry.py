"""Procedural landmark mesh library. Metres, ENU with a local right-handed site frame."""

from __future__ import annotations
import os, sys, json, math, re
from math import pi, sin, cos, sqrt, atan2, hypot
from pathlib import Path
from collections import defaultdict
from functools import lru_cache

base = Path(__file__).resolve().parent
sys.path.insert(0, str(base.parents[1] / ".work" / "py"))
import numpy as np
import mapbox_earcut as ear
from shapely.geometry import Polygon
from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont

TAU = math.tau


def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norm(p):
    k = sqrt(dot(p, p))
    return mul(p, 1 / k) if k > 1e-8 else (0, 0, 0)


def mean(pts):
    return tuple(sum(i) / len(pts) for i in zip(*pts))


def arc(cx, cy, z, r, a):
    return cx + r * cos(a), cy + r * sin(a), z


def span(n, w, mid=0):
    return [mid + w * (i - (n - 1) * 0.5) for i in range(n)]


def mat(name, color, paint=""):
    assert re.fullmatch("[0-9a-fA-F]{6}", color), color
    return name, "#" + color, paint


def pieces(g):
    if g.is_empty:
        return
    if isinstance(g, Polygon):
        yield g
    elif hasattr(g, "geoms"):
        for p in g.geoms:
            yield from pieces(p)


def triangulate(poly):
    for g in pieces(poly):
        contours = [list(g.exterior.coords)[:-1]] + [list(a.coords)[:-1] for a in g.interiors]
        nd = np.array([p for c in contours for p in c], dtype=np.float64)
        if len(nd) < 3:
            continue
        ids = ear.triangulate_float64(nd, np.cumsum([len(c) for c in contours], dtype=np.uint32))
        for i, j, k in ids.reshape(-1, 3):
            yield nd[i].tolist(), nd[j].tolist(), nd[k].tolist()


class Outline(BasePen):
    def __init__(self, glyphset):
        super().__init__(glyphset)
        self.contours = []
        self.pts = []

    def _moveTo(self, p):
        self.pts = [p]

    def _lineTo(self, p):
        self.pts.append(p)

    def _qCurveToOne(self, a, b):
        p = self.pts[-1]
        for t in (0.25, 0.5, 0.75, 1.0):
            self.pts.append(
                tuple((1 - t) ** 2 * x + 2 * (1 - t) * t * y + t * t * z for x, y, z in zip(p, a, b))
            )

    def _curveToOne(self, a, b, c):
        p = self.pts[-1]
        for t in (0.25, 0.5, 0.75, 1.0):
            self.pts.append(
                tuple(
                    (1 - t) ** 3 * x + 3 * (1 - t) ** 2 * t * y + 3 * (1 - t) * t * t * z + t**3 * w
                    for x, y, z, w in zip(p, a, b, c)
                )
            )

    def _closePath(self):
        if len(self.pts) > 2:
            self.contours.append(self.pts)
        self.pts = []

    def _endPath(self):
        self._closePath()


@lru_cache(None)
def font(name):
    return TTFont(
        str(Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts" / name), fontNumber=0, lazy=True
    )


@lru_cache(None)
def glyph(c, fname, tol):
    ff = font(fname)
    gly = ff.getGlyphSet()
    name = ff.getBestCmap().get(ord(c))
    if not name:
        return []
    pen = Outline(gly)
    gly[name].draw(pen)
    out = Polygon()
    for ctr in pen.contours:
        p = Polygon(ctr)
        if not p.is_valid:
            p = p.buffer(0)
        out = out.symmetric_difference(p)
    if out.is_empty:
        return []
    x0, z0, x1, z1 = out.bounds
    gap = (x1 - x0 + z1 - z0) * 0.5
    g = out.simplify(tol * gap, preserve_topology=True)
    return [
        [((x - (x0 + x1) * 0.5) / (x1 - x0), (z - (z0 + z1) * 0.5) / (z1 - z0)) for x, z in verts]
        for verts in triangulate(g)
    ]


class Model:
    def __init__(self, slug, origin, xNorthDeg=0, replace=()):
        self.slug = slug
        self.origin = list(origin)
        self.mesh = {}
        self.replace = [str(i) for i in replace]
        self.extras = {}
        self.cs = cos(math.radians(xNorthDeg))
        self.sn = sin(math.radians(xNorthDeg))
        self.ver = 1
        self.epsilon = 2e-6
        self.rot = (0, 0, 0, 1, 0)

    def place(self, x=0, y=0, z=0, angle=0):
        """Return a local view; all child primitives append to this model."""
        from copy import copy

        s = copy(self)
        dx, dy, dz, c, sn = self.rot
        cc, ss = cos(angle), sin(angle)
        s.rot = (dx + c * x - sn * y, dy + sn * x + c * y, dz + z, c * cc - sn * ss, c * ss + sn * cc)
        return s

    def xyz(self, p):
        dx, dy, dz, c, s = self.rot
        x, y, z = p
        a = dx + c * x - s * y
        b = dy + s * x + c * y
        return a * self.cs - b * self.sn, a * self.sn + b * self.cs, dz + z

    def uv(self, x, y):
        mx, my, _ = self.xyz((x, y, 0))
        return [round(self.origin[0] + mx, 3), round(self.origin[1] - my, 3)]

    def polygon_blocker(self, pts):
        self.extras.setdefault("blockers", []).append([self.uv(x, y) for x, y in pts])

    def rect_blocker(self, x, y, w, d):
        self.polygon_blocker(
            [
                (x - w / 2, y - d / 2),
                (x + w / 2, y - d / 2),
                (x + w / 2, y + d / 2),
                (x - w / 2, y + d / 2),
            ]
        )

    def rect_world(self, x, y, w, d):
        return [
            self.uv(x + dx * w / 2, y + dy * d / 2) for dx, dy in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
        ]

    def building_blocker(self, x, y, w, d):
        self.extras.setdefault("buildingBlockers", []).append(self.rect_world(x, y, w, d))

    def step(self, x, y, w, d, h):
        self.extras.setdefault("steps", []).append(
            [self.rect_world(x, y, w, d), round(h + self.rot[2], 4)]
        )

    def face(self, m, *vs):
        # Basic geometry uses flat normals at all creases. Quad vertices are shared
        # only within planar faces. Face winding is CCW as seen from outside.
        vs = [self.xyz(p) for p in vs]
        nn = cross(sub(vs[1], vs[0]), sub(vs[2], vs[0]))
        if dot(nn, nn) < self.epsilon**2:
            return
        n = norm(nn)
        if m not in self.mesh:
            self.mesh[m] = ([], [], [])
        V, N, I = self.mesh[m]
        ix = len(V) // 3
        V.extend(x for v in vs for x in v)
        N.extend(n * len(vs))
        for j in range(1, len(vs) - 1):
            I.extend((ix, ix + j, ix + j + 1))

    def tri2(self, m, t, y=0, facing=True):
        a, b, c = [(x, y, z) for x, z in t]
        n = cross(sub(b, a), sub(c, a))
        if (n[1] < 0) != facing:
            b, c = c, b
        self.face(m, a, b, c)

    def box(self, m, x, y, z, w, d, h, top=True, bottom=False, sides=True):
        # Z is base, not centre
        xa, xb = x - w / 2, x + w / 2
        ya, yb = y - d / 2, y + d / 2
        zz = z + h
        a = (xa, ya, z)
        b = (xb, ya, z)
        c = (xb, yb, z)
        q = (xa, yb, z)
        A = (xa, ya, zz)
        B = (xb, ya, zz)
        C = (xb, yb, zz)
        Q = (xa, yb, zz)
        if top:
            self.face(m, A, B, C, Q)
        if bottom:
            self.face(m, q, c, b, a)
        if sides:
            self.face(m, a, b, B, A)
            self.face(m, b, c, C, B)
            self.face(m, c, q, Q, C)
            self.face(m, q, a, A, Q)

    def panel(self, m, x, y, z, w, h):
        a = x - w / 2
        b = x + w / 2
        t = z + h
        self.face(m, (a, y, z), (b, y, z), (b, y, t), (a, y, t))

    def floor(self, m, x, y, z, w, d):
        self.box(m, x, y, z, w, d, 0, True, False, False)

    def prism(self, m, pts, z, h, top=True, bottom=False, sides=True):
        p = Polygon(pts)
        assert p.is_valid and p.area > 0
        if sides:
            pts = list(p.exterior.coords)
            pts = pts if p.exterior.is_ccw else pts[::-1]
            for (x, y), (u, v) in zip(pts, pts[1:]):
                self.face(m, (x, y, z), (u, v, z), (u, v, z + h), (x, y, z + h))
        if top or bottom:
            for t in triangulate(p):
                a, b, c = [(x, y, z + h) for x, y in t]
                if cross(sub(b, a), sub(c, a))[2] < 0:
                    b, c = c, b
                if top:
                    self.face(m, a, b, c)
                if bottom:
                    self.face(m, *(sub(i, (0, 0, h)) for i in (c, b, a)))

    def tube(self, m, a, b, r, n=8, r2=None, cap=False, rot=0):
        # Upright wire, inclined diagonal, or any frustum.
        if r2 is None:
            r2 = r
        axis = norm(sub(b, a))
        base = (0, 1, 0) if abs(axis[1]) < 0.95 else (1, 0, 0)
        u = norm(cross(base, axis))
        v = norm(cross(axis, u))
        for j in range(n):
            q = TAU * j / n + rot
            t = TAU * (j + 1) / n + rot
            s = add(mul(u, cos(q)), mul(v, sin(q)))
            e = add(mul(u, cos(t)), mul(v, sin(t)))
            S = add(a, mul(s, r))
            E = add(a, mul(e, r))
            s = add(b, mul(s, r2))
            e = add(b, mul(e, r2))
            if r2 < 0.0001:
                self.face(m, S, E, b)
            else:
                self.face(m, S, E, e, s)
            if cap:
                self.face(m, S, a, E)
                if r2 > 0.0001:
                    self.face(m, s, e, b)

    def cyl(self, m, x, y, z, r, h, n=18, r2=None, cap=True, rot=0):
        self.tube(m, (x, y, z), (x, y, z + h), r, n, r2, cap, rot)

    def ring(self, m, x, y, z, r, w, h, n=32, inner=True):
        for i in range(n):
            a = TAU * i / n
            b = TAU * (i + 1) / n
            A = arc(x, y, z, r, a)
            B = arc(x, y, z, r, b)
            C = arc(x, y, z + h, r, b)
            D = arc(x, y, z + h, r, a)
            ai = arc(x, y, z, r - w, a)
            bi = arc(x, y, z, r - w, b)
            ci = arc(x, y, z + h, r - w, b)
            di = arc(x, y, z + h, r - w, a)
            self.face(m, A, B, C, D)
            if inner:
                self.face(m, bi, ai, di, ci)
            self.face(m, D, C, ci, di)
            self.face(m, ai, bi, B, A)

    def loop(self, m, points, r=0.04, n=4, closed=True):
        for a, b in zip(points, points[1:] + ([points[0]] if closed else [])):
            self.tube(m, a, b, r, n)

    def ball(self, m, center, rx, ry=None, rz=None, n=12, h=6):
        x, y, z = center
        ry = ry or rx
        rz = rz or rx

        def p(a, b):
            a = a * TAU / n
            b = pi * (b / h - 0.5)
            return (x + rx * cos(a) * cos(b), y + ry * sin(a) * cos(b), z + rz * sin(b))

        for i in range(n):
            for j in range(h):
                a, b, c, d = p(i, j), p(i + 1, j), p(i + 1, j + 1), p(i, j + 1)
                if j == 0:
                    self.face(m, a, c, d)
                elif j == h - 1:
                    self.face(m, a, b, c)
                else:
                    self.face(m, a, b, c, d)

    def text(self, m, s, x, y, z, w, h, spacing=None, fname="STXINGKA.TTF", tol=0.006):
        # Static sign outlines only; no font is packaged in the game.
        for mid, c in zip(span(len(s), w if spacing is None else spacing, mid=x), s):
            if c == " ":
                continue
            for tr in glyph(c, fname, tol):
                self.tri2(m, [(mid + px * w * 0.91, z + py * h) for px, py in tr], y)

    def export(self):
        data = dict(origin=self.origin, replace=self.replace, parts=[], **self.extras)
        total = 0
        lo = np.array([1e8] * 3)
        hi = -lo
        for (name, color, paint), (vs, ns, ids) in self.mesh.items():
            v = np.asarray(vs, dtype=float).reshape(-1, 3).round(4)
            n = np.asarray(ns, dtype=float).reshape(-1, 3).round(5)
            tri = np.asarray(ids, dtype=int).reshape(-1, 3)
            assert np.isfinite(v).all() and np.isfinite(n).all()
            assert tri.min() >= 0 and tri.max() < len(v)
            q = v[tri]
            ar = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0])
            tri = tri[(ar * n[tri[:, 0]]).sum(axis=1) > 1e-7]
            if not tri.size:
                continue
            lo = np.minimum(lo, v.min(axis=0))
            hi = np.maximum(hi, v.max(axis=0))
            total += len(tri)
            part = dict(
                name=name,
                group="body",
                color=color,
                paint=paint,
                pivot=[0, 0, 0],
                v=v.ravel().tolist(),
                n=n.ravel().tolist(),
                i=tri.ravel().tolist(),
            )
            data["parts"].append(part)
        f = base / (self.slug + ".json")
        tmp = f.with_suffix(".json.tmp")
        output = json.dumps(data, ensure_ascii=False, separators=(",", ":"), allow_nan=False)
        output = re.sub(r"(?<=[0-9])\.0(?=[,\]])", "", output).replace(",-0,", ",0,")
        tmp.write_text(output, encoding="utf-8")
        tmp.replace(f)
        print(
            f"{f.name}  {len(data['parts'])} materials  {total:,} triangles  {f.stat().st_size / 1e6:.2f} MB  {lo.round(2)} .. {hi.round(2)}"
        )
        return data
