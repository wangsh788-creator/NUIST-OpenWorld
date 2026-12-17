"""Ningliu 219 | Original articulated student meshes.
Geometry is drawn in millimetres; delivered positions and pivots are metres.
No Blender, addons, external models, or network required to generate JSON.
"""

import math
import json
import os
from pathlib import Path
from collections import OrderedDict
import numpy as np
from math import sin, cos, pi, exp, atan2, sqrt, radians

TAU = 2 * pi
V = np.asarray


def unit(v):
    v = np.array(v, dtype=float)
    return v / max(1e-13, np.linalg.norm(v))


def signpow(v, a):
    return math.copysign(abs(v) ** a, v)


def ca(v, a):
    return signpow(cos(v), a)


def sa(v, a):
    return signpow(sin(v), a)


def cross(a, b):
    return np.cross(a, b)


def rot(a):
    c, s = cos(a), sin(a)
    return np.array(((c, -s, 0), (s, c, 0), (0, 0, 1)))


def bez(pts, n=5):
    p = np.array(pts, dtype=float)
    ret = []
    for u in np.linspace(0, 1, n):
        a = p.copy()
        while len(a) > 1:
            a = (1 - u) * a[:-1] + u * a[1:]
        ret.append(a[0])
    return ret


def grad(t, a, b):
    return max(0, min(1, (t - a) / (b - a)))


def smooth(t, a, b):
    k = grad(t, a, b)
    return k * k * (3 - 2 * k)


def bell(x, s):
    return exp(-((x / s) ** 2))


def vert(x=0, y=0, z=0):
    return np.array([x, y, z], float)


def disk(p, w=1, h=1, n=12, e=0.45, z=0):
    return [V(p) + [w * sa(i * TAU / n, e), h * ca(i * TAU / n, e), z] for i in range(n)]


def flatten(rings):
    return [e for row in rings for e in row]


