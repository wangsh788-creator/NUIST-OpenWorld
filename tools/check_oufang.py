"""Read-only checks for Ou Fang Building and its two approaches.

Run python -B tools/check_oufang.py [directory containing terrain.bin and
campus.json]. No raw photography, browser or OSM download is required.
"""

import json
from math import cos, dist, sin
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / ".work/py"))
import numpy as np
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

import oufang_facade as site
from facade_design import uv as atlas_uv
from geometry import MapPack
from street_detail import Face


def check_access(data):
    point = site.plan
    name, height, ring, key, inside = next(row for row in data["buildings"] if row[3] == site.SITE)
    assert name == site.NAME and inside and key not in data.get("noCollision", ())
    assert height == site.HEIGHT and len(ring) == 8 and 1987.0 < Polygon(ring).area < 1988.0
    assert not any(row[0] == name for row in data["signs"]), "old automatic door"
    assert len([p for p in data["pois"] if p[0] == name]) == 1
    drive = unary_union(
        [
            LineString(line).buffer(width / 2)
            for width, _, kind, line, _ in data["roads"]
            if kind not in ("path", "footway", "steps", "pedestrian", "cycleway")
            and LineString(line).distance(Polygon(ring)) < 35.0
        ]
    )
    vicinity = site.rect(-6.0, 30.0, -1.0, 19.0)
    walls = [Polygon(ring)]
    slots = []
    for category in ("obstacles", "siteSolids", "facadeSolids"):
        for i, (coords, top, bottom) in enumerate(data[category]):
            body = Polygon(coords)
            if not vicinity.intersects(body):
                continue
            assert body.is_valid and top > bottom and drive.distance(body) > 0.01
            if category == "facadeSolids":
                slots.append(i)
            if top > 0.10 and bottom < site.LANDING + 1.85:
                walls.append(body)
    assert len(slots) == 9 and slots[-1] - slots[0] == 8, slots
    for x, z, r in data["trees"]:
        if vicinity.distance(Point(x, z)) < 2.0:
            walls.append(Point(x, z).buffer(r))
    for x, z, *_ in data["lamps"]:
        if vicinity.distance(Point(x, z)) < 2.0:
            walls.append(Point(x, z).buffer(0.105))
    walls = unary_union(walls)
    assert walls.contains(Point(point(site.DOOR, -0.65)))
    # Test clear body width along the centre and on both sides, including
    # the ninety-degree bend at the ramp head and the space under the canopy.
    stairs = [(Polygon(p), h) for p, h in data["steps"] if vicinity.intersects(Polygon(p))]
    assert len(stairs) == site.COUNT + 1
    for side in (-1, 0, 1):
        x = site.DOOR + side * 1.46
        walk = LineString([point(x, 16.95), point(x, 0.56)])
        assert walk.distance(walls) > 0.34, ("stairs", side, walk.distance(walls))
        for i in range(site.COUNT):
            d = site.EDGE + site.RUN * (site.COUNT - i - 0.5)
            (h,) = [h for p, h in stairs if p.contains(Point(point(x, d)))]
            expected = site.GROUND + (i + 1) * (site.LANDING - site.GROUND) / site.COUNT
            assert abs(h - expected) < 0.009, ("step", i, h)
        line = [
            point(29.42, 3.295 + side * 0.42),
            point(13.66, 3.295 + side * 0.42),
            point(13.66, 1.36),
            point(site.DOOR, 1.36),
        ]
        assert LineString(line).distance(walls) > 0.34
        assert any(p.contains(Point(line[2])) and abs(h - site.LANDING) < 0.01 for p, h in stairs)
    (ramp,) = (d for d in data["siteFloors"] if vicinity.contains(Point(*d[:2])))
    assert dist(ramp[:2], point(site.RAMP_L, 3.295)) < 0.01
    assert dist(ramp[3:5], point(site.RAMP_R, 3.295)) < 0.01
    assert abs(ramp[2] - site.LANDING) < 0.01 and abs(ramp[5] - site.GROUND) < 0.01
    assert 1.89 < ramp[6] < 1.92
    print("Ou Fang: 9 trim slots, 8 treads, landing and ramp clear on all three lines.")


