"""Shared construction details for buildings surveyed on the school map.

The local axes are right and away from the main elevation, with +v south
at zero yaw. All distances and levels in this file are metres.
"""

from math import dist, hypot
from shapely.geometry import Polygon, Point, LineString
from shapely.ops import unary_union
from shapely import contains_xy, prepare, STRtree

from geometry import xz, pair
from campus import rectangle


def contour(shape):
    return [[round(x, 4), round(z, 4)] for x, z in list(shape.exterior.coords)[:-1]]


def contact(shape, low, high):
    if high <= low or not shape.is_valid or shape.area < 0.0001:
        raise ValueError(f"Invalid building collision {shape.bounds}, {low}..{high}")
    return [contour(shape), round(high, 4), round(low, 4)]


class Frame:
    def __init__(self, pack, data, x, z, yaw):
        self.pack, self.data = pack, data
        self.x, self.z, self.yaw = x, z, yaw
        self.physical = []
        self.footprints = []
        self.parts = {}
        self.paths = []

    def xy(self, u, v):
        return xz(self.x, self.z, self.yaw, u, v)

    def pos(self, u, v, h):
        return pair(self.xy(u, v), h)

    def rect(self, u, v, w, d, a=0.0):
        return rectangle(*self.xy(u, v), w, d, self.yaw + a)

    def polygon(self, coords):
        return Polygon([self.xy(u, v) for u, v in coords])

    def batch(self, kind="solid"):
        if kind not in self.parts:
            self.parts[kind] = self.pack.at(self.x, self.z, kind)
        return self.parts[kind]

    def box(self, u, v, w, d, bottom, top, color, kind="solid", *, a=0.0, block=False):
        self.batch(kind).cube(
            *self.pos(u, v, (bottom + top) * 0.5), w, top - bottom, d, color, self.yaw + a, True
        )
        if block:
            self.barrier(u, v, w, d, bottom, top, a)

    def quad(self, a, b, c, d, color, kind="solid"):
        self.batch(kind).quad(*(self.pos(*p) for p in [a, b, c, d]), color)

    def line(self, a, b, radius, color, kind="metal", *, sides=6):
        self.batch(kind).rod(self.pos(*a), self.pos(*b), radius, color, sides=sides, cap=False)

    def barrier(self, u, v, w, d, bottom, top, a=0.0, *, footprint=False):
        poly = self.rect(u, v, w, d, a)
        self.physical.append(contact(poly, bottom, top))
        if footprint:
            self.footprints.append(poly)

    def mass(self, u, v, w, d, bottom, top, color, *, a=0.0):
        self.box(u, v, w, d, bottom, top, color, a=a)
        self.barrier(u, v, w, d, bottom, top, a, footprint=True)

    def site(self, u, v, a=0.0):
        return Frame(self.pack, self.data, *self.xy(u, v), self.yaw + a)

    def wing(self, u, v, a=0.0):
        other = self.site(u, v, a)
        other.physical = self.physical
        other.footprints = self.footprints
        other.paths = self.paths
        return other

    def slab(self, u, v, w, d, y=0.076, color=0xD3D0C5, material="slabs"):
        self.batch(material).floor(self.rect(u, v, w, d), y, color, 5.0)

    def path(self, key, points, width, *, height=0.086, color=0xCDCBC2, material="slabs"):
        coords = [self.xy(u, v) for u, v in points]
        path = LineString(coords).buffer(width / 2, cap_style="flat", join_style="round")
        self.batch(material).floor(path, height, color, 5.0)
        self.data.setdefault("landmarkPaths", []).append(
            [width, "", "footway", [[round(x, 3), round(z, 3)] for x, z in coords], key]
        )
        self.paths.append(path)
        return path

    def sign(self, name, u, v, y, w, h, a=0.0, sub=""):
        x, z = self.xy(u, v)
        self.data["signs"].append(
            [name, round(x, 3), y, round(z, 3), w, h, round(self.yaw + a, 5), "campus", sub]
        )

    def tree(self, u, v, base, yaw, width, height, color=0xFFFFFF):
        x, z = self.xy(u, v)
        self.pack.place("osmanthus", x, base, z, yaw, width, height, width, color)
        self.data.setdefault("surveyTrees", []).append(
            [round(x, 3), round(z, 3), round(width * 0.15, 3), round(base + 3.65 * height, 3), 0.0]
        )

    def pin(self, name, u, v, a=0.0, kind="building"):
        x, z = self.xy(u, v)
        rows = self.data["pois"]
        new = [name, round(x, 2), round(z, 2), kind, round(self.yaw + a, 4)]
        for row in rows:
            if row[0] == name:
                row[:] = new
                return
        rows.append(new)

    def pane(self, u, v, w, bottom, top, glass=0x386384, *, split=True, bars=1, metal=0xD6DEDF, deep=False):
        """The outer face is +v. Keep a dark reveal and a projecting sill."""
        e = w * 0.5
        if deep:
            self.box(u, v + 0.031, w + 0.2, 0.082, bottom - 0.095, top + 0.10, 0x25323C)
        v += 0.079 if deep else 0.020
        self.quad((u - e, v, bottom), (u + e, v, bottom), (u + e, v, top), (u - e, v, top), glass, "window")
        self.box(u, v + 0.011, w + 0.20, 0.141, bottom - 0.105, bottom + 0.026, metal)
        if split:
            self.box(u, v + 0.019, w, 0.06, top - 0.52, top - 0.464, metal, "metal")
        for k in range(bars):
            self.box(u - e + w * (k + 1) / (bars + 1), v + 0.012, 0.067, 0.066, bottom, top, metal, "metal")

    def door(self, u, v, name, *, width=5.0, y=0.09, sub="", tall=3.15):
        self.box(u, v + 0.078, width + 0.4, 0.226, y, tall + 0.51, 0x293848)
        for side in [-1, 1]:
            self.pane(
                u + side * width * 0.25,
                v + 0.179,
                width * 0.49,
                y + 0.085,
                tall + 0.38,
                0x29516C,
                split=True,
                bars=1,
            )
            self.box(u + side * 0.134, v + 0.296, 0.057, 0.068, y + 0.8, y + 1.68, 0xD9C299, "metal")
            self.box(u + side * (width * 0.5 + 0.23), v + 0.21, 0.28, 0.43, y, tall + 0.66, 0xC5BBAA)
            self.barrier(u + side * (width * 0.5 + 0.23), v + 0.21, 0.28, 0.43, -0.1, tall + 0.66)
        self.box(u, v + 1.03, width + 2.4, 2.5, tall + 0.51, tall + 0.76, 0x64727A, "metal", block=True)
        self.box(u, v + 2.213, width + 0.64, 0.19, tall + 0.69, tall + 1.70, 0x213E55)
        self.sign(name, u, v + 2.316, tall + 1.195, width + 0.52, 0.971, sub=sub)
        self.slab(u, v + 1.77, width + 2.2, 3.5, 0.089)
        self.pin(name, u, v + 3.65)

    def register(self, code, name, height, slots=(), *, plan=None):
        # Old solids have fixed positions in saves. New volumes are added at
        # the end of the contact list, even when they replace several wings.
        records = self.data["buildings"]
        old = next((row for row in records if row[3] == code), None)
        if plan is None:
            plan = unary_union(self.footprints)
            if plan.geom_type != "Polygon":
                plan = plan.convex_hull
        entry = [name, round(height, 2), contour(plan), code, 1]
        self.data.setdefault("surveyPlans", {})[code] = [contour(f) for f in self.footprints]
        extra = self.data.setdefault("siteSolids", [])
        parts = list(self.physical)
        if old:
            old[:] = entry
            self.data.setdefault("buildingCores", {})[code] = parts.pop(0)
            for index in slots:
                self.data["facadeSolids"][index] = parts.pop(0)
        else:
            records.append(entry)
            self.data["noCollision"].append(code)
        extra.extend(parts)
        return plan