class Artist:
    def __init__(self, female=False):
        self.f = female
        self.sx = 0.945 if female else 1
        self.sy = 0.965 if female else 1
        self.sz = 0.937 if female else 1
        self.skin = "#eeb893" if female else "#e6a981"
        self.hair = "#302535" if female else "#251f26"
        self.basehair = "#3d303c" if female else "#2f2830"
        self.jacket = "#829f9b" if female else "#305575"
        self.pants = "#3b485e" if female else "#324051"
        self.bag = "#a74e32" if female else "#bc6130"
        self.shoes = "#e6dbca" if female else "#eee7d8"
        self.pivot = {"torso": (0, -1, 916), "head": (0, -8, 1508)}
        self.shoulder = 181 if female else 189
        self.elbow = 227 if female else 238
        self.wrist = 238 if female else 247
        for grp in ("glasses", "hair"):
            self.pivot[grp] = self.pivot["head"]
        self.pivot["bag"] = self.pivot["torso"]
        for side, k in (("L", -1), ("R", 1)):
            self.pivot["upperArm" + side] = (k * self.shoulder, -1, 1377)
            self.pivot["foreArm" + side] = (k * self.elbow, -16, 1080)
            self.pivot["thigh" + side] = (k * 93, -3, 918)
            self.pivot["shin" + side] = (k * 105, 15, 497)
            self.pivot["foot" + side] = (k * 109, 0, 94)
        self.buffers = OrderedDict()
        self.g = "torso"
        self.mat("body", self.jacket, "jacket")

    def group(self, name):
        self.g = name

    def mat(self, name, c, paint=""):
        key = (self.g, c, paint)
        if key not in self.buffers:
            self.buffers[key] = [name, [], []]
        self.buf = self.buffers[key]

    def add(self, p, f, flip=False):
        _, v, i = self.buf
        n = len(v)
        v.extend(p)
        if flip:
            i.extend((a + n, c + n, b + n) for a, b, c in f)
        else:
            i.extend((a + n, b + n, c + n) for a, b, c in f)

    def loft(self, rings, caps=True, flip=False, wrap=False):
        """Sections progress upwards or along a path. Clockwise angular order looking down its tangent."""
        n = len(rings[0])
        m = len(rings)
        if n < 3 or m < 2:
            raise ValueError((n, m))
        p = flatten(rings)
        f = []
        for r in range(m if wrap else m - 1):
            for a in range(n):
                b = (a + 1) % n
                i = n * r
                j = n * ((r + 1) % m)
                f.extend([(i + a, j + a, i + b), (i + b, j + a, j + b)])
        if caps and not wrap:
            endcaps = (True, True) if caps is True else caps
            for top in (0, 1):
                if not endcaps[top]:
                    continue
                first = (m - 1) * n * top
                cen = len(p)
                p.append(np.mean(rings[-top], axis=0))
                for a in range(n):
                    side = (first + a, first + (a + 1) % n)
                    if top:
                        side = side[::-1]
                    f.append((cen, *side))
        self.add(p, f, flip)

    def patch(self, rows, flip=False):
        # Rows advance up, columns right. Standard positive Y front.
        w = len(rows[0])
        f = []
        for r in range(len(rows) - 1):
            for k in range(w - 1):
                i = r * w + k
                j = i + w
                f.extend(((i, j, i + 1), (i + 1, j, j + 1)))
        self.add(flatten(rows), f, flip)

    def rings(self, slices, n=16, e=0.84, warp=None, caps=True):
        """Section tuple z, centre x, centre y, radius x, radius y, optional exponent."""
        out = []
        for r, sl in enumerate(slices):
            z, x, y, rx, ry = sl[:5]
            pw = sl[5] if len(sl) > 5 else e
            row = []
            for i in range(n):
                a = i * TAU / n
                p = (x + rx * sa(a, pw), y + ry * ca(a, pw), z)
                row.append(p if not warp else warp(*p, a, r))
            out.append(row)
        self.loft(out, caps=caps)

    def ell(self, center, rad, n=10, m=5, e=1, angle=0):
        c = V(center)
        size = V(rad)
        tr = rot(angle)
        rings = []
        for k in range(1, m):
            a = pi * (k / m - 0.5)
            rings.append(
                [
                    c
                    + tr
                    @ (
                        size
                        * np.array(
                            (ca(a, e) * sa(i * TAU / n, e), ca(a, e) * ca(i * TAU / n, e), sa(a, e))
                        )
                    )
                    for i in range(n)
                ]
            )
        self.loft(rings)
        self.buf[1][-2] = c - vert(z=size[2])
        self.buf[1][-1] = c + vert(z=size[2])

    def tube(self, path, r, n=6, major=None, closed=False, caps=True, ratio=1, angle=0):
        path = np.array(path, float)
        m = len(path)
        if np.ndim(r) == 0:
            r = [r] * m
        sig = np.array(major, dtype=float) if major is not None else None
        rings = []
        for i, c in enumerate(path):
            t = unit(
                path[(i + 1) % m if closed else min(i + 1, m - 1)]
                - path[(i - 1) % m if closed else max(i - 1, 0)]
            )
            if sig is None or abs(sig.dot(t)) > 0.9998:
                sig = np.eye(3)[np.argmin(np.abs(t))]
            a = unit(sig - t * t.dot(sig))
            b = cross(a, t)
            sig = a
            rx = r[i]
            ry = r[i] * ratio
            if np.ndim(r[i]) == 1:
                rx, ry = r[i]
            rings.append(
                [
                    c + rx * cos(j * TAU / n + angle) * a + ry * sin(j * TAU / n + angle) * b
                    for j in range(n)
                ]
            )
        self.loft(rings, caps=caps, wrap=closed)

    def line(self, path, r, n=5, steps=6, **kw):
        self.tube(bez(path, steps), r, n, **kw)

    def cuboid(self, center, size, yaw=0):
        c = V(center)
        s = V(size) * 0.5
        tr = rot(yaw)
        for a in range(3):
            for m in (1, -1):
                pts = []
                for x, y in [(-1, -1), (1, -1), (1, 1), (-1, 1)]:
                    off = np.zeros(3)
                    off[a] = m
                    off[(a + 1) % 3] = x
                    off[(a + 2) % 3] = y
                    pts.append(c + tr @ (s * off))
                self.add(pts, [(0, 1, 2), (2, 3, 0)], m < 0)

    def finish(self, path):
        parts = []
        for (g, c, paint), (material, verts, tri) in self.buffers.items():
            if not tri:
                continue
            scale = np.array((self.sx, self.sy, self.sz)) * 0.001
            p = np.round(np.array(verts, float) * scale, 6)
            i = np.array(tri, int)
            xyz = p[i]
            norm = np.cross(xyz[:, 1] - xyz[:, 0], xyz[:, 2] - xyz[:, 0])
            ln = np.linalg.norm(norm, axis=1)
            valid = ln > 1e-12
            norm = norm[valid] / np.sqrt(ln[valid])[:, None]
            i = i[valid]
            ns = np.zeros(p.shape)
            for k in range(3):
                np.add.at(ns, i[:, k], norm)
            good = np.linalg.norm(ns, axis=1) > 1e-15
            if not good.all():
                i = i[good[i].all(axis=1)]
                i = good.cumsum()[i] - 1
                p = p[good]
                ns = ns[good]
            ns = np.round(ns / np.linalg.norm(ns, axis=1)[:, None], 5)
            assert np.isfinite(p).all() and np.isfinite(ns).all()
            pivot = np.round(np.array(self.pivot[g]) * scale, 6).tolist()
            parts.append(
                dict(
                    name=g + "_" + material,
                    group=g,
                    color=c,
                    paint=paint,
                    pivot=pivot,
                    v=p.ravel().tolist(),
                    n=ns.ravel().tolist(),
                    i=i.ravel().tolist(),
                )
            )
        out = Path(path)
        out.with_suffix(".part").write_text(
            json.dumps(dict(parts=parts), separators=(",", ":")), encoding="utf8"
        )
        os.replace(out.with_suffix(".part"), out)
        print(
            out.name,
            len(parts),
            "parts",
            sum(len(x["i"]) // 3 for x in parts),
            "triangles",
            round(out.stat().st_size / 1e6, 3),
            "MB",
        )
        return parts