def check_entrance(stream, offset, batches):
    """Check the finished entrance, including the raised name, without fonts."""
    tile = f"{int(site.X // 220)},{int(site.Z // 220)}"
    section = batches["world", "streetscape", tile, 0]
    stream.seek(offset + section["offset"])
    n = section["count"]
    xyz = np.frombuffer(stream.read(12 * n), "<f4").reshape(-1, 4, 3)
    stream.seek(offset + section["offset"] + 24 * n)
    uv = np.frombuffer(stream.read(8 * n), "<f4").reshape(-1, 8)

    def count(cell):
        x, y, w, h = cell
        expected = np.array(atlas_uv((x, y + site.ATLAS[1], w, h)), np.float32)
        matches = xyz[(uv == expected).all(axis=1)]
        if cell == site.SIGN:
            assert len(matches) == 1
            a, b, c, d = matches[0]
            assert 12.4 < dist(a, b) < 12.6 and 1.3 < dist(a, d) < 1.4
            assert a[1] == b[1] and c[1] == d[1] and c[1] > a[1]
            assert site.local(float(a[0]), float(a[2]))[0] < site.DOOR
        return len(matches)

    for cell in (site.SIGN, site.BANNER, site.BULLETIN, site.DIRECTORY):
        assert count(cell) == 1, cell
    assert count(site.FROST) >= 12 and sum(map(count, site.NOTICE)) == 10
    section = batches["world", "metal", tile, 0]
    stream.seek(offset + section["offset"])
    xyz = np.frombuffer(stream.read(12 * section["count"]), "<f4").reshape(-1, 3)
    x, y, z = xyz.T
    u = (x - site.X) * cos(site.YAW) + (z - site.Z) * sin(site.YAW)
    d = (z - site.Z) * cos(site.YAW) - (x - site.X) * sin(site.YAW)
    front = (abs(d - 2.254) < 0.012) & (abs(y - 3.52) < 0.42)
    for i, letter in enumerate(site.NAME):
        assert np.count_nonzero(front & (abs(u + 2.95 - 1.12 * i) < 0.445)) > 100, letter


def check_mesh(path, data):
    with path.open("rb") as stream:
        assert stream.read(4) == b"N219"
        index = json.loads(stream.read(int.from_bytes(stream.read(4), "little")))
        offset = stream.tell()
        batches = {(b["group"], b["mat"], b["tile"], b["lod"]): b for b in index["batches"]}
        check_entrance(stream, offset, batches)
        # Compare non-deduplicated runs against the actual file. This catches
        # stale exports as well as missing or wrongly oriented windows.
        m = MapPack()
        f = Face(m, site.X, site.Z, -site.YAW)
        site.wings(f)
        site.garden_roof(f)
        group = site.winter_plane(m)
        for (part, mat, tile, _, lod), mesh in m.batches.items():
            xyz = np.frombuffer(mesh.p, np.float32).reshape(-1, 3)
            ids = np.frombuffer(mesh.i, np.uint32).reshape(-1, 3)
            uv = np.frombuffer(mesh.u, np.float32).reshape(-1, 2)
            assert np.isfinite(xyz).all() and np.isfinite(uv).all()
            a, b, c = xyz[ids].transpose(1, 0, 2)
            assert np.linalg.norm(np.cross(b - a, c - a), axis=1).min() > 1.0e-6, mat
            if part == "world" and mat not in ("window", "streetscape", "glass"):
                continue
            section = batches[part, mat, tile, lod]
            start = offset + section["offset"]
            stream.seek(start)
            pos = stream.read(12 * section["count"]).find(mesh.p.tobytes())
            assert pos >= 0 and pos % 12 == 0, ("stale mesh", part, mat, lod)
            if mat == "window":
                q = xyz.reshape(-1, 4, 3)
                assert pos % 48 == 0 and len(q) > 380
                assert (q[:, 0, 1] == q[:, 1, 1]).all() and (q[:, 0, 1] < q[:, 2, 1]).all()
            if mat == "streetscape":
                assert uv[:, 1].min() > 0.50 and uv[:, 1].max() < 0.75
                stream.seek(start + 24 * section["count"] + (pos // 12) * 8)
                assert stream.read(len(mesh.u) * 4) == mesh.u.tobytes(), "atlas coordinates"
    # The garden and the Changwang side of the pond also use this species.
    # Pin the original five surveyed stems to the Oufang forecourt itself.
    forecourt = site.rect(-15.0, 27.0, 6.0, 10.0)
    origins = [p for p in index["instances"][group] if forecourt.contains(Point(p[0], p[2]))]
    assert (
        len(origins) == 5
        and batches[group, "bark", "", 1]["numIdx"] < batches[group, "bark", "", 0]["numIdx"]
    )
    for x, y, z, *_ in origins:
        assert y == 0 and sum(dist((x, z), t[:2]) < 0.018 for t in data["trees"]) == 1
    print(
        "Ou Fang: matching cladding, window quads, skylit entrance, both plane-tree LODs and five stems."
    )


def audit(directory):
    data = json.loads((directory / "campus.json").read_text(encoding="utf8"))
    check_access(data)
    check_mesh(directory / "terrain.bin", data)


if __name__ == "__main__":
    audit(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets")
