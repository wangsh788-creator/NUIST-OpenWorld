"""Local metre-space geometry compiler for Ningliu. Runtime coordinates: X east, Y up, Z south.
Mesh layout: N219, uint32 LE json byte count, utf8 manifest (space padded to 4),
then each batch's position, normal, UV, sRGB colour bytes + tri indices. CCW fronts.
"""

import json, math, struct, random, array, itertools, functools
from pathlib import Path
from collections import defaultdict
import numpy as np
import mapbox_earcut as ear
from shapely.geometry import Polygon, MultiPolygon, LineString, Point, box
from shapely.geometry.polygon import orient
from shapely import get_parts
from math import sqrt, cos, sin, atan2, pi, hypot

ROOT = Path(__file__).resolve().parents[1]


def point(x, y, z):
    return (x, y, z)


def pair(p, h):
    return p[0], h, p[1]


def flat(p):
    return p[0], p[2]


def norm(v):
    L = sqrt(sum(x * x for x in v))
    if L < 0.00000001:
        return (0, 1, 0)
    return tuple(x / L for x in v)


def plus(a, b):
    return a[0] + b[0], a[1] + b[1], a[2] + b[2]


def sub(a, b):
    return a[0] - b[0], a[1] - b[1], a[2] - b[2]


def mul(a, s):
    return a[0] * s, a[1] * s, a[2] * s


def cross(a, b):
    return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]


def xz(x, z, yaw, u, v):
    return x + u * cos(yaw) - v * sin(yaw), z + u * sin(yaw) + v * cos(yaw)


def rings(g):
    if g.is_empty:
        return
    if g.geom_type == "Polygon":
        if g.area > 0.002:
            yield g
    elif hasattr(g, "geoms"):
        for i in g.geoms:
            yield from rings(i)


def lines(g):
    if g.is_empty:
        return
    if g.geom_type in ("LineString", "LinearRing"):
        if g.length > 0.01:
            yield g
    elif hasattr(g, "geoms"):
        for i in g.geoms:
            yield from lines(i)


@functools.lru_cache(256)
def rgb(c):
    if isinstance(c, str):
        c = int(c.strip("#"), 16)
    if isinstance(c, int):
        return c >> 16 & 255, c >> 8 & 255, c & 255, 255
    return (*c, 255) if len(c) == 3 else c


def tint(c, v):
    return tuple(max(0, min(255, round(i * v))) for i in rgb(c)[:3])


