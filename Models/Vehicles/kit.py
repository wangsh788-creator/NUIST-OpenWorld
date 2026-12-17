"""Ningliu Road 219 vehicle construction kit. Right-handed metres: X right Y forward Z up."""

import math, json, os, sys, re, itertools, pathlib, functools
import numpy as np
from math import sin, cos, atan2, sqrt, pi, hypot, radians, tan
from scipy.interpolate import PchipInterpolator
from collections import defaultdict

D = pathlib.Path(__file__).resolve().parent
TAU = 2 * pi
X = np.array((1.0, 0.0, 0.0))
Y = np.array((0.0, 1.0, 0.0))
Z = np.array((0.0, 0.0, 1.0))


def ar(v):
    return np.asarray(v, dtype=float)


def unit(a):
    return a / max(np.linalg.norm(a), 1e-14)


def units(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-14)


def lin(a, b, n):
    return np.linspace(a, b, n + 1)


def mix(a, b, t):
    return a + (b - a) * t


def sat(x):
    return max(0, min(1, x))


def smooth(u):
    u = sat(u)
    return u * u * (3 - 2 * u)


def sign(v):
    return 1 if v >= 0 else -1


def interp(pts):
    points = ar(pts)
    f = PchipInterpolator(points[:, 0], points[:, 1])
    return lambda x: float(f(x))


def path(pts, n=24):
    p = ar(pts)
    s = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))))
    return PchipInterpolator(s, p)(lin(0, s[-1], n))


def arc(c, r, a0, a1, u=X, v=Z, n=16):
    u = ar(u)
    v = ar(v)
    return [ar(c) + r * (u * cos(a) + v * sin(a)) for a in lin(a0, a1, n)]


def rot(axis, angle):
    x, y, z = unit(ar(axis))
    s = sin(angle)
    c = cos(angle)
    k = 1 - c
    return ar(
        [
            [c + x * x * k, x * y * k - z * s, x * z * k + y * s],
            [y * x * k + z * s, c + y * y * k, y * z * k - x * s],
            [z * x * k - y * s, z * y * k + x * s, c + z * z * k],
        ]
    )


def frame(normal, prefer=Z):
    n = unit(ar(normal))
    v = ar(prefer)
    if abs(v @ n) > 0.95:
        v = Y if abs(n @ Y) < 0.92 else X
    a = unit(np.cross(v, n))
    b = np.cross(n, a)
    return a, b


def circle(r, n):
    a = np.arange(n) * TAU / n
    return np.stack((r * np.cos(a), r * np.sin(a)), axis=1)


def rect(a, b, r=0, k=3):
    a *= 0.5
    b *= 0.5
    if r == 0:
        return ar([[a, b], [-a, b], [-a, -b], [a, -b]])
    r = min(r, a * 0.999, b * 0.999)
    return np.vstack(
        [
            ar((x * (a - r), y * (b - r)))
            + r * ar([(cos(v), sin(v)) for v in lin(i * pi / 2, (i + 1) * pi / 2, k)])
            for i, (x, y) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1)))
        ]
    )


def signed_area(p, q=None):
    p = ar(p)
    q = p.mean(0) if q is None else q
    return np.cross(p - q, np.roll(p, -1, axis=0) - q).sum(0)


def tri_grid(n, m, wrap_v=False, wrap_u=False):
    a, b = np.meshgrid(
        np.arange(n if wrap_v else n - 1), np.arange(m if wrap_u else m - 1), indexing="ij"
    )
    p = a * m + b
    r = ((a + 1) % n) * m + b
    s = ((a + 1) % n) * m + (b + 1) % m
    t = a * m + (b + 1) % m
    return np.stack((p, t, s, p, s, r), axis=-1).reshape(-1, 3)


def captris(p):
    """Triangulate a convex or concave outline, retaining its winding in 3-D."""
    normal = signed_area(p)
    j = int(np.argmax(np.abs(normal)))
    uv = p[:, [(j + 1) % 3, (j + 2) % 3]].copy()
    uv[:, 1] *= sign(normal[j])

    def det(a, b):
        return a[..., 0] * b[..., 1] - a[..., 1] * b[..., 0]

    e = np.roll(uv, -1, axis=0) - uv
    if det(e, np.roll(e, -1, axis=0)).min() >= -1.0e-13:
        return np.array([[0, j, j + 1] for j in range(1, len(p) - 1)], dtype=np.int32)
    faces = []
    ring = list(range(len(p)))
    while len(ring) > 3:
        for i, b in enumerate(ring):
            a, c = ring[i - 1], ring[(i + 1) % len(ring)]
            A, B, C = uv[[a, b, c]]
            if det(B - A, C - A) <= 1.0e-13:
                continue
            points = uv[[k for k in ring if k not in (a, b, c)]]
            if np.any(
                (det(B - A, points - A) >= -1.0e-13)
                & (det(C - B, points - B) >= -1.0e-13)
                & (det(A - C, points - C) >= -1.0e-13)
            ):
                continue
            faces.append((a, b, c))
            ring.pop(i)
            break
        else:
            raise ValueError("Self-intersecting polygon cap")
    return np.asarray(faces + [ring], dtype=np.int32)


