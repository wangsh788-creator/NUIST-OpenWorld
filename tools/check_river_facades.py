"""Check the exported Lanjiang/Yuejiang walls and the roadside trees in place.

Run after tools/build.py campus. No renderer, raw photographs or OSM extract
are needed. A second assets directory can be checked without changing the game.
"""

from math import dist
from pathlib import Path
import json
import mmap
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / ".work/py"))
import numpy as np
from shapely.geometry import LineString, MultiPoint, Point, Polygon

import facade_skin
import river_facades
from geometry import MapPack, ROOT


def _walls(data, batches, binary, start):
    roads = [
        LineString(line).buffer(w / 2)
        for w, _, kind, line, _ in data["roads"]
        if kind not in {"footway", "path", "cycleway", "pedestrian", "steps"}
    ]
    sites = {river_facades.LANJIANG: ("lanjiang", 6), river_facades.YUEJIANG: ("yuejiang", 5)}
    for name, h, outline, key, _ in data["buildings"]:
        if key not in sites:
            continue
        profile, n = sites.pop(key)
        polygon = Polygon(outline)
        x, z = round(polygon.centroid.x), round(polygon.centroid.y)
        assert h == round(n * 3.92, 2)
        assert key not in data["noCollision"]
        (sign,) = (s for s in data["signs"] if s[0] == name and s[7] == "campus")
        assert abs(polygon.distance(Point(sign[1], sign[3])) - 0.67) < 0.01
        plinth = polygon.buffer(0.116, join_style="mitre")
        m = MapPack()
        facade_skin.elevation(m, polygon, x, z, key, name, "university", h, n)
        stats = facade_skin._STATS[key]
        assert stats["elevation"] == profile and stats["porch"]
        panes = 0
        for (group, mat, tile, _, lod), mesh in m.batches.items():
            if not mesh.p:
                continue
            pos = np.frombuffer(mesh.p, np.float32).reshape(-1, 3)
            tri = np.frombuffer(mesh.i, np.uint32).reshape(-1, 3)
            assert np.isfinite(pos).all() and int(tri.max()) < len(pos)
            assert np.isfinite(np.frombuffer(mesh.u, np.float32)).all()
            a, b, c = pos[tri].transpose(1, 0, 2)
            assert np.linalg.norm(np.cross(b - a, c - a), axis=1).min() > 1.0e-6
            extent = MultiPoint(pos[:, (0, 2)]).convex_hull
            assert min(extent.distance(road) for road in roads) > 0.10, (key, mat)
            # Away from the signed portal, a pedestrian must never touch a
            # projected blade below the sill outside the 11 cm plinth.
            ground = (pos[:, 1] < 3.7) & (np.hypot(pos[:, 0] - sign[1], pos[:, 2] - sign[3]) > 6.0)
            if ground.any():
                assert plinth.covers(MultiPoint(pos[ground][:, (0, 2)])), (key, mat)
            # The compiler appends complete material runs to a shared sector.
            batch = batches[group, mat, tile, lod]
            first = start + batch["offset"]
            at = binary.find(mesh.p.tobytes(), first, first + 12 * batch["count"])
            assert at >= first, ("stale terrain", key, mat)
            if mat == "window":
                assert (at - first) % 48 == 0
                quads = pos.reshape(-1, 4, 3)
                assert (quads[:, 0, 1] == quads[:, 1, 1]).all()
                assert (quads[:, 0, 1] < quads[:, 2, 1]).all()
                panes = len(quads)
        assert panes > 300
        print(profile, "signed portal, clear roads,", panes, "window quads verified")
    assert not sites, sites


def _trees(data, batches, instances):
    origins = []
    for group, entries in instances.items():
        if group == "planeGarden":
            # Limewash and seed clusters are a second layer on the same stems.
            assert all(instances["planeOufang"].count(item) == 1 for item in entries)
            assert len({tuple(item) for item in entries}) == len(entries)
            continue
        if group.startswith("plane") or group == "osmanthus":
            origins.extend((x, z) for x, _, z, *_ in entries)
    # Garden stems are appended after lamps to preserve all saved fixture IDs.
    collision = [tuple(row[:2]) for row in data["trees"] + data.get("lotusTrees", [])]
    assert len(origins) == len(collision), (len(origins), len(collision))
    for x, z, *_ in data.get("lotusTrees", []):
        assert sum(dist((x, z), q) < 0.018 for q in origins) == 1, (x, z)
        assert sum(dist((x, z), q) < 0.018 for q in collision) == 1, (x, z)
    count = 0
    for group in ("planeLanjiang0", "planeLanjiang1"):
        near, far = (batches[group, "bark", "", lod] for lod in (0, 1))
        assert 0 < far["numIdx"] < near["numIdx"]
        assert near["bounds"][1] <= 0.0 and far["bounds"][1] <= 0.0
        assert instances[group]
        for x, y, z, *_ in instances[group]:
            # BreakVisual::Tree tests each stem against a 1.8 cm radius.
            # Keep both LODs attached to a single unambiguous collision point.
            p = (x, z)
            assert y == 0.0
            assert sum(dist(p, q) < 0.018 for q in collision) == 1
            assert sum(dist(p, q) < 0.018 for q in origins) == 1
            count += 1
    print(count, "winter trees verified at both draw distances")


def audit(assets):
    data = json.loads((assets / "campus.json").read_text(encoding="utf8"))
    with (assets / "terrain.bin").open("rb") as stream:
        assert stream.read(4) == b"N219"
        size = int.from_bytes(stream.read(4), "little")
        manifest = json.loads(stream.read(size))
        batches = {(b["group"], b["mat"], b["tile"], b["lod"]): b for b in manifest["batches"]}
        with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as binary:
            _walls(data, batches, binary, 8 + size)
        _trees(data, batches, manifest["instances"])


if __name__ == "__main__":
    audit(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets")
