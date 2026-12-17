"""Regression tests for the S8 mesh pack, car fit and double-direction egress."""

from source_map import ROOT
from geometry import xz
from metro import PLATFORM, EDGE, ASSETS, lengths, rounded
from shapely import STRtree
from shapely.geometry import Polygon, LineString, Point
from collections import Counter
import json, math
import numpy as np


def pose(s, u, v):
    return xz(s["x"], s["z"], s["yaw"], u, v)


def check_binary(path):
    raw = path.read_bytes()
    assert raw[:4] == b"N219"
    n = int.from_bytes(raw[4:8], "little")
    j = json.loads(raw[8 : 8 + n])
    base = 8 + n
    offset = 0
    count = 0
    total = 0
    for a in j["batches"]:
        ct = a["count"]
        num = a["numIdx"]
        assert a["offset"] == offset
        pos = np.frombuffer(raw, dtype="<f4", count=ct * 3, offset=base + offset).reshape(-1, 3)
        ns = np.frombuffer(raw, dtype="<f4", count=ct * 3, offset=base + offset + ct * 12).reshape(
            -1, 3
        )
        ix = np.frombuffer(raw, dtype="<u4", count=num, offset=base + offset + ct * 36).reshape(-1, 3)
        assert np.isfinite(pos).all() and np.isfinite(ns).all()
        assert np.min(ix) >= 0 and np.max(ix) < ct
        assert np.all(np.abs(np.linalg.norm(ns, axis=1) - 1) < 0.002)
        fp = pos[ix]
        face = np.cross(fp[:, 1] - fp[:, 0], fp[:, 2] - fp[:, 0])
        valid = np.linalg.norm(face, axis=1) > 0.00000001
        assert valid.all(), (a["group"], a["mat"], np.sum(~valid))
        normal = ns[ix].mean(axis=1)
        bad = np.einsum("ij,ij->i", face, normal) < -1e-6
        count += np.sum(bad)
        total += len(ix)
        offset += 36 * ct + 4 * num
    assert offset + base == len(raw)
    assert count == 0, (count, total)
    print("Binary coverage:", total, "faces, all finite, front orientation and index checks passed.")


class WalkTest:
    def __init__(self, D, C):
        self.D = D
        self.F = np.asarray(D["floors"])
        self.A = self.F[:, 0:2].copy()
        self.B = self.F[:, 3:5].copy()
        v = self.B - self.A
        self.L = np.linalg.norm(v, axis=1)
        assert self.L.min() > 0.001
        self.U = (v.T / self.L).T
        self.V = self.U[:, [1, 0]].copy()
        self.V[:, 1] *= -1
        boxes = []
        for key, db in (("transit", D), ("city", C)):
            boxes.extend(
                (Polygon(pts), top, bottom, key + str(k))
                for k, (pts, top, bottom) in enumerate(db["obstacles"])
            )
            boxes.extend(
                (Point(x, z).buffer(r), top, bottom, key + "Pole" + str(k))
                for k, (x, z, r, top, bottom) in enumerate(db["circles"])
            )
        boxes.extend((Point(x, z).buffer(r), 5, 0, "tree") for x, z, r in C["trees"])
        boxes.extend((Point(x, z).buffer(0.137), 7.6, 0, "lamp") for x, z, ang, scale in C["lamps"])
        boxes.extend(
            (Polygon(pts), top, 0, "city" + str(k)) for name, top, pts, k, act in C["buildings"]
        )
        self.BOX = boxes
        self.tree = STRtree([k[0] for k in boxes])

    def ground(self, pt, oldH):
        v = pt - self.A
        a = np.einsum("ij,ij->i", v, self.U)
        b = np.abs(np.einsum("ij,ij->i", v, self.V))
        h = self.F[:, 2] + (self.F[:, 5] - self.F[:, 2]) * np.clip(a / self.L, 0, 1)
        inside = (
            (a >= -0.15) & (a <= self.L + 0.15) & (b <= self.F[:, 6] / 2 + 0.03) & (h <= oldH + 0.28)
        )
        return h[inside].max() if inside.any() else 0.055

    def walk(self, key, pts, r=0.362, ht=1.855):
        errs = []
        hh = pts[0][2]
        count = 0
        closest = 50
        for start, end in zip(pts, pts[1:]):
            n = max(1, math.ceil(math.dist(start, end) / 0.10))
            for frame in range(n + 1):
                p = np.array(start) + (np.array(end) - np.array(start)) * frame / n
                pt = Point(*p[:2])
                h = self.ground(p[:2], hh)
                if abs(h - p[2]) > 0.105 or abs(h - hh) > 0.16:
                    errs.append(("floor", rounded(p), round(h, 2), round(hh, 2)))
                hh = h
                for k in self.tree.query(pt.buffer(r + 1.2)):
                    poly, top, bottom, label = self.BOX[k]
                    if hh + 0.048 >= top or hh + ht <= bottom:
                        continue
                    d = poly.distance(pt)
                    closest = min(d, closest)
                    if d < r - 0.002:
                        errs.append((label, rounded(p), round(d, 3)))
                count += 1
        print("%s: %s samples, min clearance %.3fm" % (key, count, closest))
        if errs:
            print(Counter(e[0] for e in errs), errs[:4])
        return len(errs)

    def drive(self, key, pts, r=0.94, half=2.31, height=1.45):
        """Sweep the same five-circle chassis model as Movement.cpp in both directions.

        This is a geometric check of straight runs, not a simulated driver.
        """
        f = np.asarray(pts[-1][:2]) - np.asarray(pts[0][:2])
        f = f / np.linalg.norm(f)
        errs = []
        ct = 0
        for a, b in zip(pts, pts[1:]):
            n = math.ceil(math.dist(a, b) / 0.09)
            for j in range(n + 1):
                xyz = np.array(a) + (np.array(b) - np.array(a)) * j / n
                h = xyz[2]
                for k in (-1, -0.5, 0, 0.5, 1):
                    pt = Point(*(xyz[:2] + k * (half - r) * f))
                    for ob in self.tree.query(pt.buffer(r + 0.05)):
                        poly, top, bottom, label = self.BOX[ob]
                        if h + 0.048 >= top or h + height <= bottom:
                            continue
                        if poly.distance(pt) < r - 0.003:
                            errs.append((label, rounded(xyz)))
                    ct += 1
        print("%s: %d chassis samples, %d contacts" % (key, ct, len(errs)))
        if errs:
            print(Counter(t[0] for t in errs), errs[:2])
        return len(errs)