def move_fixtures(pack, data, clear, mask, areas, label):
    """Keep IDs, species and sizes. Move only fixtures conflicting with new work."""
    from central_detail import clear_items
    from collections import defaultdict

    clear_items(pack, clear.buffer(0.15))
    prepare(clear)
    moved, index = [], defaultdict(list)
    others = []
    for kind in ["trees", "lamps"]:
        for item in data[kind]:
            if contains_xy(clear, item[0], item[1]):
                moved.append((kind, item))
            else:
                others.append(Point(item[0], item[1]))
    if not moved:
        return
    for species in ["plane0", "plane1", "osmanthus", "planeLanjiang0", "planeLanjiang1", "lamp"]:
        for row in pack.instances.get(species, ()):
            index[round(row[0]), round(row[2])].append((species, row))
    protected = STRtree(others)
    taken = []
    prepare(mask)
    for kind, item in sorted(moved, key=lambda t: t[0]):
        x, z = item[:2]
        candidates = []
        for i in range(round(x) - 1, round(x) + 2):
            for j in range(round(z) - 1, round(z) + 2):
                candidates.extend(
                    r
                    for k, r in index[i, j]
                    if (k == "lamp") == (kind == "lamps") and dist((x, z), (r[0], r[2])) < 0.023
                )
        if len(candidates) != 1:
            raise ValueError((label, kind, item, len(candidates)))
        inst = candidates[0]
        for xx, zz in sorted(areas, key=lambda p: (p[0] - x) ** 2 + (p[1] - z) ** 2):
            if contains_xy(mask, xx, zz):
                continue
            p = Point(xx, zz)
            if len(protected.query(p, predicate="dwithin", distance=1.95)):
                continue
            if any(hypot(u - xx, v - zz) < 2.10 for u, v in taken):
                continue
            inst[0], inst[2] = round(xx, 3), round(zz, 3)
            item[:2] = [round(xx, 2), round(zz, 2)]
            taken.append((xx, zz))
            break
        else:
            raise ValueError(f"No verge found for {label} {item}")
    print(label, len(taken), "fixtures on new verges")
