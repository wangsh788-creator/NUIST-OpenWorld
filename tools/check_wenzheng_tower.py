"""Read-only checks for the skyline behind the Wenzheng lawn in a baked map."""

import json
from math import dist
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))
import numpy as np
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

from central_detail import shape, xy
import wenzheng_tower as tower


def clearance(data, f):
    extent = shape(f, -38.0, 38.0, -10.0, 9.0)
    contacts = [
        (g, top, low) for ring, top, low in data["siteSolids"] if extent.covers(g := Polygon(ring))
    ]
    assert len(contacts) == 18 and all(g.is_valid for g, _, _ in contacts)
    canopies = [g for g, top, low in contacts if 3.1 < low < top < 3.5]
    body = unary_union([g for g, top, low in contacts if low < 1.0 and top >= tower.ROOF])
    # Independent five-decimal rounding of abutting contacts can leave micron gaps.
    assert body.geom_type == "Polygon" and not body.buffer(0.0001).interiors
    frontage = shape(f, -tower.HALF + 0.01, tower.HALF - 0.01, -tower.DEPTH, tower.DEPTH - 0.2)
    assert body.buffer(0.0001).covers(frontage)
    assert len(canopies) == 4
    for j in range(4):
        # Standing directly beneath a porch must leave the player clear of the wall.
        point = Point(xy(f, (j - 1.5) * tower.HALF / 2, -tower.DEPTH - 2.0))
        assert any(g.contains(point) for g in canopies) and body.distance(point) > 0.65
    road = min(
        body.distance(LineString(p).buffer(w / 2))
        for w, _, _, p, _ in data["roads"]
        if LineString(p).distance(extent) < 45.0
    )
    records = data["buildings"]
    labelled = [Polygon(p) for n,_,p,k,_ in records if k=="school-10174" and n=="人才公寓22栋"]
    assert len(labelled)==1 and labelled[0].symmetric_difference(body).area<.1
    assert "school-10174" in data["noCollision"]
    building, key = min((body.distance(Polygon(p)), key) for _, _, p, key, _ in records if key!="school-10174")
    tree = min(body.distance(Point(row[:2])) - row[2] for row in data["trees"])
    assert road > 11.0 and key == "862952698" and building > 14.0 and tree > 2.4
    print(
        f"Wenzheng tower: {len(contacts)} contacts, clearance in m "
        f"road {road:.2f}, dining hall {building:.2f}, trunks {tree:.2f}."
    )


def geometry(path, data, f):
    tile = ",".join(str(int(v // 220)) for v in f.tile)
    with path.open("rb") as stream:
        assert stream.read(4) == b"N219"
        index = json.loads(stream.read(int.from_bytes(stream.read(4), "little")))
        base = stream.tell()

        def local(mat):
            (batch,) = [
                b
                for b in index["batches"]
                if b["group"] == "world" and b["tile"] == tile and b["mat"] == mat and not b["lod"]
            ]
            stream.seek(base + batch["offset"])
            xyz = np.frombuffer(stream.read(batch["count"] * 12), "<f4").reshape(-1, 3)
            x, y, z = xyz.T
            u = (x - f.x) * f.c - (z - f.z) * f.s
            d = (x - f.x) * f.s + (z - f.z) * f.c
            return batch, u, y, d

        # Other buildings in this tile can have triangular glazing. Check only
        # this building's indexed quads, including the diagonal of each pane.
        batch, u, y, d = local("window")
        inside = (abs(u) < tower.HALF + 1.0) & (abs(d) < tower.DEPTH + 1.6)
        panes = np.flatnonzero(inside).reshape(-1, 4)
        stream.seek(base + batch["offset"] + 36 * batch["count"])
        tri = np.frombuffer(stream.read(batch["numIdx"] * 4), "<u4").reshape(-1, 3)
        actual = tri[inside[tri].all(axis=1)].reshape(-1, 6)
        assert np.array_equal(actual, panes[:, [0, 1, 2, 0, 2, 3]])
        level = np.floor((y[panes].mean(axis=1) - tower.START) / tower.PITCH).astype(int)
        per_floor = np.bincount(level)
        assert len(panes) == 613 and len(per_floor) == 18 and per_floor.min() >= 28
        assert np.count_nonzero(u[panes[:, 0]] > tower.HALF) == 28

        # Both edges of the top slab must reach the wall behind the balcony recesses.
        _, u, y, d = local("solid")
        slab = (abs(y - tower.ROOF - 0.016) < 0.001) & (abs(u) < tower.HALF + 0.01) & (abs(d) < 7.5)
        for side in (-1, 1):
            edge = d[slab & (abs(u - side * tower.HALF) < 0.002)]
            assert edge.min() <= -tower.DEPTH + 0.005 and edge.max() >= tower.DEPTH - 1.24

    for group, offset in [("plane0", -5.28), ("osmanthus", 4.25)]:
        dest = xy(f, -39.07, offset)
        assert sum(dist(r[:2], dest) < 0.014 for r in data["trees"]) == 1
        assert sum(dist((r[0], r[2]), dest) < 0.014 for r in index["instances"][group]) == 1
    print("Wenzheng tower: 18 floors, 613 lit panes, complete top slab, two replanted trees.")


def audit(directory):
    data = json.loads((directory / "campus.json").read_bytes())
    f = tower.frame(None)
    clearance(data, f)
    geometry(directory / "terrain.bin", data, f)


if __name__ == "__main__":
    audit(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets")