class Vehicle:
    def __init__(self, name, mat):
        self.name = name
        self.mat = mat.copy()
        self.group = "body"
        self.pivots = {"body": [0.0, 0.0, 0.0]}
        self.buffers = defaultdict(list)

    def select(self, name, pivot=None):
        self.group = name
        if pivot is not None:
            self.pivots[name] = list(map(float, pivot))

    def add(self, material, p, f, ref=None, flip=False, normals=None, flat=False):
        f = np.asarray(f, dtype=np.int32).reshape(-1, 3)
        if len(f) == 0:
            return
        p = ar(p).reshape(-1, 3)
        q = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
        if ref is not None and (np.sum(q, 0) @ ar(ref)) < 0:
            flip = not flip
        if flip:
            f = f[:, ::-1]
            q = -q
        good = np.sum(q * q, axis=1) > 1.5e-18
        f = f[good]
        q = q[good]
        if not len(f):
            return
        if flat:
            ns = np.repeat(units(q), 3, axis=0)
            p = p[f.reshape(-1)]
            f = np.arange(len(p), dtype=np.int32).reshape(-1, 3)
        elif normals is None:
            ns = np.zeros_like(p)
            w = units(q)
            for idx in range(3):
                k = f[:, idx]
                v = p[k]
                t = p[f[:, (idx + 1) % 3]] - v
                s = p[f[:, (idx + 2) % 3]] - v
                angle = np.arccos(np.clip((units(t) * units(s)).sum(axis=1), -1, 1))
                np.add.at(ns, k, w * angle[:, None])
            ns = units(ns)
        else:
            ns = units(ar(normals).reshape(-1, 3))
        self.buffers[(self.group, material)].append((p, f, ns))

    def grid(self, mat, p, **kw):
        p = ar(p)
        if len(p) < 2 or len(p[0]) < 2:
            return
        f = tri_grid(len(p), len(p[0]), kw.pop("wrap_v", False), kw.pop("wrap_u", False))
        self.add(mat, p, f, **kw)

    def poly(self, mat, p, ref=None, **kw):
        p = ar(p)
        self.add(mat, p, captris(p), ref=ref, **kw)

    def profile(self, mat, p, centers=True, **kw):
        p = ar(p)
        n = len(p[0])
        f = tri_grid(len(p), n, wrap_u=True)
        self.add(mat, p, f, **kw)
        if centers:
            self.poly(mat, p[0], flip=not kw.get("flip", False))
            self.poly(mat, p[-1], flip=kw.get("flip", False))

    def prism(self, mat, points, extrude, flat=True):
        p = ar(points)
        d = ar(extrude)
        if signed_area(p) @ d < 0:
            p = p[::-1]
        self.profile(mat, [p, p + d], flat=flat)

    def box(self, mat, center, size, r=0, k=2, bevel=0, basis=None):
        a, b, c = size
        if r > 0:
            bev = min(bevel, a * 0.495, b * 0.495, c * 0.495, r * 0.95)
            levels = (
                [(0, -c * 0.5), (0, c * 0.5)]
                if not bev
                else [(bev, -c * 0.5), (0, -c * 0.5 + bev), (0, c * 0.5 - bev), (bev, c * 0.5)]
            )
            p = np.asarray(
                [
                    np.c_[rect(a - 2 * j, b - 2 * j, r - j, k), np.full(4 * (k + 1), z)]
                    for j, z in levels
                ]
            )
        else:
            p = np.asarray([np.c_[rect(a, b), np.full(4, z)] for z in (-c * 0.5, c * 0.5)])
        if basis is not None:
            p = p @ ar(basis).T
        self.profile(mat, p + ar(center), flat=True)

    def cylinder(self, mat, p1, p2, r, n=12, r2=None, cap=True, smooth=True):
        p1, p2 = ar(p1), ar(p2)
        d = unit(p2 - p1)
        a, b = frame(d)
        ring = circle(1, n) @ ar([a, b])
        self.profile(
            mat,
            [p1 + r * ring, p2 + (r2 if r2 is not None else r) * ring],
            centers=cap,
            flat=not smooth,
        )

    def tube(self, mat, p, r, n=6, loop=False, prefer=None, cap=True):
        p = ar(p)
        if loop and np.linalg.norm(p[-1] - p[0]) < 1e-7:
            p = p[:-1]
        ii = np.concatenate(([True], np.linalg.norm(np.diff(p, axis=0), axis=1) > 1e-7))
        if len(p) < 2 or ii.sum() < 2:
            return
        if type(r) in (list, tuple, np.ndarray):
            r = ar(r)[ii]
        else:
            r = np.full(ii.sum(), r)
        p = p[ii]
        t = np.roll(p, -1, axis=0) - np.roll(p, 1, axis=0)
        if not loop:
            t[0] = p[1] - p[0]
            t[-1] = p[-1] - p[-2]
        t = units(t)
        c = circle(1, n)
        v = frame(t[0])[1] if prefer is None else ar(prefer)
        rings = []
        for pos, norm, radius in zip(p, t, r):
            a = unit(np.cross(v, norm))
            if not np.any(a):
                a = frame(norm)[0]
            b = np.cross(norm, a)
            v = b
            rings.append(pos + radius * (c @ ar([a, b])))
        if loop:
            self.grid(mat, rings, wrap_v=True, wrap_u=True)
        else:
            self.profile(mat, rings, centers=cap)

    def ellipsoid(self, mat, c, r, n=14, m=7, basis=None):
        circles = circle(1, n)
        p = ar([np.c_[circles * cos(z), np.full(n, sin(z))] for z in lin(-pi / 2, pi / 2, m)]) * ar(r)
        if basis is not None:
            p = p @ ar(basis).T
        self.grid(mat, ar(c) + p, wrap_u=True, normals=(p / (ar(r) ** 2)) if basis is None else None)

    def lathe(self, mat, center, axis, profile, n=28, loop=False, flat=False):
        # profile points are (length along axis, radius), increasing length along the outside
        center = ar(center)
        axis = unit(ar(axis))
        a, b = frame(axis)
        ring = circle(1, n) @ ar([a, b])
        p = ar([center + k * axis + r * ring for k, r in profile])
        # A closed profile traverses the outside in increasing axial order.
        # Open accent rings all face the viewer along the supplied axis.
        a, r = ar(profile).T
        reverse = np.sum(a * np.roll(r, -1) - r * np.roll(a, -1)) > 0 if loop else r[-1] > r[0]
        self.grid(mat, p, wrap_u=True, wrap_v=loop, flat=flat, flip=reverse)

    def out(self, path=None):
        summary = defaultdict(int)
        parts = []
        for (group, mat), meshes in self.buffers.items():
            color, paint = self.mat[mat] if isinstance(self.mat[mat], tuple) else (self.mat[mat], "")
            assert re.fullmatch("#[0-9a-fA-F]{6}", color)
            vs = []
            ns = []
            fs = []
            idx = 0
            for v, f, n in meshes:
                vs.append(v)
                fs.append(f + idx)
                ns.append(n)
                idx += len(v)
            v = np.vstack(vs)
            f = np.vstack(fs)
            n = np.vstack(ns)
            # Compact exact repeats while preserving hard normal seams.
            vn = np.concatenate((np.round(v, 5), np.round(n, 4)), axis=1)
            vn[vn == 0] = 0
            uvn, index = np.unique(vn, axis=0, return_inverse=True)
            v = uvn[:, :3]
            n = uvn[:, 3:]
            f = index.reshape(-1)[f]
            cross = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
            f = f[(cross * cross).sum(axis=1) > 1e-17]
            used, rev = np.unique(f, return_inverse=True)
            v = v[used]
            n = n[used]
            f = rev.reshape(-1, 3)
            assert np.isfinite(v).all() and np.isfinite(n).all(), (group, mat)
            c = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
            ref = n[f].mean(1)
            bad = np.sum(c * ref, axis=1) < -1e-10
            if bad.any():
                print("normal check", group, mat, bad.sum(), "of", len(f))
                f[bad] = f[bad][:, ::-1]
            zeros = np.linalg.norm(n, axis=1) < 0.5
            if zeros.any():
                for z in np.flatnonzero(zeros):
                    incident = np.flatnonzero((f == z).any(1))
                    if len(incident):
                        n[z] = unit(c[incident[0]])
            summary[group] += len(f)
            parts.append(
                dict(
                    name=group + "_" + mat,
                    group=group,
                    color=color,
                    paint=paint,
                    pivot=np.round(self.pivots[group], 5).tolist(),
                    v=v.reshape(-1).tolist(),
                    n=np.round(n, 4).reshape(-1).tolist(),
                    i=f.reshape(-1).tolist(),
                )
            )
        buf = json.dumps({"parts": parts}, separators=(",", ":"), allow_nan=False)
        if path is None:
            path = D / (self.name + ".json")
        path = pathlib.Path(path)
        tmp = path.with_suffix(".building")
        tmp.write_text(buf, encoding="ascii")
        tmp.replace(path)
        xyz = np.asarray([x for p in parts for x in p["v"]]).reshape(-1, 3)
        print(
            "SAVED",
            path.name,
            len(buf),
            "bytes",
            len(parts),
            "parts",
            sum(summary.values()),
            "triangles",
        )
        print("bounds", xyz.min(0), xyz.max(0), "counts", dict(summary))
        return parts


PALETTE = {
    "coat": ("#29757D", "coat"),
    "contour": "#183945",
    "seam": "#151C27",
    "trim": "#252B36",
    "tire": "#22262D",
    "rubber": "#353942",
    "black": "#0D1117",
    "glass": ("#203747", "glass"),
    "glasslight": ("#355063", "glass"),
    "silver": ("#CCCFD2", "metal"),
    "gun": ("#606B74", "metal"),
    "steel": ("#939FA8", "metal"),
    "white": "#F2F6FC",
    "blackplate": "#16372F",
    "plate": "#A0D8AB",
    "red": "#AD1E21",
    "amber": "#F4932A",
    "warm": "#D8B789",
    "headlight": ("#DEFAFF", "headlight"),
    "brake": ("#FF2A35", "brake"),
}