class Batch:
    __slots__ = "p", "n", "u", "c", "i"

    def __init__(self):
        self.p = array.array("f")
        self.n = array.array("f")
        self.u = array.array("f")
        self.c = bytearray()
        self.i = array.array("I")

    def vert(self, v, n, u, c):
        self.p.extend(v)
        self.n.extend(n)
        self.u.extend(u)
        self.c.extend(rgb(c))

    def quad(self, a, b, c, d, col, uv=None, n=None, shade=None):
        if not n:
            n = norm(cross(sub(b, a), sub(c, a)))
        k = len(self.p) // 3
        self.p.extend((*a, *b, *c, *d))
        self.n.extend(n * 4)
        self.u.extend(uv if uv != None else (0, 0, 1, 0, 1, 1, 0, 1))
        if shade:
            self.c.extend(sum((rgb(s) for s in shade), ()))
        else:
            self.c.extend(rgb(col) * 4)
        self.i.extend((k, k + 1, k + 2, k, k + 2, k + 3))

    def tri(self, a, b, c, col, uv=None, n=None):
        if n is None:
            n = norm(cross(sub(b, a), sub(c, a)))
        k = len(self.p) // 3
        self.p.extend((*a, *b, *c))
        self.n.extend(n * 3)
        self.c.extend(rgb(col) * 3)
        self.u.extend(uv or (0, 0, 1, 0, 0, 1))
        self.i.extend((k, k + 1, k + 2))

    def cube(self, x, y, z, w, h, d, col, yaw=0, base=False, cap=True):
        a, b = w * 0.5, d * 0.5
        yp = y + h * 0.5
        ym = y - h * 0.5
        u = cos(yaw)
        v = sin(yaw)
        p = (
            (x - a * u + b * v, z - a * v - b * u),
            (x + a * u + b * v, z + a * v - b * u),
            (x + a * u - b * v, z + a * v + b * u),
            (x - a * u - b * v, z - a * v + b * u),
        )
        bot = [(px, ym, pz) for px, pz in p]
        top = [(px, yp, pz) for px, pz in p]
        if cap:
            self.quad(*reversed(top), col)
        if base:
            self.quad(*bot, tint(col, 0.74))
        for j in range(4):
            self.quad(
                bot[j],
                top[j],
                top[(j + 1) % 4],
                bot[(j + 1) % 4],
                col,
                (0, 0, 0, h, w if j % 2 == 0 else d, h, w if j % 2 == 0 else d, 0),
            )

    def rod(self, a, b, r, col, rb=None, sides=8, cap=True):
        if rb is None:
            rb = r
        ax = norm(sub(b, a))
        tx = norm(cross(ax, (1, 0, 0) if abs(ax[0]) < 0.9 else (0, 0, 1)))
        tz = cross(ax, tx)
        k = len(self.p) // 3
        for j in range(sides + 1):
            t = j * 2 * pi / sides
            u = plus(mul(tx, cos(t)), mul(tz, sin(t)))
            self.vert(plus(a, mul(u, r)), u, (j / sides, 0), col)
            self.vert(plus(b, mul(u, rb)), u, (j / sides, 1), col)
            if j < sides:
                l = k + j * 2
                self.i.extend((l, l + 2, l + 3, l, l + 3, l + 1))
        if cap:
            for j in range(1, sides - 1):
                l = k + j * 2
                self.i.extend((k, l + 2, l, k + 1, l + 1, l + 3))

    def stroke(self, p, h, w, col):
        for a, b in zip(p, p[1:]):
            dx = b[0] - a[0]
            dz = b[1] - a[1]
            l = hypot(dx, dz)
            if l < 0.0001:
                continue
            x = -dz * 0.5 * w / l
            z = dx * 0.5 * w / l
            self.quad(
                (a[0] - x, h, a[1] - z),
                (a[0] + x, h, a[1] + z),
                (b[0] + x, h, b[1] + z),
                (b[0] - x, h, b[1] - z),
                col,
            )

    def floor(self, poly, h=0, col=0xFFFFFF, scale=6, fn=None):
        for g in rings(poly):
            ps = []
            ends = []
            for ring in [g.exterior, *g.interiors]:
                ps.extend(list(ring.coords)[:-1])
                ends.append(len(ps))
            if len(ps) < 3:
                continue
            vs = np.asarray(ps, dtype=np.float64)
            ix = ear.triangulate_float64(vs, np.asarray(ends, dtype=np.uint32))
            # earcut produces positive signed XZ, top faces need the opposite winding
            k = len(self.p) // 3
            for x, z in ps:
                y = h if fn is None else h + fn(x, z)
                self.vert((x, y, z), (0, 1, 0), (x / scale, -z / scale), col)
            self.i.frombytes((ix[::-1] + np.uint32(k)).tobytes())

    def walls(self, g, bottom, top, col, step=4, rows=1, shade=None, randomize=False):
        for poly in rings(g):
            poly = orient(poly, sign=1.0)
            for r in [poly.exterior, *poly.interiors]:
                co = list(r.coords)
                for a, b in zip(co, co[1:]):
                    w = hypot(b[0] - a[0], b[1] - a[1])
                    n = max(1, round(w / step))
                    if w < 0.02:
                        continue
                    off = (int(a[0] * 101.7) % 12) / 4 if randomize else 0
                    self.quad(
                        pair(a, bottom),
                        pair(a, top),
                        pair(b, top),
                        pair(b, bottom),
                        col,
                        (off, 0, off, rows, n + off, rows, n + off, 0),
                        shade=shade,
                    )


def _share_vertices(batch):
    """Keep the first occurrence of each 36-byte vertex and preserve face order."""
    fields = [
        np.frombuffer(a, "<u4").reshape(-1, width)
        for a, width in zip((batch.p, batch.n, batch.u, batch.c), (3, 3, 2, 1))
    ]
    keys = np.column_stack(fields).view("V36").ravel()
    _, first, inverse = np.unique(keys, return_index=True, return_inverse=True)
    if len(first) == len(keys):
        return batch
    order = np.argsort(first)
    ids = np.empty(len(order), dtype="<u4")
    ids[order] = np.arange(len(order), dtype="<u4")
    kept = first[order]
    result = Batch()
    for dst, src in zip((result.p, result.n, result.u), fields):
        dst.frombytes(src[kept].tobytes())
    result.c.extend(fields[3][kept].tobytes())
    old = np.frombuffer(batch.i, dtype="<u4")
    result.i.frombytes(ids[inverse.ravel()[old]].tobytes())
    return result