def main():
    check_binary(ASSETS / "transit.bin")
    D = json.loads((ASSETS / "transit.json").read_text(encoding="utf8"))
    C = json.loads((ASSETS / "campus.json").read_text(encoding="utf8"))
    assert D["railY"] == round(PLATFORM - 1.10, 2)
    track = LineString(D["route"])
    chain = lengths(D["route"])
    assert chain[0] == 0 and min(np.diff(chain)) > 0
    for s in D["stations"]:
        assert abs(track.project(Point(s["x"], s["z"])) - s["distance"]) < 0.001
        assert (
            max(
                math.dist(track.interpolate(s["distance"] + j).coords[0], pose(s, 0, -j))
                for j in range(-48, 49)
            )
            < 0.001
        )
    train = json.loads((ROOT / "Models/Metro/car.json").read_text(encoding="utf8"))
    vs = np.vstack([np.array(t["v"]).reshape(-1, 3) for t in train["parts"]])
    assert abs(vs[:, 2].min() + 1.1) < 1e-4
    assert 0.05 < EDGE - abs(vs[:, 0]).max() < 0.15
    print("Train stop alignment and physical profile passed.")
    errors = 0
    test = WalkTest(D, C)
    for i, a in enumerate(D["access"]):
        for k in ["north", "south"]:
            for e in ["west", "east"]:
                seq = a[k] + a[e]
                key = str(i) + " " + k + " " + e
                errors += test.walk(key, seq)
                errors += test.walk(key + " reverse", seq[::-1])
        errors += test.walk(str(i) + " transfer", a["north"] + a["south"][::-1])
        for side in ["north", "south"]:
            errors += test.drive(str(i) + " " + side, a[side][2:])
        for side in ["east", "west"]:
            errors += test.drive(str(i) + " " + side, a[side][2:])
    # The station has a sedan and a scooter. Also sweep the former bus lane
    # for clearance only. Live shuttle starts and boundaries use test_shuttle.cpp.
    departures = [
        ("sedan", -1180.6, 479.28, -1.4011, 0.94, 2.31, 1.45),
        ("scooter", -1175.4, 465.06, -1.618, 0.34, 0.87, 1.74),
        ("former lane (clearance only)", -1195.25, 469.91, -1.4011, 0.99, 2.91, 2.76),
    ]
    for model, x, z, yaw, radius, half, height in departures:
        end = (x + 42 * math.sin(yaw), z - 42 * math.cos(yaw), 0.055)
        errors += test.drive("exit 2 " + model, [(x, z, 0.055), end], radius, half, height)
    for k in ("walk", "returnWalk", "xieWalk", "xieReturnWalk"):
        assert len(D[k]) > 8 and abs(D[k][-1][2]) < 0.1
    assert errors == 0, errors


if __name__ == "__main__":
    main()