class MapPack:
    def __init__(self):
        self.batches = defaultdict(Batch)
        self.meta = {}
        self.pivots = {}
        self.instances = defaultdict(list)
        self.defs = set()

    def batch(self, mat="solid", group="world", tile="", paint="", lod=0):
        return self.batches[(group, mat, tile, paint, lod)]

    def at(self, x, z, mat="solid", lod=0, group="world"):
        return self.batch(mat, group, f"{int(x // 220)},{int(z // 220)}", lod=lod)

    def prefab(self, group, mat="solid", lod=0):
        self.defs.add(group)
        return self.batch(mat, group, "", "", lod)

    def place(self, group, x, y, z, yaw=0, s=1, sy=None, sz=None, col=0xFFFFFF):
        self.instances[group].append(
            [
                round(x, 3),
                round(y, 3),
                round(z, 3),
                round(yaw, 4),
                round(s, 3),
                round(sy if sy is not None else s, 3),
                round(sz if sz is not None else s, 3),
                *rgb(col)[:3],
            ]
        )

    def addmodel(self, src, mode="static", dx=0, dy=0, dz=0):
        import json

        if isinstance(src, (str, Path)):
            src = json.loads(Path(src).read_text(encoding="utf8"))

        def reorient(data):
            ar = np.asarray(data, dtype=np.float32).reshape(-1, 3)[:, [0, 2, 1]].copy()
            ar[:, 2] *= -1
            return ar

        for p in src["parts"]:
            mat = "solid"
            paint = p.get("paint", "")
            group = p.get("group", "body")
            if paint in ["glass", "metal", "glow", "light", "headlight", "brake"]:
                mat = paint
            if mode == "static":
                group = "world"
                paint = ""
                if mat == "glass":
                    mat = "window"
            v = reorient(p["v"])
            n = reorient(p["n"])
            if not len(v):
                continue
            if mode != "static":
                pivot = reorient(p.get("pivot", [0, 0, 0]))[0]
                self.pivots[group] = [round(float(s), 5) for s in pivot]
                v -= pivot
            else:
                v += np.array([dx, dy, dz], dtype=np.float32)
            b = self.batch(
                mat,
                group,
                (str(int(dx // 220)) + "," + str(int(dz // 220))) if mode == "static" else "",
                paint,
            )
            k = len(b.p) // 3
            b.p.frombytes(v.tobytes())
            b.n.frombytes(n.tobytes())
            b.i.frombytes((np.asarray(p["i"], dtype=np.uint32) + np.uint32(k)).tobytes())
            b.c.extend(bytes(rgb(p.get("color", "#ffffff"))) * len(v))
            b.u.frombytes(bytes(8 * len(v)))

    def save(self, path, *, share_static_vertices=False):
        specs = []
        payload = []
        off = 0
        count = 0
        for (group, mat, tile, paint, lod), b in self.batches.items():
            if not b.i:
                continue
            n = len(b.p) // 3
            count += len(b.i) // 3
            assert len(b.c) == 4 * n and len(b.u) == 2 * n and len(b.n) == len(b.p) and max(b.i) < n
            # Dynamic windows address complete quads by vertex ID. Only share
            # exact matches in static, indexed world batches, never across tiles.
            if share_static_vertices and group == "world" and mat in ("solid", "metal", "glow"):
                b = _share_vertices(b)
                n = len(b.p) // 3
            pos = np.frombuffer(b.p, dtype=np.float32).reshape(-1, 3)
            assert np.isfinite(pos).all() and np.isfinite(np.frombuffer(b.n, dtype=np.float32)).all()
            bounds = [round(float(x), 2) for x in (*pos.min(axis=0), *pos.max(axis=0))]
            specs.append(
                dict(
                    group=group,
                    mat=mat,
                    tile=tile,
                    paint=paint,
                    lod=lod,
                    offset=off,
                    count=n,
                    numIdx=len(b.i),
                    bounds=bounds,
                )
            )
            for a in [b.p, b.n, b.u, b.c, b.i]:
                payload.append(a)
                off += len(a) * (1 if isinstance(a, bytearray) else a.itemsize)
        manifest = dict(
            version=1,
            batches=specs,
            pivots=self.pivots,
            instances=self.instances,
            prototypes=sorted(self.defs),
            extra=self.meta,
        )
        data = json.dumps(manifest, separators=(",", ":"), ensure_ascii=False, allow_nan=False).encode(
            "utf8"
        )
        data += b" " * ((-len(data)) % 4)
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "wb") as f:
            f.write(b"N219")
            f.write(struct.pack("<I", len(data)))
            f.write(data)
            for a in payload:
                f.write(a)
        print(
            f"{path.name}: {count:,} triangles, {len(specs)} batches, {sum(map(len, self.instances.values()))} instances, {path.stat().st_size / 1e6:.2f} MB",
            flush=True,
        )
